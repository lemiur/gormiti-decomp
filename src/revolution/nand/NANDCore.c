// Reference: SHSM src/revolution/nand/NANDCore.c
// Reference: zeldaret/tp libs/revolution/src/nand/NANDCore.c
//
// Retail is the release build without assertions, of the SDK revision tp's later NANDCore follows (the logging
// callback, the error-message calls, NANDSetAutoErrorMessaging in NANDInit). The Final map lists further functions
// of this object as UNUSED (nandIsAbsolutePath, nandIsJustBelowShared2, nandIsAddressMEM2, the NANDChangeDir
// family, NANDGetCurrentDir, NANDGetHomeDir, NANDGetType, NANDGetTypeAsync, NANDPrivateGetType); they own no data
// in retail and are not reconstructed here.
#include <revolution/esp.h>
#include <revolution/fs.h>
#include <revolution/nand.h>
#include <revolution/nand/NANDCore.h>
#include <revolution/os.h>

#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define BUILD_DATE "Dec 11 2009"
#define BUILD_TIME "15:59:08"

/* Upper bound of the ISFS error range (name invented; the ISFS codes are -101 and below). */
#define NAND_ISFS_ERROR_BASE (-100)

const char* __NANDVersion = "<< RVL_SDK - NAND \trelease build: " BUILD_DATE " " BUILD_TIME " (0x4302_145) >>";

/* Shutdown event on which ISFS is shut down: the power-off event (SD_EVENT_POWER_OFF in OSReset.c, which keeps
   it private; name invented). */
#define NAND_SHUTDOWN_EVENT 2

enum LibState {
    STATE_NOT_INITIALIZED,
    STATE_WORKING,
    STATE_INITIALIZED
};

static enum LibState s_libState = STATE_NOT_INITIALIZED;
static char s_currentDir[64] __attribute__((aligned(32))) = "/";
static char s_homeDir[64] __attribute__((aligned(32))) = "";

static BOOL nandOnShutdown(BOOL final, u32 event);
static void nandShutdownCallback(ISFSError result, void* ctxt);

static OSShutdownFunctionInfo s_shutdownFuncInfo = {
    nandOnShutdown,
    255
};

static void nandGetTypeCallback(ISFSError result, void* ctxt);

/*
 * nandRemoveTailToken
 *
 * Drops the last component of an absolute path.
 */
// 0x803C47A0
void nandRemoveTailToken(char* newpath, const char* oldpath) {
    if (oldpath[0] == '/' && oldpath[1] == '\0') {
        newpath[0] = '/';
        newpath[1] = '\0';
    } else {
        int i = 0;

        for (i = (int)(strlen(oldpath)) - 1; i >= 0; --i) {
            if (oldpath[i] == '/') {
                if (i != 0) {
                    strncpy(newpath, oldpath, (u32)i);
                    newpath[i] = '\0';
                    break;
                } else {
                    newpath[0] = '/';
                    newpath[1] = '\0';
                    break;
                }
            }
        }
    }
}

/*
 * nandGetHeadToken
 *
 * Splits a relative path at its first '/': the leading component into token, the rest into newpath.
 */
// 0x803C4880
void nandGetHeadToken(char* token, char* newpath, const char* oldpath) {
    unsigned int i = 0;

    for (i = 0; i <= strlen(oldpath); ++i) {
        if (oldpath[i] == '/') {
            strncpy(token, oldpath, i);
            token[i] = '\0';

            if (oldpath[i + 1] == '\0') {
                newpath[0] = '\0';
            } else {
                strcpy(newpath, oldpath + i + 1);
            }

            break;
        } else if (oldpath[i] == '\0') {
            strncpy(token, oldpath, i);
            token[i] = '\0';
            newpath[0] = '\0';
            break;
        }
    }
}

/*
 * nandGetRelativeName
 *
 * The last component of an absolute path ("" for the root).
 */
// 0x803C4960
void nandGetRelativeName(char* name, const char* path) {
    if (strcmp("/", path) == 0) {
        strcpy(name, "");
    } else {
        int i = 0;

        for (i = (int)(strlen(path) - 1); i >= 0; --i) {
            if (path[i] == '/') {
                break;
            }
        }

        strcpy(name, path + i + 1);
    }
}

