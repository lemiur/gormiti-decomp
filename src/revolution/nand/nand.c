// Reference: SHSM src/revolution/nand/nand.c
// Reference: zeldaret/tp libs/revolution/src/nand/nand.c
//
// Retail is the SDK revision tp's later nand.c follows (the path-name check in nandCreate and nandCreateDir). The
// Final map lists this object's other functions as UNUSED (NANDSeek, the ReadDir, Move, FreeBlocks, GetLength/Tell,
// GetStatus/SetStatus, user-data and usage families, NANDCreateDir); only NANDCreate, NANDPrivateCreateDir and
// NANDCreateDirAsync are kept among them, as the create family's members.
#include <revolution/fs.h>
#include <revolution/nand.h>
#include <revolution/nand/NANDCore.h>
#include <revolution/nand/nand.h>
#include <revolution/os/OSError.h>

#include <string.h>

static BOOL nandInspectPermission(u8 perm);
static BOOL nandCheckPathName(const char* path);
static BOOL nandCheckCharacter(const char character);
static void nandSplitPerm(u8 perm, u32* ownerAcc, u32* groupAcc, u32* othersAcc);
static void nandGetStatusCallback(ISFSError result, void* ctxt);

/*
 * nandCreate
 *
 * Creates a file at a library path. Public paths only, unless the caller is privileged.
 */
// 0x803C2500
static ISFSError nandCreate(const char* path, const u8 perm, const u8 attr, NANDCommandBlock* block,
                            BOOL async_flag, BOOL privilege_flag) {
    char absPath[64] = "";
    u32 owner = 0, group = 0, others = 0;

    if (!nandCheckPathName(path)) {
        return ISFS_ERROR_INVALID;
    }

    nandGenerateAbsPath(absPath, path);

    if (!privilege_flag && nandIsPrivatePath(absPath)) {
        return ISFS_ERROR_ACCESS;
    } else if (!nandInspectPermission(perm)) {
        return ISFS_ERROR_INVALID;
    } else {
        nandSplitPerm(perm, &owner, &group, &others);

        if (async_flag) {
            return ISFS_CreateFileAsync((const u8*)absPath, attr, owner, group, others, nandCallback, block);
        } else {
            return ISFS_CreateFile((const u8*)absPath, attr, owner, group, others);
        }
    }
}

/*
 * NANDCreate
 *
 * The Final map lists it UNUSED.
 */
s32 NANDCreate(const char* path, const u8 perm, const u8 attr) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(nandCreate(path, perm, attr, NULL, FALSE, FALSE));
} // no copy in retail (dead-stripped)

/*
 * NANDPrivateCreate
 */
// 0x803C2640
s32 NANDPrivateCreate(const char* path, u8 perm, u8 attr) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(nandCreate(path, perm, attr, NULL, FALSE, TRUE));
}

/*
 * NANDCreateAsync
 *
 * Not in the reference; the Final map names it.
 */
// 0x803C26C0
s32 NANDCreateAsync(const char* path, u8 perm, u8 attr, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandCreate(path, perm, attr, block, TRUE, FALSE));
}

/*
 * NANDPrivateCreateAsync
 */
// 0x803C2740
s32 NANDPrivateCreateAsync(const char* path, u8 perm, u8 attr, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandCreate(path, perm, attr, block, TRUE, TRUE));
}

/*
 * nandDelete
 */
static ISFSError nandDelete(const char* path, NANDCommandBlock* block, BOOL async_flag, BOOL privilege_flag) {
    char absPath[64] = "";
    nandGenerateAbsPath(absPath, path);

    if (!privilege_flag && nandIsPrivatePath(absPath)) {
        return ISFS_ERROR_ACCESS;
    } else {
        if (async_flag) {
            return ISFS_DeleteAsync((const u8*)absPath, nandCallback, block);
        } else {
            return ISFS_Delete((const u8*)absPath);
        }
    }
}

/*
 * NANDDelete
 */
// 0x803C27C0
s32 NANDDelete(const char* path) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(nandDelete(path, NULL, FALSE, FALSE));
}

/*
 * NANDPrivateDelete
 */
// 0x803C2870
s32 NANDPrivateDelete(const char* path) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(nandDelete(path, NULL, FALSE, TRUE));
}

/*
 * NANDDeleteAsync
 *
 * Name invented after NANDPrivateDeleteAsync (not in the reference).
 */
// 0x803C2910
s32 NANDDeleteAsync(const char* path, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandDelete(path, block, TRUE, FALSE));
}

/*
 * NANDPrivateDeleteAsync
 */
// 0x803C29F0
s32 NANDPrivateDeleteAsync(const char* path, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandDelete(path, block, TRUE, TRUE));
}

/*
 * NANDRead
 */
// 0x803C2AB0
s32 NANDRead(NANDFileInfo* info, void* buf, const u32 length) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(ISFS_Read(info->fileDescriptor, (u8*)buf, length));
}

/*
 * NANDReadAsync
 */
// 0x803C2B20
s32 NANDReadAsync(NANDFileInfo* info, void* buf, const u32 length, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(ISFS_ReadAsync(info->fileDescriptor, (u8*)buf, length, nandCallback, block));
}

/*
 * NANDWrite
 */
// 0x803C2BA0
s32 NANDWrite(NANDFileInfo* info, const void* buf, const u32 length) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(ISFS_Write(info->fileDescriptor, (const u8*)buf, length));
}

/*
 * NANDWriteAsync
 */
// 0x803C2C10
s32 NANDWriteAsync(NANDFileInfo* info, const void* buf, const u32 length, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(ISFS_WriteAsync(info->fileDescriptor, (const u8*)buf, length, nandCallback, block));
}

/*
 * nandSeek
 */
static ISFSError nandSeek(const IOSFd fd, const s32 offset, const s32 whence, NANDCommandBlock* block,
                          const BOOL async_flag) {
    u32 w = 0xFFFFFFFF; // invalid whence, left for IOS to reject

    switch (whence) {
    case 0:
        w = 0;
        break;
    case 1:
        w = 1;
        break;
    case 2:
        w = 2;
        break;
    default:
        break;
    }

    if (async_flag) {
        return ISFS_SeekAsync(fd, offset, w, nandCallback, block);
    } else {
        return ISFS_Seek(fd, offset, w);
    }
}

/*
 * NANDSeekAsync
 */
// 0x803C2C90
s32 NANDSeekAsync(NANDFileInfo* info, const s32 offset, const s32 whence, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandSeek(info->fileDescriptor, offset, whence, block, TRUE));
}

/*
 * nandCreateDir
 */
// 0x803C2D40
static ISFSError nandCreateDir(const char* path, const u8 perm, const u8 attr, NANDCommandBlock* block,
                               const BOOL async_flag, const BOOL privilege_flag) {
    char absPath[64] = "";

    if (!nandCheckPathName(path)) {
        return ISFS_ERROR_INVALID;
    }

    nandGenerateAbsPath(absPath, path);
    if (!privilege_flag && nandIsPrivatePath(absPath)) {
        return ISFS_ERROR_ACCESS;
    } else if (!nandInspectPermission(perm)) {
        return ISFS_ERROR_INVALID;
    } else {
        u32 owner = 0;
        u32 group = 0;
        u32 others = 0;
        nandSplitPerm(perm, &owner, &group, &others);

        if (async_flag) {
            return ISFS_CreateDirAsync((const u8*)absPath, attr, owner, group, others, nandCallback, block);
        } else {
            return ISFS_CreateDir((const u8*)absPath, attr, owner, group, others);
        }
    }
}

/*
 * NANDPrivateCreateDir
 *
 * The Final map lists it UNUSED.
 */
s32 NANDPrivateCreateDir(const char* path, u8 perm, u8 attr) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(nandCreateDir(path, perm, attr, NULL, FALSE, TRUE));
} // no copy in retail (dead-stripped)

/*
 * NANDCreateDirAsync
 *
 * Not in the reference; the Final map names it and lists it UNUSED. Modelled on NANDPrivateCreateDirAsync.
 */
s32 NANDCreateDirAsync(const char* path, u8 perm, u8 attr, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandCreateDir(path, perm, attr, block, TRUE, FALSE));
} // no copy in retail (dead-stripped)

/*
 * NANDPrivateCreateDirAsync
 */
// 0x803C2E90
s32 NANDPrivateCreateDirAsync(const char* path, u8 perm, u8 attr, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    return nandConvertErrorCode(nandCreateDir(path, perm, attr, block, TRUE, TRUE));
}

/*
 * nandComposePerm
 *
 * Packs the owner, group and others access (bit 0 read, bit 1 write) into the permission byte.
 */
// 0x803C2F10
static void nandComposePerm(u8* perm, const u32 ownerAcc, const u32 groupAcc, const u32 othersAcc) {
    u32 p = 0;

    if (ownerAcc & 1) {
        p = p | 0x10;
    }

    if (ownerAcc & 2) {
        p = p | 0x20;
    }

    if (groupAcc & 1) {
        p = p | 4;
    }

    if (groupAcc & 2) {
        p = p | 8;
    }

    if (othersAcc & 1) {
        p = p | 1;
    }

    if (othersAcc & 2) {
        p = p | 2;
    }

    ASSERTMSG((p & ~0xFF) == 0, "NAND library internal error.\n");
    *perm = (u8)p;
}

/*
 * nandSplitPerm
 *
 * Unpacks the permission byte into owner, group and others access.
 */