/*
 * nandConvertPath
 *
 * Resolves a relative path against a working directory, one component at a time ("." and ".." included).
 */
// 0x803C4A00
void nandConvertPath(char* abspath, const char* wd, const char* relpath) {
    char token[128];
    char new_relpath[128];

    if (strlen(relpath) == 0) {
        strcpy(abspath, wd);
        return;
    }

    nandGetHeadToken(token, new_relpath, relpath);

    if (strcmp(token, ".") == 0) {
        nandConvertPath(abspath, wd, new_relpath);
    } else if (strcmp(token, "..") == 0) {
        char new_wd[128];
        nandRemoveTailToken(new_wd, wd);
        nandConvertPath(abspath, new_wd, new_relpath);
    } else if (token[0] != '\0') {
        char new_wd[128];
        if (strcmp(wd, "/") == 0) {
            sprintf(new_wd, "/%s", token);
        } else {
            sprintf(new_wd, "%s/%s", wd, token);
        }

        nandConvertPath(abspath, new_wd, new_relpath);
    } else {
        strcpy(abspath, wd);
    }
}

/*
 * nandIsRelativePath
 */
// 0x803C4B40
BOOL nandIsRelativePath(const char* path) {
    if (path[0] == '/') {
        return FALSE;
    } else {
        return TRUE;
    }
}

/*
 * nandIsPrivatePath
 */