// 0x803C2F70
static void nandSplitPerm(u8 perm, u32* ownerAcc, u32* groupAcc, u32* othersAcc) {
    *ownerAcc = 0;
    *groupAcc = 0;
    *othersAcc = 0;

    if (perm & 0x10) {
        *ownerAcc = *ownerAcc | 1;
    }

    if (perm & 0x20) {
        *ownerAcc = *ownerAcc | 2;
    }

    if (perm & 4) {
        *groupAcc = *groupAcc | 1;
    }

    if (perm & 8) {
        *groupAcc = *groupAcc | 2;
    }

    if (perm & 1) {
        *othersAcc = *othersAcc | 1;
    }

    if (perm & 2) {
        *othersAcc = *othersAcc | 2;
    }
}

/*
 * nandGetStatus
 */
// 0x803C3000
static ISFSError nandGetStatus(const char* path, NANDStatus* stat, NANDCommandBlock* block, const BOOL async_flag,
                               const BOOL privilege_flag) {
    char absPath[64] = "";

    nandGenerateAbsPath(absPath, path);
    if (!privilege_flag && nandIsUnderPrivatePath(absPath)) {
        return ISFS_ERROR_ACCESS;
    } else {
        if (async_flag) {
            return ISFS_GetAttrAsync((const u8*)absPath, &(stat->ownerId), &(stat->groupId), &(block->attr),
                                     &(block->ownerAcc), &(block->groupAcc), &(block->othersAcc),
                                     nandGetStatusCallback, block);
        } else {
            u32 attr = 0, ownerAcc = 0, groupAcc = 0, othersAcc = 0;
            ISFSError result = ISFS_GetAttr((const u8*)absPath, &stat->ownerId, &stat->groupId, &attr, &ownerAcc,
                                            &groupAcc, &othersAcc);
            if (result == ISFS_ERROR_OK) {
                nandComposePerm(&stat->permission, ownerAcc, groupAcc, othersAcc);
                stat->attribute = (u8)attr;
            }

            return result;
        }
    }
}

/*
 * nandGetStatusCallback
 */
// 0x803C3160
static void nandGetStatusCallback(ISFSError result, void* ctxt) {
    NANDCommandBlock* b = (NANDCommandBlock*)ctxt;
    if (result == ISFS_ERROR_OK) {
        NANDStatus* stat = b->status;
        stat->attribute = (u8)(b->attr);
        nandComposePerm(&(stat->permission), b->ownerAcc, b->groupAcc, b->othersAcc);
    }
    b->callback(nandConvertErrorCode(result), b);
}

/*
 * NANDPrivateGetStatus
 */
// 0x803C31E0
s32 NANDPrivateGetStatus(const char* path, NANDStatus* stat) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    return nandConvertErrorCode(nandGetStatus(path, stat, NULL, FALSE, TRUE));
}

/*
 * NANDPrivateGetStatusAsync
 */
// 0x803C3250
s32 NANDPrivateGetStatusAsync(const char* path, NANDStatus* stat, NANDCallback cb, NANDCommandBlock* block) {
    if (!nandIsInitialized()) {
        return NAND_RESULT_FATAL_ERROR;
    }

    block->callback = cb;
    block->status = stat;
    return nandConvertErrorCode(nandGetStatus(path, stat, block, TRUE, TRUE));
}

/*
 * nandInspectPermission
 *
 * A file the owner cannot read is refused.
 */
static BOOL nandInspectPermission(const u8 perm) {
    if (perm & 0x10) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
 * nandCheckPathName
 *
 * Whether a path is one the library accepts: not empty, and made of legal characters only (of a relative path
 * every character, of an absolute path its last component, a trailing '/' cut). Two types differ from the
 * reference's text, both read from retail: len is unsigned (absNewPath[len - 1] is addressed from absNewPath - 1),
 * and nandCheckCharacter takes a const char (the inlined character is sign-extended at the comparison, not at the
 * call). The Debug build's out-of-line copies agree with both.
 */
// 0x803C32E0
static BOOL nandCheckPathName(const char* path) {
    char absNewPath[64];
    char relativeName[13];
    u32 len = -1;

    len = strlen(path);
    if (len == 0) {
        return FALSE;
    } else {
        u32 i;
        if (nandIsRelativePath(path)) {
            for (i = 0; i < len; i++) {
                if (!nandCheckCharacter(path[i])) {
                    return FALSE;
                }
            }
        } else {
            strcpy(absNewPath, path);
            if (absNewPath[len - 1] == '/' && len - 1 != 0) {
                absNewPath[len - 1] = '\0';
            }

            nandGetRelativeName(relativeName, absNewPath);
            len = strlen(relativeName);

            for (i = 0; i < len; i++) {
                if (!nandCheckCharacter(relativeName[i])) {
                    return FALSE;
                }
            }
        }
    }

    return TRUE;
}

/*
 * nandCheckCharacter
 *
 * Whether a character may appear in a NAND file name (inlined into nandCheckPathName).
 */
static BOOL nandCheckCharacter(const char character) {
    u32 i;
    const char legal_characters[66] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-_./";

    for (i = 0; i < sizeof(legal_characters); i++) {
        if (character == legal_characters[i]) {
            return TRUE;
        }
    }

    return FALSE;
}