// 0x803C4B60
BOOL nandIsPrivatePath(const char* path) {
    if (strncmp(path, "/shared2", 8) == 0) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
 * nandIsUnderPrivatePath
 */
// 0x803C4BA0
BOOL nandIsUnderPrivatePath(const char* path) {
    if (strncmp(path, "/shared2/", 9) == 0 && path[9] != '\0') {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
 * nandIsInitialized
 */
// 0x803C4C00
BOOL nandIsInitialized(void) {
    if (s_libState == STATE_INITIALIZED) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
 * nandReportErrorCode
 *
 * Debug builds report an error code here. The release build keeps only the range test: -23 is the lowest IOS
 * code and ISFS codes start below -100, so the codes in between are neither (the test is evaluated and unused).
 * Every call is inlined; the Final map lists the out-of-line copy UNUSED (4 bytes).
 */
void nandReportErrorCode(const ISFSError err) {
    (void)(err < IOS_ERROR_INVALID_SIZE && err > NAND_ISFS_ERROR_BASE);
} // no copy in retail (dead-stripped)

/*
 * nandLoggingCallback
 *
 * Completion of a NAND log write: an unknown error is also shown to the user.
 */
// 0x803C4C20
static void nandLoggingCallback(BOOL result, s32 errorCode) {
    if (errorCode == ISFS_ERROR_UNKNOWN || errorCode == IOS_ERROR_UNKNOWN) {
        __NANDPrintErrorMessage(errorCode);
    }
}

/*
 * nandConvertErrorCode
 *
 * Maps an ISFS or IOS error to a NAND result. The serious ones are also written to the NAND log.
 */
// 0x803C4C40
s32 nandConvertErrorCode(const ISFSError err) {
    const int ERRMAP[] = {
        ISFS_ERROR_OK,             NAND_RESULT_OK,
        ISFS_ERROR_ACCESS,         NAND_RESULT_ACCESS,
        ISFS_ERROR_CORRUPT,        NAND_RESULT_CORRUPT,
        ISFS_ERROR_ECC_CRIT,       NAND_RESULT_ECC_CRIT,
        ISFS_ERROR_EXISTS,         NAND_RESULT_EXISTS,
        ISFS_ERROR_HMAC,           NAND_RESULT_AUTHENTICATION,
        ISFS_ERROR_INVALID,        NAND_RESULT_INVALID,
        ISFS_ERROR_MAXBLOCKS,      NAND_RESULT_MAXBLOCKS,
        ISFS_ERROR_MAXFD,          NAND_RESULT_MAXFD,
        ISFS_ERROR_MAXFILES,       NAND_RESULT_MAXFILES,
        ISFS_ERROR_MAXDEPTH,       NAND_RESULT_MAXDEPTH,
        ISFS_ERROR_NOEXISTS,       NAND_RESULT_NOEXISTS,
        ISFS_ERROR_NOTEMPTY,       NAND_RESULT_NOTEMPTY,
        ISFS_ERROR_NOTREADY,       NAND_RESULT_UNKNOWN,
        ISFS_ERROR_OPENFD,         NAND_RESULT_OPENFD,
        ISFS_ERROR_UNKNOWN,        NAND_RESULT_UNKNOWN,
        ISFS_ERROR_BUSY,           NAND_RESULT_BUSY,
        ISFS_ERROR_SHUTDOWN,       NAND_RESULT_FATAL_ERROR,

        IOS_ERROR_ACCESS,          NAND_RESULT_ACCESS,
        IOS_ERROR_EXISTS,          NAND_RESULT_EXISTS,
        IOS_ERROR_INTR,            NAND_RESULT_UNKNOWN,
        IOS_ERROR_INVALID,         NAND_RESULT_INVALID,
        IOS_ERROR_MAX,             NAND_RESULT_UNKNOWN,
        IOS_ERROR_NOEXISTS,        NAND_RESULT_NOEXISTS,
        IOS_ERROR_QEMPTY,          NAND_RESULT_UNKNOWN,
        IOS_ERROR_QFULL,           NAND_RESULT_BUSY,
        IOS_ERROR_UNKNOWN,         NAND_RESULT_UNKNOWN,
        IOS_ERROR_NOTREADY,        NAND_RESULT_UNKNOWN,
        IOS_ERROR_ECC,             NAND_RESULT_UNKNOWN,
        IOS_ERROR_ECC_CRIT,        NAND_RESULT_ECC_CRIT,
        IOS_ERROR_BADBLOCK,        NAND_RESULT_UNKNOWN,

        IOS_ERROR_INVALID_OBJTYPE, NAND_RESULT_UNKNOWN,
        IOS_ERROR_INVALID_RNG,     NAND_RESULT_UNKNOWN,
        IOS_ERROR_INVALID_FLAG,    NAND_RESULT_UNKNOWN,
        IOS_ERROR_INVALID_FORMAT,  NAND_RESULT_UNKNOWN,
        IOS_ERROR_INVALID_VERSION, NAND_RESULT_UNKNOWN,
        IOS_ERROR_INVALID_SIGNER,  NAND_RESULT_UNKNOWN,
        IOS_ERROR_FAIL_CHECKVALUE, NAND_RESULT_UNKNOWN,
        IOS_ERROR_FAIL_INTERNAL,   NAND_RESULT_UNKNOWN,
        IOS_ERROR_FAIL_ALLOC,      NAND_RESULT_ALLOC_FAILED,
        IOS_ERROR_INVALID_SIZE,    NAND_RESULT_UNKNOWN,
    };

    int i = 0;

    if (err >= 0) {
        return err;
    }

    for (; i < sizeof(ERRMAP) / 4; i = i + 2) {
        if (ERRMAP[i] == err) {
            if (err == ISFS_ERROR_ECC_CRIT || err == ISFS_ERROR_HMAC || err == ISFS_ERROR_UNKNOWN || err == IOS_ERROR_UNKNOWN || err == IOS_ERROR_ECC_CRIT) {
                char buf[128] __attribute__((aligned(64)));
                sprintf(buf, "ISFS error code: %d", err);
                NANDLoggingAddMessageAsync(nandLoggingCallback, err, buf);
            }

            nandReportErrorCode(err);

            if (err == ISFS_ERROR_MAXBLOCKS || err == ISFS_ERROR_MAXFILES || err == ISFS_ERROR_CORRUPT || err == ISFS_ERROR_BUSY || err == IOS_ERROR_QFULL || err == IOS_ERROR_FAIL_ALLOC) {
                __NANDPrintErrorMessage(err);
            }

            return ERRMAP[i + 1];
        }
    }

    OSReport("CAUTION!  Unexpected error code [%d] was found.\n", err);
    /* The reference's own block: this buf has a stack slot of its own in retail (sp+0x40; the loop's is sp+0xC0). */
    {
        char buf[128] __attribute__((aligned(64)));
        sprintf(buf, "ISFS unexpected error code: %d", err);
        NANDLoggingAddMessageAsync(nandLoggingCallback, err, buf);
    }

    nandReportErrorCode(err);
    return NAND_RESULT_UNKNOWN;
}

/*
 * nandGenerateAbsPath
 *
 * Absolute form of a library path: relative paths are resolved against the current directory, a trailing '/'
 * is cut.
 */
// 0x803C4DF0
void nandGenerateAbsPath(char* absPath, const char* path) {
    if (strlen(path) == 0) {
        strcpy(absPath, "");
    } else if (nandIsRelativePath(path)) {
        nandConvertPath(absPath, s_currentDir, path);
    } else {
        u32 len;
        strcpy(absPath, path);

        len = strlen(absPath);
        if (len > 0) {
            if ((absPath[len - 1] == '/') && (len - 1 != 0)) {
                absPath[len - 1] = '\0';
            }
        }
    }
}

/*
 * nandGetParentDirectory
 */
// 0x803C4EC0
void nandGetParentDirectory(char* parentDir, const char* absPath) {
    int i = 0;
    for (i = (int)strlen(absPath); i >= 0; --i) {
        if (absPath[i] == '/') {
            break;
        }
    }

    if (i == 0) {
        strcpy(parentDir, "/");
    } else {
        strncpy(parentDir, absPath, (u32)i);
        parentDir[i] = '\0';
    }
}

/*
 * NANDInit
 *
 * Opens ISFS and ES, looks up the title's data directory (home and current directory) and registers the
 * shutdown handler.
 */
// 0x803C4F70
s32 NANDInit(void) {
    BOOL enabled = OSDisableInterrupts();

    if (s_libState == STATE_WORKING) {
        OSRestoreInterrupts(enabled);
        return NAND_RESULT_BUSY;
    } else if (s_libState == STATE_INITIALIZED) {
        OSRestoreInterrupts(enabled);
        return NAND_RESULT_OK;
    } else {
        ISFSError result = ISFS_ERROR_UNKNOWN;
        s_libState = STATE_WORKING;
        OSRestoreInterrupts(enabled);

        result = ISFS_OpenLib();
        if (result == 0) {
            s32 rv;
            ESTitleId id;

            rv = ESP_InitLib();

            if (rv == 0) {
                rv = ESP_GetTitleId(&id);
            }

            if (rv == 0) {
                rv = ESP_GetDataDir(id, s_homeDir);
            }

            if (rv == 0) {
                strcpy(s_currentDir, s_homeDir);
            }

            ESP_CloseLib();

            if (rv != 0) {
                OSReport("Failed to set home directory.\n");
            }

            OSRegisterShutdownFunction(&s_shutdownFuncInfo);
            enabled = OSDisableInterrupts();
            s_libState = STATE_INITIALIZED;
            OSRestoreInterrupts(enabled);
            NANDSetAutoErrorMessaging(TRUE);
            OSRegisterVersion(__NANDVersion);
            return NAND_RESULT_OK;
        } else {
            enabled = OSDisableInterrupts();
            s_libState = STATE_NOT_INITIALIZED;
            OSRestoreInterrupts(enabled);
            return nandConvertErrorCode(result);
        }
    }
}

/*
 * nandOnShutdown
 *
 * On power-off, asks ISFS to shut down and waits for it for up to half a second.
 */
// 0x803C50B0
static BOOL nandOnShutdown(BOOL final, u32 event) {
    if (!final) {
        if (event == NAND_SHUTDOWN_EVENT) {
            BOOL flag = FALSE;
            OSTime t = OSGetTime();
            ISFS_ShutdownAsync(nandShutdownCallback, (void*)&flag);

            while (OSTicksToMilliseconds(OSGetTime() - t) < 500) {
                if (flag) {
                    break;
                }
            }
        }

        return TRUE;
    } else {
        return TRUE;
    }
}

/*
 * nandShutdownCallback
 */
// 0x803C5180
static void nandShutdownCallback(ISFSError result, void* ctxt) {
    (void)result;
    *(BOOL*)ctxt = TRUE;
}

/*
 * nandCallback
 *
 * Completion callback of the async ISFS calls: converts the result and hands it to the caller's callback.
 */
// 0x803C5190
void nandCallback(ISFSError result, void* ctxt) {
    NANDCommandBlock* b = (NANDCommandBlock*)ctxt;
    ((NANDCallback)(b->callback))(nandConvertErrorCode(result), b);
}

/*
 * nandGetType
 */
// 0x803C51D0
static ISFSError nandGetType(const char* path, u8* type, NANDCommandBlock* block, const BOOL async_flag, const BOOL privilege_flag) {
    if (strlen(path) == 0) {
        return ISFS_ERROR_INVALID;
    }

    if (async_flag) {
        nandGenerateAbsPath(block->absPath, path);
        if (!privilege_flag && nandIsUnderPrivatePath(block->absPath)) {
            return ISFS_ERROR_ACCESS;
        } else {
            block->type = type;
            return ISFS_ReadDirAsync((u8*)(block->absPath), NULL, &(block->num), nandGetTypeCallback, block);
        }
    } else {
        char absPath[64] = "";
        nandGenerateAbsPath(absPath, path);

        if (!privilege_flag && nandIsUnderPrivatePath(absPath)) {
            return ISFS_ERROR_ACCESS;
        } else {
            u32 dmy = 0;
            ISFSError err = ISFS_ReadDir((u8*)absPath, NULL, &dmy);

            if (err == ISFS_ERROR_OK || err == ISFS_ERROR_ACCESS) {
                *type = NAND_FILE_TYPE_DIR;
                err = ISFS_ERROR_OK;
            } else if (err == ISFS_ERROR_INVALID) {
                *type = NAND_FILE_TYPE_FILE;
                err = ISFS_ERROR_OK;
            }

            return err;
        }
    }
}

/*
 * NANDPrivateGetTypeAsync
 */
// 0x803C54B0
s32 NANDPrivateGetTypeAsync(const char* path, u8* type, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandGetType(path, type, block, TRUE, TRUE));
}

/*
 * nandGetTypeCallback
 */
// 0x803C5500
static void nandGetTypeCallback(ISFSError result, void* ctxt) {
    NANDCommandBlock* b = (NANDCommandBlock*)ctxt;

    if (result == ISFS_ERROR_OK || result == ISFS_ERROR_ACCESS) {
        *(b->type) = NAND_FILE_TYPE_DIR;
        result = ISFS_ERROR_OK;
    } else if (result == ISFS_ERROR_INVALID) {
        *(b->type) = NAND_FILE_TYPE_FILE;
        result = ISFS_ERROR_OK;
    }

    ((NANDCallback)(b->callback))(nandConvertErrorCode(result), b);
}

/*
 * nandGetHomeDir
 */
// 0x803C5580
const char* nandGetHomeDir(void) {
    return s_homeDir;
}

/*
 * NANDInitBanner
 *
 * Fills a channel banner: signature, flags and the two (title, comment) lines. An empty line becomes a space.
 */
// 0x803C5590
void NANDInitBanner(NANDBanner* bnr, u32 const flag, const u16* title, const u16* comment) {
    memset(bnr, 0, sizeof(NANDBanner));
    bnr->signature = NAND_BANNER_SIGNATURE;
    bnr->flag = flag;

    if (wcscmp((wchar_t*)title, L"") == 0) {
        wcsncpy((wchar_t*)bnr->comment[0], L" ", NAND_BANNER_TITLE_MAX);
    } else {
        wcsncpy((wchar_t*)bnr->comment[0], (wchar_t*)title, NAND_BANNER_TITLE_MAX);
    }

    if (wcscmp((wchar_t*)comment, L"") == 0) {
        wcsncpy((wchar_t*)bnr->comment[1], L" ", NAND_BANNER_TITLE_MAX);
    } else {
        wcsncpy((wchar_t*)bnr->comment[1], (wchar_t*)comment, NAND_BANNER_TITLE_MAX);
    }
}
