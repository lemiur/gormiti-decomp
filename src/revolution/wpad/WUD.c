// Reference: SHSM src/revolution/wud/WUD.c
// Reference: yannicksuter/mscharged-decomp src/RVL_SDK/wud/R4QK01/WUD.c
// Reference: zeldaret/tp libs/revolution/src/wud/WUD.c (__rvl_wudcb, the later SDK's control block name)
//
// This game's WUD is the Dec 2009 SDK revision: the module's functions and statics carry `__wud`/`_wud` names (the
// Final map's for the functions with a copy, the Debug map's, GormitiDebug.MAP wpadD.a WUD.o, for the inlined
// helpers), the debug prints (WUD_DEBUGPrint) are gone from the source, and the init sequence gained a wait for the
// Bluetooth device (WUD_STATE_INIT_WAIT_FOR_DEVICE_UP). The bodies are otherwise the reference's.
//
// Functions whose closing comment says "no copy in retail" have no out-of-line copy in the binary (inlined into their
// callers or removed by the linker). They keep the reference's bodies in the SDK order, as SDK C units do
// (AGENTS.md, "Dead-stripped functions"). Functions the Final map lists as UNUSED in this object with no reference
// body (WUDRegisterWbcBuf, WUDGetRegisteredDevNum, _WUDGetHostAddr and others) are not reconstructed.
#include <revolution/nand.h>
#include <revolution/os.h>
#include <revolution/wud/__wud.h>

#include <string.h>

#define MIN(x, y) ((x) < (y) ? (x) : (y))

#define BT_VSC_NINTENDO_SUPER_PEEK_POKE 0xFC0A
#define BT_VSC_NINTENDO_INSTALL_PATCH   0xFC4F
#define BT_VSC_NINTENDO_WRITE_PATCH     0xFC4C

static void __wudSecurityEventStackCallback(tBTA_DM_SEC_EVT event, tBTA_DM_SEC* pData);
static void __wudSearchEventStackCallback(tBTA_DM_SEARCH_EVT event, tBTA_DM_SEARCH* pData);
static void __wudVendorSpecificEventStackCallback(UINT8 len, UINT8* pData);
static void __wudDeviceStatusEventStackCallback(tBTM_DEV_STATUS status);
static void __wudLinkKeyEventStackCallback(void* p1);
static void __wudPowerMangeEventStackCallback(BD_ADDR addr, tBTM_PM_STATUS status, UINT16 value,
    UINT8 hciStatus);

static void __wudClearControlBlock(void);
static void __wudInitSub(void);
static void __wudModuleRebootCallback(void* p1);
static void __wudSyncHandler0(OSAlarm* pAlarm, OSContext* pContext);
static void __wudDeleteHandler0(OSAlarm* pAlarm, OSContext* pContext);
static void __wudStackHandler0(OSAlarm* pAlarm, OSContext* pContext);
static void __wudInitHandler0(OSAlarm* pAlarm, OSContext* pContext);
static void __wudShutdownHandler0(OSAlarm* pAlarm, OSContext* pContext);
static void __wudModuleReboot(void);
static void __wudCheckFirmwareVersion(void);
static void __wudEnableStack(void);
static void __wudProcSyncEvent(void);
static void __wudProcDeleteEvent(void);
static WUDDevInfo* __wudGetDevInfoByIndex(int idx);
static WUDDevInfo* __wudGetNewDevInfo(void);
static void __wudRemoveDevInfo(BD_ADDR addr);
static void __wudClearDevInfos(void);
static u8 __wudGetStdDevNumber(void);
static u8 __wudGetSmpDevNumber(void);
static u8 __wudGetConnectionNumber(void);
static u8 __wudGetLinkNumber(void);
static WUDDevInfo* __wudGetOldestSmpDevice(void);
static WUDDevInfo* __wudGetOldestStdDevice(void);
static void __wudRemovePatch(void);
static u32 __wudCalcWiiFitCrc2(void* buffer, u32 bytes, u32 crc);
void WUDiMoveTopOfUnusedStdDevice(WUDDevInfo* pInfo);
static void __wudWritePatch(void);
static void __wudInstallPatch(void);

static u8 __wudSyncVirginSimple(void);
static u8 __wudSyncChangeSmp2Std(void);
static u8 __wudSyncRegisterDevice(void);

WUDControlBlock __rvl_wudcb;
static WUDDevInfo _wudDiscWork;
static WUDDiscResp _wudDiscResp;
static SCBtDeviceInfoArray _scArray;
static SCBtCmpDevInfoArray _spArray;

typedef struct WUDWiiFitPairingInfo
{
    BD_ADDR devAddr;
    LINK_KEY linkKey;
    SCDevInfo info;
    u8 reserved[42];
    u32 crc;
} __attribute__((aligned(32))) WUDWiiFitPairingInfo;

static WUDWiiFitPairingInfo _wudNandWbcInfo __attribute__((aligned(32)));
static NANDFileInfo _wudNandFileInfo;
static NANDCommandBlock _wudNandBlock;

typedef enum
{
    WUD_NAND_OPEN = 1,
    WUD_NAND_SEEK = 2,
    WUD_NAND_READ = 3,
    WUD_NAND_GET_DEV_INFO = 4,
    WUD_NAND_CLOSE = 5,
    WUD_NAND_DONE = 6,
} WUDNandState;

#define WUD_WBC_SC_INDEX           14
#define WUD_DEV_NAME_IS_WBC(NAME)  WUD_DEV_NAME_IS(NAME, "Nintendo RVL-WBC")
#define WUD_WII_FIT_PAIRING_POS 0x4AF18
#define WUD_WII_FIT_SAVE_SIZE      0x4B000
#define WUD_WII_FIT_PAIRING_SIZE   128
#define WUD_WII_FIT_PATH           "/title/00010004/52464e4a/data/RPHealth.dat"

static u8 _wudHandlerStack[0x1000] __attribute__((aligned(32)));

static BD_ADDR_PTR _dev_handle_to_bda[WUD_MAX_DEV_ENTRY];
static u16 _dev_handle_queue_size[WUD_MAX_DEV_ENTRY];
static u16 _dev_handle_notack_num[WUD_MAX_DEV_ENTRY];

static OSAlarm _arm;

static u8 _wudWiiRemoteDescriptor[] = {
    0x05,
    0x01, // Usage Page (Generic Desktop Ctrls)
    0x09,
    0x05, // Usage (Game Pad)

    0xA1,
    0x01, // Collection (Application)

    0x85,
    0x10, // Report ID (16)
    0x15,
    0x00, // Logical Minimum (0)
    0x26,
    0xFF,
    0x00, // Logical Maximum (255)
    0x75,
    0x08, // Report Size (8)
    0x95,
    0x01, // Report Count (1)
    0x06,
    0x00,
    0xFF, // Usage Page (Vendor Defined 0xFF00)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x11, // Report ID (17)
    0x95,
    0x01, // Report Count (1)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x12, // Report ID (18)
    0x95,
    0x02, // Report Count (2)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x13, // Report ID (19)
    0x95,
    0x01, // Report Count (1)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x14, // Report ID (20)
    0x95,
    0x01, // Report Count (1)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x15, // Report ID (21)
    0x95,
    0x01, // Report Count (1)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x16, // Report ID (22)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x17, // Report ID (23)
    0x95,
    0x06, // Report Count (6)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x18, // Report ID (24)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x19, // Report ID (25)
    0x95,
    0x01, // Report Count (1)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x1A, // Report ID (26)
    0x95,
    0x01, // Report Count (1)
    0x09,
    0x01, // Usage (0x01)
    0x91,
    0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85,
    0x20, // Report ID (32)
    0x95,
    0x06, // Report Count (6)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x21, // Report ID (33)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x22, // Report ID (34)
    0x95,
    0x04, // Report Count (4)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x30, // Report ID (48)
    0x95,
    0x02, // Report Count (2)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x31, // Report ID (49)
    0x95,
    0x05, // Report Count (5)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x32, // Report ID (50)
    0x95,
    0x0A, // Report Count (10)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x33, // Report ID (51)
    0x95,
    0x11, // Report Count (17)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x34, // Report ID (52)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x35, // Report ID (53)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x36, // Report ID (54)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x37, // Report ID (55)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x3D, // Report ID (61)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x3E, // Report ID (62)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85,
    0x3F, // Report ID (63)
    0x95,
    0x15, // Report Count (21)
    0x09,
    0x01, // Usage (0x01)
    0x81,
    0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0xC0, // End Collection
};

static u8 _wudSuperPeekPokeCmd[] = {
    0x05, 0x00, 0x9A, 0x0E, 0x00, 0x01, 0x00, 0x00, 0x00
};

static u8 _wudPatchData[] = {
    0x70, 0x99, 0x08, 0x00, // address (little-endian)
    0xB4,
    0x00,
    0x00,
    0x00, // size (little-endian)

    // patch data
    0x88,
    0x43,
    0xD1,
    0x07,
    0x09,
    0x0C,
    0x08,
    0x43,
    0xA0,
    0x62,
    0x19,
    0x23,
    0xDB,
    0x01,
    0x33,
    0x80,
    0x7C,
    0xF7,
    0x88,
    0xF8,
    0x28,
    0x76,
    0x80,
    0xF7,
    0x17,
    0xFF,
    0x43,
    0x78,
    0xEB,
    0x70,
    0x19,
    0x23,
    0xDB,
    0x01,
    0x33,
    0x87,
    0x7C,
    0xF7,
    0xBC,
    0xFB,
    0x0B,
    0x60,
    0xA3,
    0x7B,
    0x01,
    0x49,
    0x0B,
    0x60,
    0x90,
    0xF7,
    0x96,
    0xFB,
    0xD8,
    0x1D,
    0x08,
    0x00,
    0x00,
    0xF0,
    0x04,
    0xF8,
    0x00,
    0x23,
    0x79,
    0xF7,
    0xE3,
    0xFA,
    0x00,
    0x00,
    0x00,
    0xB5,
    0x00,
    0x23,
    0x11,
    0x49,
    0x0B,
    0x60,
    0x1D,
    0x21,
    0xC9,
    0x03,
    0x0B,
    0x60,
    0x7D,
    0x20,
    0x80,
    0x01,
    0x01,
    0x38,
    0xFD,
    0xD1,
    0x0E,
    0x4B,
    0x0E,
    0x4A,
    0x13,
    0x60,
    0x47,
    0x20,
    0x00,
    0x21,
    0x96,
    0xF7,
    0x96,
    0xFF,
    0x46,
    0x20,
    0x00,
    0x21,
    0x96,
    0xF7,
    0x92,
    0xFF,
    0x0A,
    0x4A,
    0x13,
    0x68,
    0x0A,
    0x48,
    0x03,
    0x40,
    0x13,
    0x60,
    0x0A,
    0x4A,
    0x13,
    0x68,
    0x0A,
    0x48,
    0x03,
    0x40,
    0x13,
    0x60,
    0x09,
    0x4A,
    0x13,
    0x68,
    0x09,
    0x48,
    0x03,
    0x40,
    0x13,
    0x60,
    0x00,
    0xBD,
    0x24,
    0x80,
    0x0E,
    0x00,
    0x81,
    0x03,
    0x0F,
    0xFE,
    0x5C,
    0x00,
    0x0F,
    0x00,
    0x60,
    0xFC,
    0x0E,
    0x00,
    0xFE,
    0xFF,
    0x00,
    0x00,
    0xFC,
    0xFC,
    0x0E,
    0x00,
    0xFF,
    0x9F,
    0x00,
    0x00,
    0x30,
    0xFC,
    0x0E,
    0x00,
    0x7F,
    0xFF,
    0x00,
    0x00
};

static WUDPatchList _wudPatchInstallCmd = {
    7,
    { { 0x20, 0xBC, 0x65, 0x01, 0x00, 0x84, 0x42, 0x09, 0xD2, 0x84, 0x42, 0x09, 0xD1 },
        { 0x21, 0x84, 0x5A, 0x00, 0x00, 0x83, 0xF0, 0x74, 0xFF, 0x09, 0x0C, 0x08, 0x43 },
        { 0x22, 0x00, 0x61, 0x00, 0x00, 0x83, 0xF0, 0x40, 0xFC, 0x00, 0x00, 0x00, 0x00 },
        { 0x23, 0xCC, 0x9F, 0x01, 0x00, 0x6F, 0xF0, 0xE4, 0xFC, 0x03, 0x28, 0x7D, 0xD1 },
        { 0x24, 0x3C, 0x62, 0x01, 0x00, 0x28, 0x20, 0x00, 0xE0, 0x60, 0x8D, 0x23, 0x68 },
        { 0x25, 0x04, 0x12, 0x01, 0x00, 0x20, 0x1C, 0x20, 0x1C, 0x24, 0xE0, 0xB0, 0x21 },
        { 0x26, 0x74, 0x2F, 0x00, 0x00, 0x86, 0xF0, 0x18, 0xFD, 0x21, 0x4F, 0x3B, 0x60 } }
};

static u8 _wudResetAuthCountCmd[] = {
    0x30, 0x36, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static u8 _wudDiscNumResps;
static s8 _wudDiscRssi;
static u8 _wudTarget;
static u8 _scFlush;
static u32 _wudPatchSize;
static s32 _wudPatchOffset;
static u32 _wudPatchAddress;
static u8 _wudPatchNum;
static u8 _wudInstallNum;
static u8 _wudNandLocked;
static int _wudNandPhase;
static u32 _wudNandWbcCrc;
DECL_WEAK BOOL _linkedWBC;
DECL_WEAK void (*_initWBC)(void);
static u8* _wudNandBufPtr;
static u8 __bte_trace_level;
static u8 _wudPatchRemoveCmd[1];
static BOOL _wudAbortSync;
static BOOL _wudReadNand;
static BOOL _wudInitialized;

/*
 * WUDIsLinkedWBC
 *
 * Returns whether the Wii Balance Board (WBC) driver is linked into the title.
 */
// 0x80386190
BOOL WUDIsLinkedWBC(void)
{
    return _linkedWBC;
}

/*
 * App_MEMalloc
 *
 * Allocation hook handed to the BTE stack; forwards to the registered allocator.
 */
// 0x803861A0
void* App_MEMalloc(u32 size)
{
    return __rvl_wudcb.allocFunc(size);
}

/*
 * App_MEMfree
 *
 * Free hook handed to the BTE stack; forwards to the registered allocator.
 */
// 0x803861C0
BOOL App_MEMfree(void* pBlock)
{
    return __rvl_wudcb.freeFunc(pBlock);
}

/*
 * __wudReverseAddr
 *
 * Copies a device address with its bytes reversed.
 */
static void __wudReverseAddr(BD_ADDR_PTR pDst, BD_ADDR src)
{
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < BD_ADDR_LEN; i++)
    {
        pDst[i] = src[BD_ADDR_LEN - 1 - i];
    }

    OSRestoreInterrupts(enabled);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncFlushCallback
 *
 * Settings flush completion for the sync sequence: moves the sync state to complete or error.
 */
// 0x803861E0
static void __wudSyncFlushCallback(u32 status)
{
    WUDControlBlock* p = &__rvl_wudcb;

    if (p->syncState == WUD_STATE_START)
    {
        return;
    }

    if (status == SC_STATUS_OK)
    {
        p->syncState = WUD_STATE_SYNC_COMPLETE;
    }
    else
    {
        p->syncState = WUD_STATE_ERROR;
    }
}

/*
 * __wudClearDiscoverResult
 *
 * Clears the stored search result.
 */
static void __wudClearDiscoverResult(void)
{
    _wudDiscNumResps = 0;
    memset(&_wudDiscResp, 0, sizeof(WUDDiscResp));
} // no copy in retail (dead-stripped or inlined)

/*
 * _resumeSmpSync
 *
 * Alarm handler that restarts the simple-device sync.
 */
static void _resumeSmpSync(OSAlarm* pAlarm, OSContext* pContext)
{
#pragma unused(pAlarm)
#pragma unused(pContext)

    __rvl_wudcb.syncState = WUD_STATE_SYNC_PREPARE_SEARCH;
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDiWaitForIncomingConnection
 *
 * Lets the controller connect to the console: stops searching and becomes connectable for a number of seconds.
 */
static void WUDiWaitForIncomingConnection(void)
{
    u32 waitSec = __wudGetLinkNumber() == WUD_MAX_CHANNELS - 1 ? 4 : 2;

    if (__wudGetLinkNumber() == WUD_MAX_CHANNELS && __wudGetConnectionNumber() == WUD_MAX_CHANNELS)
    {
        __rvl_wudcb.syncState = WUD_STATE_SYNC_DONE;
    }

    WUDSetVisibility(FALSE, TRUE);

    OSCreateAlarm(&_arm);
    OSSetAlarm(&_arm, OSSecondsToTicks(waitSec), _resumeSmpSync);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncWaitForStartSearch
 *
 * Sync step: counts down the wait before the search starts.
 */
static u8 __wudSyncWaitForStartSearch(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    if (p->syncLoopNum == 0)
    {
        return WUD_STATE_SYNC_DONE;
    }
    if (__wudGetLinkNumber() == WUD_MAX_CHANNELS && __wudGetConnectionNumber() == WUD_MAX_CHANNELS)
    {
        return WUD_STATE_SYNC_DONE;
    }
    if (--p->waitStartSearchFrames < 0)
    {
        return WUD_STATE_SYNC_START_SEARCH;
    }
    return WUD_STATE_SYNC_WAIT_FOR_START_SEARCH;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncWaitForIncoming
 *
 * Sync step: waits for an incoming connection.
 */
static u8 __wudSyncWaitForIncoming(void)
{
    WUDSyncState nextState = WUD_STATE_SYNC_WAIT_FOR_INCOMING;
    if (__wudGetLinkNumber() == WUD_MAX_CHANNELS && __wudGetConnectionNumber() == WUD_MAX_CHANNELS)
    {
        nextState = WUD_STATE_SYNC_DONE;
    }
    if (--__rvl_wudcb.waitIncomingFrames < 0)
    {
        nextState = WUD_STATE_SYNC_PREPARE_SEARCH;
    }
    return nextState;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetWbcDevice
 *
 * Finds the registered Balance Board in the standard device list.
 */
static WUDDevInfo* __wudGetWbcDevice(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo = NULL;
    WUDDevInfoList* pIt;
    BOOL enabled = OSDisableInterrupts();
    for (pIt = p->stdListHead; pIt; pIt = pIt->next)
    {
        if (WUD_DEV_NAME_IS_WBC(pIt->devInfo->conf.devName))
        {
            pInfo = pIt->devInfo;
        }
    }
    OSRestoreInterrupts(enabled);
    return pInfo;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudPrepareWBCDevInfo
 *
 * Fills the Balance Board pairing record kept for the Wii Fit save file.
 */
static void __wudPrepareWBCDevInfo(BD_ADDR addr, LINK_KEY key, const SCDevInfo* info)
{
    u32 crc;
    if (addr)
    {
        memcpy(_wudNandWbcInfo.devAddr, addr, BD_ADDR_LEN);
    }
    if (key)
    {
        memcpy(_wudNandWbcInfo.linkKey, key, LINK_KEY_LEN);
    }
    if (info)
    {
        memcpy(&_wudNandWbcInfo.info, info, sizeof(SCDevInfo));
    }
    crc = __wudCalcWiiFitCrc2(&_wudNandWbcInfo, WUD_WII_FIT_PAIRING_SIZE, _wudNandWbcCrc);
    memcpy(&_wudNandWbcInfo.crc, &crc, sizeof(crc));
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncPrepareSearch
 *
 * Sync step: decides whether a search may start (loop count, link and connection limits, device state).
 */
// 0x80386220
static u8 __wudSyncPrepareSearch(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    int i;
    WUDDevInfo* pInfo;

    WUDSetVisibility(FALSE, FALSE);

    if (p->syncLoopNum == 0)
    {
        return WUD_STATE_SYNC_DONE;
    }

    if (__wudGetLinkNumber() == WUD_MAX_CHANNELS && __wudGetConnectionNumber() == WUD_MAX_CHANNELS)
    {
        return WUD_STATE_SYNC_DONE;
    }

    if (p->syncSkipChecks)
    {
        for (i = 0; i < WUD_MAX_DEV_ENTRY; i++)
        {
            pInfo = __wudGetDevInfoByIndex(i);

            if (pInfo->status == 9)
            {
                WUDSetSniffMode(pInfo->devAddr, 0);
                return WUD_STATE_SYNC_PREPARE_SEARCH;
            }
        }
    }

    if (p->syncLoopNum > 0)
    {
        p->syncLoopNum--;
    }

    p->waitStartSearchFrames = 50;
    return WUD_STATE_SYNC_WAIT_FOR_START_SEARCH;
}

/*
 * __wudSyncStartSearch
 *
 * Sync step: starts the BTA device search.
 */
static u8 __wudSyncStartSearch(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    tBTA_DM_INQ dm_inq;

    dm_inq.mode = BTM_LIMITED_INQUIRY;
    dm_inq.max_resps = 1;
    dm_inq.report_dup = FALSE;

    if (p->syncSkipChecks)
    {
        dm_inq.duration = 5 - 2;
    }
    else if (p->syncType == WUD_SYNC_TYPE_STANDARD)
    {
        dm_inq.duration = __wudGetLinkNumber() == WUD_MAX_CHANNELS - 1 ? 10 : 5;
        dm_inq.duration -= p->syncLoopNum;
    }
    else
    {
        dm_inq.duration = __wudGetLinkNumber() == WUD_MAX_CHANNELS - 1 ? 10 - 2 : 5 - 2;
    }

    __wudClearDiscoverResult();
    BTA_DmSearch(&dm_inq, 0, &__wudSearchEventStackCallback);

    return WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncWaitForSearchResult
 *
 * Sync step: waits until the search reports a result.
 */
static u8 __wudSyncWaitForSearchResult(void)
{
    if (__wudGetLinkNumber() == WUD_MAX_CHANNELS && __wudGetConnectionNumber() == WUD_MAX_CHANNELS)
    {
        BTA_DmSearchCancel();

        return WUD_STATE_SYNC_CANCEL_SEARCH;
    }

    return WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncCheckSearchResult
 *
 * Sync step: picks the next state from the search result.
 */
static u8 __wudSyncCheckSearchResult(void)
{
    WUDSyncState nextState = WUD_STATE_SYNC_PREPARE_SEARCH;
    if (_wudDiscNumResps > 0)
    {
        if (WUD_DEV_NAME_IS_CNT(_wudDiscResp.devName))
        {
            nextState = WUD_STATE_SYNC_IS_EXISTED_DEVICE;
        }
        if (WUDIsLinkedWBC() && WUD_DEV_NAME_IS_WBC(_wudDiscResp.devName))
        {
            nextState = WUD_STATE_SYNC_IS_EXISTED_DEVICE;
        }
        if (_wudDiscRssi < __rvl_wudcb.syncRssi)
        {
            nextState = WUD_STATE_SYNC_PREPARE_SEARCH;
        }
    }
    if (__rvl_wudcb.syncType == WUD_SYNC_TYPE_STANDARD && nextState == WUD_STATE_SYNC_PREPARE_SEARCH)
    {
        nextState = WUD_STATE_SYNC_WAIT_FOR_INCOMING;
        __rvl_wudcb.waitIncomingFrames = __wudGetLinkNumber() == WUD_MAX_CHANNELS - 1 ? 200 : 100;
        WUDSetVisibility(FALSE, TRUE);
    }
    return nextState;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncIsExistedDevice
 *
 * Sync step: looks the found device up in the device table.
 */
static u8 __wudSyncIsExistedDevice(void)
{
    WUDDevInfo* pInfo;
    WUDSyncState nextState = WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE;

    pInfo = WUDiGetDevInfo(_wudDiscResp.devAddr);

    if (pInfo)
    {
        memcpy(&_wudDiscWork, pInfo, sizeof(WUDDevInfo));
        nextState = WUD_STATE_SYNC_PREPARE_FOR_EXISTED_DEVICE;
    }

    return nextState;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncPrepareForExistedDevice
 *
 * Sync step: reconnects a device that is already registered.
 */
static u8 __wudSyncPrepareForExistedDevice(void)
{
    WUDDevInfo* pWork = &_wudDiscWork;

    pWork->status = 1;

    switch (pWork->sync_type)
    {
    case 0:
    case 2:
    case 4:
    case 5:
    {
        if (__rvl_wudcb.syncType == WUD_SYNC_TYPE_STANDARD)
        {
            WUDiMoveBottomStdDevInfoPtr(pWork);
            WUDiRemoveDevice(pWork->devAddr);
            return WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE;
        }
        else
        {
            pWork->sync_type = 4;
        }

        break;
    }

    case 1:
    case 3:
    {
        WUDiMoveBottomSmpDevInfoPtr(pWork);
        WUDiRemoveDevice(__rvl_wudcb.smpListTail->devInfo->devAddr);
        return WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE;
    }
    }

    return WUD_STATE_SYNC_TRY_CONNECT;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncPrepareForUnknownDevice
 *
 * Sync step: handles a device that is not registered yet.
 */
static u8 __wudSyncPrepareForUnknownDevice(void)
{
    WUDDevInfo* pWork = &_wudDiscWork;

    pWork->status = 1;
    pWork->sync_type = __rvl_wudcb.syncType == WUD_SYNC_TYPE_STANDARD ? 0 : 1;

    WUD_BDCPY(pWork->devAddr, _wudDiscResp.devAddr);
    memcpy(pWork->conf.devName, _wudDiscResp.devName, sizeof(_wudDiscResp.devName));
    memset(pWork->linkKey, 0, LINK_KEY_LEN);

    return WUD_STATE_SYNC_TRY_CONNECT;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncTryConnect
 *
 * Sync step: opens the HID connection to the found device.
 */
// 0x80386380
static u8 __wudSyncTryConnect(void)
{
    WUDSyncState nextState = WUD_STATE_ERROR;

    if (WUD_DEV_NAME_IS_CNT(_wudDiscResp.devName))
    {
        _wudDiscWork.status = 2;
        BTA_HhOpen(_wudDiscWork.devAddr, BTA_HH_PROTO_RPT_MODE, BTA_SEC_AUTHENTICATE);
        nextState = WUD_STATE_SYNC_6;
    }

    if (WUDIsLinkedWBC() && WUD_DEV_NAME_IS_WBC(_wudDiscResp.devName))
    {
        WUDDevInfo* pInfo = __wudGetWbcDevice();
        if (pInfo)
        {
            if (pInfo->status > 1)
            {
                return nextState;
            }
            if (WUD_BDCMP(_wudDiscResp.devAddr, pInfo->devAddr) != 0)
            {
                WUDiMoveBottomStdDevInfoPtr(pInfo);
                WUDiRemoveDevice(pInfo->devAddr);
            }
        }
        _wudDiscWork.status = 2;
        BTA_HhOpen(_wudDiscWork.devAddr, BTA_HH_PROTO_RPT_MODE, BTA_SEC_AUTHENTICATE);
        nextState = WUD_STATE_SYNC_6;
    }
    return nextState;
}

/*
 * __wudSetPinCode
 *
 * Replies to a PIN request with the reversed address of the console.
 */
static int __wudSetPinCode(BD_ADDR addr)
{
    BD_ADDR pin;
    BD_ADDR_PTR pAddr;

    pAddr = __rvl_wudcb.syncType == WUD_SYNC_TYPE_STANDARD ? __rvl_wudcb.hostAddr : addr;

    if (_wudDiscWork.sync_type == 4)
    {
        WUDiRemoveDevice(_wudDiscWork.devAddr);
        btm_remove_acl(_wudDiscWork.devAddr);
    }

    _wudDiscWork.unk_0x5A = 1;

    __wudReverseAddr(pin, pAddr);
    BTA_DmPinReply(addr, TRUE, BD_ADDR_LEN, pin);

    return 0;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudIsBusyLinkKeyCmd
 *
 * Returns whether a stored link key command is still running.
 */
static BOOL __wudIsBusyLinkKeyCmd(void)
{
    return __rvl_wudcb.linkKeyState != WUD_STATE_START ? TRUE : FALSE;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudIsBusyScCmd
 *
 * Returns whether the system configuration is busy with a background job.
 */
static BOOL __wudIsBusyScCmd(void)
{
    return SCCheckStatus() == SC_STATUS_BUSY ? TRUE : FALSE;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncVirginStandard
 *
 * Sync step: registers a newly found standard (or Balance Board) device.
 */
// 0x803864E0
static u8 __wudSyncVirginStandard(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;

    if (WUDIsLinkedWBC() && WUD_DEV_NAME_IS_CNT(_wudDiscWork.conf.devName))
    {
        pInfo = __wudGetWbcDevice();
        if (pInfo && __wudGetStdDevNumber() == WUD_MAX_DEV_ENTRY_FOR_STD)
        {
            pInfo = p->stdListTail->prev->devInfo;
            WUDiMoveBottomStdDevInfoPtr(pInfo);
            WUDiRemoveDevice(pInfo->devAddr);
        }
    }
    if (__wudGetStdDevNumber() == WUD_MAX_DEV_ENTRY_FOR_STD)
    {
        pInfo = __wudGetOldestStdDevice();
        WUDiRemoveDevice(pInfo->devAddr);
    }

    pInfo = __wudGetNewDevInfo();
    if (!pInfo)
    {
        return WUD_STATE_ERROR;
    }
    if (pInfo->status != 0)
    {
        return WUD_STATE_ERROR;
    }
    memcpy(pInfo, &_wudDiscWork, sizeof(WUDDevInfo));

    WUDiRegisterDevice(pInfo->devAddr);
    WUDiMoveTopStdDevInfoPtr(pInfo);

    if (WUDIsLinkedWBC() && WUD_DEV_NAME_IS_WBC(pInfo->conf.devName))
    {
        WUDiMoveTopOfUnusedStdDevice(pInfo);
        memset(&_scArray.devices[WUD_WBC_SC_INDEX], 0, sizeof(SCBtDeviceInfo));
        WUD_BDCPY(_scArray.devices[WUD_WBC_SC_INDEX].addr, pInfo->devAddr);
        memcpy(&_scArray.devices[WUD_WBC_SC_INDEX].info, &pInfo->conf, sizeof(SCDevInfo));
        memcpy(_scArray.devices[WUD_WBC_SC_INDEX].info.at_0x14, pInfo->linkKey, LINK_KEY_LEN);
        __wudPrepareWBCDevInfo(pInfo->devAddr, pInfo->linkKey, &pInfo->conf);
    }
    WUDiSetDevAddrForHandle(pInfo->devHandle, pInfo->devAddr);

    return WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
}

/*
 * __wudSyncStoredDevInfoToNand
 *
 * Sync step: stores the device table to NAND.
 */
// 0x803868D0
static u8 __wudSyncStoredDevInfoToNand(void)
{
    WUDSyncState nextState = WUD_STATE_SYNC_COMPLETE;
    u8 i;
    WUDDevInfoList* pIt;

    if (__wudIsBusyScCmd())
    {
        return WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND;
    }

    memset(&_scArray.regist, 0, sizeof(SCBtDeviceInfo) * WUD_MAX_DEV_ENTRY_FOR_STD);

    _scArray.numRegist = __wudGetStdDevNumber();

    for (pIt = __rvl_wudcb.stdListHead, i = 0; pIt != NULL; i++, pIt = pIt->next)
    {
        WUD_BDCPY(_scArray.regist[i].addr, pIt->devInfo->devAddr);

        memcpy(&_scArray.regist[i].info, &pIt->devInfo->conf, sizeof(SCDevInfo));
    }

    if (!SCSetBtDeviceInfoArray(&_scArray))
    {
        return WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND;
    }
    nextState = WUD_STATE_SYNC_SC_FLUSH;
    if (WUDIsLinkedWBC() && WUD_DEV_NAME_IS_WBC(_wudDiscWork.conf.devName) && SCGetProductGameRegion() == 0)
    {
        nextState = WUD_STATE_WII_FIT_OPEN;
    }
    return nextState;
}

/*
 * __wudOpenWiiFitCallback
 *
 * NAND callback for the Wii Fit save open.
 */
// 0x803869F0
static void __wudOpenWiiFitCallback(s32 result, NANDCommandBlock* block)
{
    if (__rvl_wudcb.syncState != WUD_STATE_START)
    {
        __rvl_wudcb.syncState = result == NAND_RESULT_OK ? WUD_STATE_WII_FIT_SEEK : WUD_STATE_SYNC_SC_FLUSH;
    }
    if (__rvl_wudcb.deleteState != WUD_STATE_START)
    {
        __rvl_wudcb.deleteState = result == NAND_RESULT_OK ? WUD_STATE_WII_FIT_SEEK : WUD_STATE_DELETE_CLEANUP_SETTING;
    }
    _wudNandLocked = FALSE;
}

/*
 * __wudOpenWiiFitFile
 *
 * Opens the Wii Fit save file to update the Balance Board pairing.
 */
static void __wudOpenWiiFitFile(void)
{
    const char* path = WUD_WII_FIT_PATH;
    if (_wudNandLocked)
    {
        return;
    }
    _wudNandLocked = TRUE;
    NANDOpenAsync(path, &_wudNandFileInfo, NAND_ACCESS_WRITE, __wudOpenWiiFitCallback, &_wudNandBlock);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSeekWiiFitCallback
 *
 * NAND callback for the Wii Fit save seek.
 */
// 0x80386A60
static void __wudSeekWiiFitCallback(s32 result, NANDCommandBlock* block)
{
    if (__rvl_wudcb.syncState != WUD_STATE_START)
    {
        __rvl_wudcb.syncState = result == WUD_WII_FIT_PAIRING_POS ? WUD_STATE_WII_FIT_UPDATE : WUD_STATE_SYNC_SC_FLUSH;
    }
    if (__rvl_wudcb.deleteState != WUD_STATE_START)
    {
        __rvl_wudcb.deleteState = result == WUD_WII_FIT_PAIRING_POS ? WUD_STATE_WII_FIT_UPDATE : WUD_STATE_DELETE_CLEANUP_SETTING;
    }
    _wudNandLocked = FALSE;
}

/*
 * __wudSeekWiiFitFile
 *
 * Seeks to the pairing record in the Wii Fit save file.
 */
static void __wudSeekWiiFitFile(void)
{
    if (_wudNandLocked)
    {
        return;
    }
    _wudNandLocked = TRUE;
    NANDSeekAsync(&_wudNandFileInfo, WUD_WII_FIT_PAIRING_POS, NAND_SEEK_BEG, __wudSeekWiiFitCallback, &_wudNandBlock);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudUpdateWiiFitCallback
 *
 * NAND callback for the Wii Fit save write.
 */
// 0x80386AE0
static void __wudUpdateWiiFitCallback(s32 result, NANDCommandBlock* block)
{
    if (__rvl_wudcb.syncState != WUD_STATE_START)
    {
        __rvl_wudcb.syncState = result == 132 ? WUD_STATE_WII_FIT_CLOSE : WUD_STATE_SYNC_SC_FLUSH;
    }
    if (__rvl_wudcb.deleteState != WUD_STATE_START)
    {
        __rvl_wudcb.deleteState = result == 132 ? WUD_STATE_WII_FIT_CLOSE : WUD_STATE_DELETE_CLEANUP_SETTING;
    }
    _wudNandLocked = FALSE;
}

/*
 * __wudUpdateWiiFitFile
 *
 * Writes the Balance Board pairing record into the Wii Fit save file.
 */
static void __wudUpdateWiiFitFile(void)
{
    u8* crc;
    if (_wudNandLocked)
    {
        return;
    }
    crc = (u8*)&_wudNandWbcInfo.crc;
    _wudNandLocked = TRUE;
    NANDWriteAsync(&_wudNandFileInfo, &_wudNandWbcInfo, 132, __wudUpdateWiiFitCallback, &_wudNandBlock);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudCloseWiiFitCallback
 *
 * NAND callback for the Wii Fit save close.
 */
// 0x80386B50
static void __wudCloseWiiFitCallback(s32 result, NANDCommandBlock* block)
{
    if (__rvl_wudcb.syncState != WUD_STATE_START)
    {
        __rvl_wudcb.syncState = WUD_STATE_SYNC_SC_FLUSH;
    }
    if (__rvl_wudcb.deleteState != WUD_STATE_START)
    {
        __rvl_wudcb.deleteState = WUD_STATE_DELETE_CLEANUP_SETTING;
    }
    _wudNandLocked = FALSE;
}

/*
 * __wudCloseWiiFit
 *
 * Closes the Wii Fit save file.
 */
static void __wudCloseWiiFit(void)
{
    if (_wudNandLocked)
    {
        return;
    }
    _wudNandLocked = TRUE;
    NANDCloseAsync(&_wudNandFileInfo, __wudCloseWiiFitCallback, &_wudNandBlock);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncScFlush
 *
 * Flushes the system configuration after the device table changed.
 */
static void __wudSyncScFlush(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();
    p->syncState = WUD_STATE_SYNC_13;
    OSRestoreInterrupts(enabled);

    SCFlushAsync(__wudSyncFlushCallback);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncVirginSimple
 *
 * Sync step: registers a newly found simple (temporary) device.
 */
static u8 __wudSyncVirginSimple(void)
{
    WUDDevInfo* pInfo;

    if (__wudGetSmpDevNumber() == WUD_MAX_DEV_ENTRY_FOR_SMP)
    {
        pInfo = __wudGetOldestSmpDevice();
        WUDiRemoveDevice(pInfo->devAddr);
    }

    pInfo = __wudGetNewDevInfo();
    if (!pInfo)
    {
        return WUD_STATE_ERROR;
    }
    if (pInfo->status != 0)
    {
        return WUD_STATE_ERROR;
    }
    memcpy(pInfo, &_wudDiscWork, sizeof(WUDDevInfo));

    WUDiRegisterDevice(pInfo->devAddr);
    WUDiMoveTopSmpDevInfoPtr(pInfo);

    WUDiSetDevAddrForHandle(pInfo->devHandle, pInfo->devAddr);

    return WUD_STATE_SYNC_COMPLETE;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncChangeSmp2Std
 *
 * Sync step: turns a registered simple device into a standard one.
 */
static u8 __wudSyncChangeSmp2Std(void)
{
    WUDiMoveBottomSmpDevInfoPtr(&_wudDiscWork);
    WUDiRemoveDevice(__rvl_wudcb.smpListTail->devInfo->devAddr);
    return __wudSyncVirginStandard();
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncRegisterDevice
 *
 * Sync step: registers the found device with the stack.
 */
static u8 __wudSyncRegisterDevice(void)
{
    WUDSyncState nextState;

    switch (_wudDiscWork.sync_type)
    {
    case 1:
    {
        nextState = WUD_STATE_SYNC_VIRGIN_SIMPLE;
        break;
    }

    case 0:
    {
        nextState = WUD_STATE_SYNC_VIRGIN_STANDARD;
        break;
    }

    case 5:
    {
        nextState = WUD_STATE_SYNC_CHANGE_SIMPLE_TO_STANDARD;
        break;
    }

    case 3:
    {
        nextState = WUD_STATE_SYNC_COMPLETE;
        break;
    }

    case 4:
    {
        nextState = WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
        break;
    }

    case 2:
    {
        nextState = WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
        break;
    }

    default:
    {
        // UB
        break;
    }
    }

    return nextState;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncStoredLinkKeyToE2prom
 *
 * Sync step: reads or writes the stored link keys.
 */
static u8 __wudSyncStoredLinkKeyToE2prom(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;

    if (__wudIsBusyLinkKeyCmd())
    {
        return WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
    }

    if (WUDIsLinkedWBC() && WUD_DEV_NAME_IS_WBC(_wudDiscWork.conf.devName))
    {
        return WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND;
    }
    pInfo = WUDiGetDevInfo(_wudDiscWork.devAddr);

    p->linkKeyState = WUD_STATE_LINK_KEY_WRITING;

    BTM_WriteStoredLinkKey(1, &pInfo->devAddr, &pInfo->linkKey, __wudLinkKeyEventStackCallback);

    return WUD_STATE_SYNC_WAIT_FOR_STORING;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncWaitForStoring
 *
 * Sync step: waits for the link key store to finish.
 */
static u8 __wudSyncWaitForStoring(void)
{
    return !__wudIsBusyLinkKeyCmd() ? WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND
                                   : WUD_STATE_SYNC_WAIT_FOR_STORING;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncWaitForReading
 *
 * Sync step: waits for the link key read to finish.
 */
static u8 __wudSyncWaitForReading(void)
{
    WUDSyncState nextState = WUD_STATE_SYNC_WAIT_FOR_READING;

    if (!__wudIsBusyLinkKeyCmd())
    {
        nextState = WUD_STATE_SYNC_VIRGIN_STANDARD;
        WUDiRemoveDevice(__rvl_wudcb.pairAddr);
    }

    return nextState;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncComplete
 *
 * Sync step: finishes a successful sync.
 */
static u8 __wudSyncComplete(void)
{
    __rvl_wudcb.syncedNum++;

    memset(&_wudDiscWork, 0, sizeof(WUDDevInfo));

    return __rvl_wudcb.syncType == WUD_SYNC_TYPE_STANDARD
             ? WUD_STATE_SYNC_DONE
             : WUD_STATE_SYNC_PREPARE_SEARCH;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncError
 *
 * Sync step: finishes a failed sync.
 */
static u8 __wudSyncError(void)
{
    memset(&_wudDiscWork, 0, sizeof(WUDDevInfo));

    return __rvl_wudcb.syncType == WUD_SYNC_TYPE_STANDARD
             ? WUD_STATE_SYNC_DONE
             : WUD_STATE_SYNC_PREPARE_SEARCH;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSyncDone
 *
 * Sync step: reports the result to the sync callbacks and resets the sync state.
 */
// 0x80386BA0
static u8 __wudSyncDone(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    int i;
    WUDSyncDeviceCallback pSyncCallback;

    if (p->syncSkipChecks)
    {
        for (i = 0; i < WUD_MAX_DEV_ENTRY; i++)
        {
            pInfo = __wudGetDevInfoByIndex(i);

            if (pInfo->status == 8)
            {
                WUDSetSniffMode(pInfo->devAddr, 8);
                return WUD_STATE_SYNC_DONE;
            }
        }
    }

    OSCancelAlarm(&p->alarm);

    if (!_wudAbortSync)
    {
        WUDSetVisibility(FALSE, TRUE);
    }

    pSyncCallback = p->syncType == WUD_SYNC_TYPE_STANDARD ? p->syncStdCB : p->syncSmpCB;

    if (pSyncCallback != NULL)
    {
        pSyncCallback(WUD_RESULT_SYNC_DONE, p->syncedNum);
    }

    return WUD_STATE_START;
}

/*
 * __wudSyncHandler
 *
 * State machine of the device sync, run from the sync alarm.
 */
// 0x80386D00
static void __wudSyncHandler(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    switch (p->syncState)
    {
    case WUD_STATE_SYNC_PREPARE_SEARCH:
    {
        p->syncState = __wudSyncPrepareSearch();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_START_SEARCH:
        p->syncState = __wudSyncWaitForStartSearch();
        break;

    case WUD_STATE_SYNC_START_SEARCH:
    {
        p->syncState = __wudSyncStartSearch();
        break;
    }

    case WUD_STATE_SYNC_CHECK_SEARCH_RESULT:
    {
        p->syncState = __wudSyncCheckSearchResult();
        break;
    }

    case WUD_STATE_SYNC_IS_EXISTED_DEVICE:
    {
        p->syncState = __wudSyncIsExistedDevice();
        break;
    }

    case WUD_STATE_SYNC_PREPARE_FOR_EXISTED_DEVICE:
    {
        p->syncState = __wudSyncPrepareForExistedDevice();
        break;
    }

    case WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE:
    {
        p->syncState = __wudSyncPrepareForUnknownDevice();
        break;
    }

    case WUD_STATE_SYNC_TRY_CONNECT:
    {
        p->syncState = __wudSyncTryConnect();
        break;
    }

    case WUD_STATE_SYNC_REGISTER_DEVICE:
    {
        p->syncState = __wudSyncRegisterDevice();
        break;
    }

    case WUD_STATE_SYNC_VIRGIN_SIMPLE:
    {
        p->syncState = __wudSyncVirginSimple();
        break;
    }

    case WUD_STATE_SYNC_VIRGIN_STANDARD:
    {
        p->syncState = __wudSyncVirginStandard();
        break;
    }

    case WUD_STATE_SYNC_CHANGE_SIMPLE_TO_STANDARD:
    {
        p->syncState = __wudSyncChangeSmp2Std();
        break;
    }

    case WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM:
    {
        p->syncState = __wudSyncStoredLinkKeyToE2prom();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_STORING:
    {
        p->syncState = __wudSyncWaitForStoring();
        break;
    }

    case WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND:
    {
        p->syncState = __wudSyncStoredDevInfoToNand();
        break;
    }

    case WUD_STATE_SYNC_SC_FLUSH:
    {
        __wudSyncScFlush();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_READING:
    {
        p->syncState = __wudSyncWaitForReading();
        break;
    }

    case WUD_STATE_SYNC_COMPLETE:
    {
        p->syncState = __wudSyncComplete();
        break;
    }

    case WUD_STATE_ERROR:
    {
        p->syncState = __wudSyncError();
        break;
    }

    case WUD_STATE_SYNC_DONE:
    {
        p->syncState = __wudSyncDone();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT:
    {
        p->syncState = __wudSyncWaitForSearchResult();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_INCOMING:
        p->syncState = __wudSyncWaitForIncoming();
        break;
    case WUD_STATE_WII_FIT_OPEN:
        __wudOpenWiiFitFile();
        break;
    case WUD_STATE_WII_FIT_SEEK:
        __wudSeekWiiFitFile();
        break;
    case WUD_STATE_WII_FIT_UPDATE:
        __wudUpdateWiiFitFile();
        break;
    case WUD_STATE_WII_FIT_CLOSE:
        __wudCloseWiiFit();
        break;
    case WUD_STATE_SYNC_6:
    case WUD_STATE_SYNC_9:
    case WUD_STATE_SYNC_13:
    case WUD_STATE_SYNC_CANCEL_SEARCH:
    {
        break;
    }

    default:
    {
        break;
    }
    }
}

/*
 * __wudSyncHandler0
 *
 * Alarm entry of __wudSyncHandler: switches to the handler stack.
 */
// 0x803876D0
static void __wudSyncHandler0(OSAlarm* pAlarm, OSContext* pContext)
{
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)__wudSyncHandler, (u32)(_wudHandlerStack + sizeof(_wudHandlerStack)));
}

/*
 * __wudDeleteFlushCallback
 *
 * Settings flush completion for the delete-all sequence.
 */
// 0x803876F0
static void __wudDeleteFlushCallback(u32 status)
{
    WUDControlBlock* p = &__rvl_wudcb;

    if (p->deleteState == WUD_STATE_START)
    {
        return;
    }

    if (status == SC_STATUS_OK)
    {
        p->deleteState = WUD_STATE_DELETE_DONE;
    }
    else
    {
        p->deleteState = WUD_STATE_DELETE_DONE;
    }
}

/*
 * __wudDeleteDisallowIncoming
 *
 * Delete step: stops the console accepting connections.
 */
static WUDDeleteState __wudDeleteDisallowIncoming(void)
{
    BTA_DmSetVisibility(FALSE, FALSE);
    return WUD_STATE_DELETE_DISCONNECT_ALL;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudDeleteDisconnectAll
 *
 * Delete step: disconnects all controllers.
 */
// 0x80387710
static WUDDeleteState __wudDeleteDisconnectAll(void)
{
    int i;
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        pInfo = &p->stdDevs[i];

        if (pInfo->status > 1)
        {
            btm_remove_acl(pInfo->devAddr);
        }
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
    {
        pInfo = &p->smpDevs[i];

        if (pInfo->status > 1)
        {
            btm_remove_acl(pInfo->devAddr);
        }
    }

    return WUD_STATE_DELETE_CLEANUP_DATABASE;
}

/*
 * __wudDeleteCleanupDatabase
 *
 * Delete step: removes every registered device from the stack and the tables.
 */
// 0x803877B0
static WUDDeleteState __wudDeleteCleanupDatabase(void)
{
    int i;
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;

    if (__wudGetLinkNumber() > 0)
    {
        return WUD_STATE_DELETE_CLEANUP_DATABASE;
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        pInfo = &p->stdDevs[i];

        if (pInfo->status == 1)
        {
            WUDiRemoveDevice(pInfo->devAddr);
        }
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
    {
        pInfo = &p->smpDevs[i];

        if (pInfo->status == 1)
        {
            WUDiRemoveDevice(pInfo->devAddr);
        }
    }

    if (WUDIsLinkedWBC())
    {
        if (SCGetProductGameRegion() == 0)
        {
            LINK_KEY key = { 0 };
            __wudPrepareWBCDevInfo(NULL, key, NULL);
            return WUD_STATE_WII_FIT_OPEN;
        }
        else
        {
            return WUD_STATE_DELETE_CLEANUP_SETTING;
        }
    }
    else
    {
        return WUD_STATE_DELETE_CLEANUP_SETTING;
    }
}

/*
 * __wudDeleteCleanupSetting
 *
 * Delete step: stores the cleaned device tables.
 */
static void __wudDeleteCleanupSetting(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL success = FALSE;

    if (SCCheckStatus() == SC_STATUS_BUSY)
    {
        return;
    }

    memset(&_scArray, 0, sizeof(SCBtDeviceInfoArray));
    memset(&_spArray, 0, sizeof(_spArray));
    success |= SCSetBtDeviceInfoArray(&_scArray);
    success |= SCSetBtCmpDevInfoArray(&_spArray);

    if (success)
    {
        p->deleteState = WUD_STATE_DELETE_6;
        SCFlushAsync(__wudDeleteFlushCallback);
    }
    else
    {
        p->deleteState = WUD_STATE_DELETE_DONE;
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudDeleteDone
 *
 * Delete step: reports completion to the clear-device callback.
 */
static WUDDeleteState __wudDeleteDone(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    WUDSetVisibility(FALSE, WUDGetConnectable());

    OSCancelAlarm(&p->alarm);
    p->deleteState = WUD_STATE_START;

    if (p->clearDevCB)
    {
        p->clearDevCB(WUD_RESULT_DELETE_COMPLETE);
    }

    return WUD_STATE_START;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudDeleteHandler
 *
 * State machine of the device clear, run from the delete alarm.
 */
// 0x803879C0
static void __wudDeleteHandler(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    p->syncState = WUD_STATE_START;

    switch (p->deleteState)
    {
    case WUD_STATE_DELETE_DISALLOW_INCOMING:
    {
        p->deleteState = __wudDeleteDisallowIncoming();
        break;
    }

    case WUD_STATE_DELETE_DISCONNECT_ALL:
    {
        p->deleteState = __wudDeleteDisconnectAll();
        break;
    }

    case WUD_STATE_DELETE_CLEANUP_DATABASE:
    {
        p->deleteState = __wudDeleteCleanupDatabase();
        break;
    }

    case WUD_STATE_DELETE_CLEANUP_SETTING:
    {
        __wudDeleteCleanupSetting();
        break;
    }

    case WUD_STATE_DELETE_DONE:
    {
        p->deleteState = __wudDeleteDone();
        break;
    }

    case WUD_STATE_WII_FIT_OPEN:
        __wudOpenWiiFitFile();
        break;
    case WUD_STATE_WII_FIT_SEEK:
        __wudSeekWiiFitFile();
        break;
    case WUD_STATE_WII_FIT_UPDATE:
        __wudUpdateWiiFitFile();
        break;
    case WUD_STATE_WII_FIT_CLOSE:
        __wudCloseWiiFit();
        break;
    case WUD_STATE_DELETE_7:
    {
        break;
    }
    }
}

/*
 * __wudDeleteHandler0
 *
 * Alarm entry of __wudDeleteHandler: switches to the handler stack.
 */
// 0x80387C30
static void __wudDeleteHandler0(OSAlarm* pAlarm, OSContext* pContext)
{
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)__wudDeleteHandler, (u32)(_wudHandlerStack + sizeof(_wudHandlerStack)));
}

/*
 * __wudStackGetStoredLinkKey
 *
 * Stack setup step: checks the stored device info.
 */
static WUDStackState __wudStackGetStoredLinkKey(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    // Set by BTA_HH_ENABLE_EVT
    if (p->hhFlags == 1)
    {
        p->linkKeyState = WUD_STATE_LINK_KEY_READING;
        BTM_ReadStoredLinkKey(NULL, __wudLinkKeyEventStackCallback);
    }

    return WUD_STATE_STACK_CHECK_DEVICE_INFO;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudStackCheckDeviceInfo
 *
 * Stack setup step: removes the devices the table does not know.
 */
// 0x80387C50
static WUDStackState __wudStackCheckDeviceInfo(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    int i;

    if (p->linkKeyState == WUD_STATE_START)
    {
        for (i = 0; i < WUD_MAX_DEV_ENTRY; i++)
        {
            pInfo = __wudGetDevInfoByIndex(i);
            if (pInfo->status == 0)
            {
                continue;
            }

            if (pInfo->unk_0x5C == 1)
            {
                p->linkKeyState = WUD_STATE_LINK_KEY_DELETING;
                BTM_DeleteStoredLinkKey(pInfo->devAddr,
                    __wudLinkKeyEventStackCallback);

                pInfo->unk_0x5C = 0;
                return WUD_STATE_STACK_CHECK_DEVICE_INFO;
            }

            if (pInfo->unk_0x5C != 3)
            {
                __wudRemoveDevInfo(pInfo->devAddr);
            }
        }

        return WUD_STATE_STACK_DONE;
    }

    return WUD_STATE_STACK_CHECK_DEVICE_INFO;
}

/*
 * __wudStackDone
 *
 * Stack setup step: marks the stack as set up.
 */
static WUDStackState __wudStackDone(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    if (p->linkKeyState == WUD_STATE_START)
    {
        OSCancelAlarm(&p->alarm);
        __wudCheckFirmwareVersion();
        return WUD_STATE_STACK_INITIALIZED;
    }

    return WUD_STATE_STACK_CHECK_DEVICE_INFO;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudStackHandler
 *
 * State machine of the stack enable, run from its alarm.
 */
// 0x80387D60
static void __wudStackHandler(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    switch (p->stackState)
    {
    case WUD_STATE_STACK_GET_STORED_LINK_KEY:
    {
        p->stackState = __wudStackGetStoredLinkKey();
        break;
    }

    case WUD_STATE_STACK_CHECK_DEVICE_INFO:
    {
        p->stackState = __wudStackCheckDeviceInfo();
        break;
    }

    case WUD_STATE_STACK_DONE:
    {
        p->stackState = __wudStackDone();
        break;
    }
    }
}

/*
 * __wudStackHandler0
 *
 * Alarm entry of __wudStackHandler: switches to the handler stack.
 */
// 0x80387EE0
static void __wudStackHandler0(OSAlarm* pAlarm, OSContext* pContext)
{
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)__wudStackHandler, (u32)(_wudHandlerStack + sizeof(_wudHandlerStack)));
}

/*
 * __wudInitWaitForDeviceUp
 *
 * Init step: waits until the Bluetooth device is up.
 */
static WUDInitState __wudInitWaitForDeviceUp(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDInitState nextState = WUD_STATE_INIT_WAIT_FOR_DEVICE_UP;

    p->waitDeviceUpFrames--;
    if (BTA_DmIsDeviceUp())
    {
        nextState = WUD_STATE_INIT_WAIT_FOR_INITIALIZATION;
    }
    return nextState;
} // no copy in retail (inlined)

/*
 * __wudInitWaitForInitialization
 *
 * Init step: waits until the system configuration is ready.
 */
static WUDInitState __wudInitWaitForInitialization(void)
{
    s32 diff = 0;
    WUDInitState nextState = WUD_STATE_INIT_WAIT_FOR_INITIALIZATION;
    s64 time = __OSGetSystemTime();

    diff = 500 - OSTicksToMilliseconds((u32)time - (u32)__OSStartTime);
    if (diff < 0 && SCCheckStatus() != SC_STATUS_BUSY)
    {
        __wudClearControlBlock();
        nextState = WUD_STATE_INIT_GET_DEV_INFO;
        if (WUDIsLinkedWBC() && SCGetProductGameRegion() == 0)
        {
            nextState = WUD_STATE_INIT_GET_DEV_INFO_FROM_WII_FIT;
            _wudNandLocked = FALSE;
            _wudNandPhase = WUD_STATE_START;
        }
    }
    return nextState;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudInitFlushCallback
 *
 * Settings flush completion for the init sequence.
 */
// 0x80387F00
static void __wudInitFlushCallback(u32 status)
{
    WUDControlBlock* p = &__rvl_wudcb;
    p->initState = WUD_STATE_INIT_DONE;
}

/*
 * __wudIsExistedDevice
 *
 * Returns whether an address is in the stored device table.
 */
static BOOL __wudIsExistedDevice(BD_ADDR addr)
{
    int i;
    for (i = 0; i < _scArray.numRegist; i++)
    {
        if (WUD_BDCMP(_scArray.devices[i].addr, addr) == 0)
        {
            return TRUE;
        }
    }
    return FALSE;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudInitDevInfo
 *
 * Init step: loads the registered devices from the system configuration.
 */
// 0x80387F20
static WUDInitState __wudInitDevInfo(void)
{
    BD_ADDR dev_addr;
    int i, j;
    u32 arrayNum;
    u8 a;
    WUDDevInfo* p_info;

    memset(&_scArray, 0, sizeof _scArray);
    memset(&_spArray, 0, sizeof _spArray);
    memset(dev_addr, 0, BD_ADDR_LEN);

    SCGetBtDeviceInfoArray(&_scArray);
    SCGetBtCmpDevInfoArray(&_spArray);

    __rvl_wudcb.syncType = WUD_SYNC_TYPE_STANDARD;
    for (i = 0, arrayNum = _scArray.numRegist, a = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (!arrayNum)
            break;

        if (!WUD_DEV_NAME_IS_CNT(_scArray.devices[i].info.devName))
            memset(&_scArray.devices[i], 0, sizeof _scArray.devices[i]);

        if (WUD_BDCMP(_scArray.devices[i].addr, dev_addr) == 0)
        {
            if (i < WUD_MAX_DEV_ENTRY_FOR_STD - 1)
            {
                for (j = i + 1; j < WUD_MAX_DEV_ENTRY_FOR_STD; j++)
                {
                    if (WUD_DEV_NAME_IS_CNT(_scArray.devices[j].info.devName))
                    {
                        memcpy(
                            &_scArray.devices[i],
                            &_scArray.devices[j],
                            sizeof _scArray.devices[i]);
                        memset(&_scArray.devices[j], 0, sizeof _scArray.devices[i]);

                        goto there;
                    }
                }
            }
        }
        else
        {
        there:
            p_info = __wudGetNewDevInfo();
            if (p_info)
            {
                WUD_BDCPY(p_info->devAddr, _scArray.devices[i].addr);
                memcpy(&p_info->conf, &_scArray.devices[i].info, sizeof p_info->conf);

                p_info->status = 1;
                p_info->sync_type = 0;
                p_info->unk_0x5C = 2;
                p_info->subclass = 2; // Reserved HID subclass.
                p_info->hhAttrMask = 0x8074;
                p_info->appID = 3;

                a++;
                arrayNum--;
            }
        }
    }

    if (WUDIsLinkedWBC() && WUD_DEV_NAME_IS_WBC(_scArray.devices[WUD_WBC_SC_INDEX].info.devName))
    {
        p_info = __wudGetNewDevInfo();
        if (!p_info)
        {
            p_info = __wudGetDevInfoByIndex(9);
            a--;
        }

        WUD_BDCPY(p_info->devAddr, _scArray.devices[WUD_WBC_SC_INDEX].addr);
        memcpy(p_info->conf.devName, _scArray.devices[WUD_WBC_SC_INDEX].info.devName, 19);
        memcpy(p_info->linkKey, _scArray.devices[WUD_WBC_SC_INDEX].info.at_0x14, LINK_KEY_LEN);

        p_info->status = 1;
        p_info->sync_type = 0;
        p_info->subclass = 2;
        p_info->hhAttrMask = 0x8074;
        p_info->appID = 3;
        p_info->unk_0x5C = 3;

        memset(&_scArray.devices[a], 0, sizeof _scArray.devices[a]);
        WUD_BDCPY(_scArray.devices[a].addr, _scArray.devices[WUD_WBC_SC_INDEX].addr);
        memcpy(_scArray.devices[a].info.devName, _scArray.devices[WUD_WBC_SC_INDEX].info.devName, 19);

        a++;
    }

    _scArray.numRegist = a;
    __rvl_wudcb.syncType = WUD_SYNC_TYPE_SIMPLE;

    for (i = 5, arrayNum = _spArray.numRegist; i >= 0; i--)
    {
        if (!arrayNum)
            break;

        if (WUD_BDCMP(_spArray.devices[i].addr, dev_addr) == 0)
            continue;

        if (__wudIsExistedDevice(_spArray.devices[i].addr))
            continue;

        p_info = __wudGetNewDevInfo();
        if (p_info)
        {
            WUD_BDCPY(p_info->devAddr, _spArray.devices[i].addr);
            memcpy(&p_info->conf, _spArray.devices[i].name, sizeof p_info->conf);
            memcpy(p_info->linkKey, _spArray.devices[i].linkKey, LINK_KEY_LEN);

            p_info->status = 1;
            p_info->sync_type = 1;
            p_info->unk_0x5C = 3;

            if (WUD_DEV_NAME_IS_CNT_01(p_info->conf.devName))
            {
                p_info->subclass = 2;
                p_info->hhAttrMask = 0x8074;
                p_info->appID = 3;
            }

            WUDiMoveTopSmpDevInfoPtr(p_info);

            arrayNum--;
        }
    }

    __rvl_wudcb.syncType = WUD_SYNC_TYPE_STANDARD;
    __rvl_wudcb.initState = WUD_STATE_INIT_UNK5;

    memset(&_spArray, 0, sizeof _spArray);
    SCSetBtDeviceInfoArray(&_scArray);
    SCSetBtCmpDevInfoArray(&_spArray);
    SCFlushAsync(__wudInitFlushCallback);

    return WUD_STATE_INIT_DONE;
}

/*
 * __wudInitDone
 *
 * Init step: enables Bluetooth and finishes the init sequence.
 */
static WUDInitState __wudInitDone(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    OSCancelAlarm(&p->alarm);
    p->libStatus = WUD_LIB_STATUS_1;

    BTA_EnableBluetooth(__wudSecurityEventStackCallback);
    return WUD_STATE_INIT_INITIALIZED;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudNandResultCallback
 *
 * NAND callback of the Wii Fit pairing read.
 */
// 0x80388470
static void __wudNandResultCallback(s32 result, NANDCommandBlock* block)
{
    _wudNandLocked = FALSE;
    switch (_wudNandPhase)
    {
    case WUD_NAND_OPEN:
        _wudNandPhase = result == NAND_RESULT_OK ? _wudNandPhase + 1 : WUD_STATE_ERROR;
        break;
    case WUD_NAND_SEEK:
        _wudNandPhase = result == 0 ? _wudNandPhase + 1 : WUD_NAND_CLOSE;
        break;
    case WUD_NAND_READ:
        _wudNandPhase = result == WUD_WII_FIT_SAVE_SIZE ? _wudNandPhase + 1 : WUD_NAND_CLOSE;
        break;
    default:
        _wudNandPhase = WUD_NAND_DONE;
        break;
    }
}

/*
 * __wudNandFlushCallback
 *
 * Settings flush completion for the Wii Fit pairing read.
 */
// 0x803884F0
static void __wudNandFlushCallback(u32 status)
{
    _wudNandLocked = FALSE;
    _wudNandPhase++;
}

/*
 * __wudCalcWiiFitCrc1
 *
 * Computes the Wii Fit pairing record checksum.
 */
static u32 __wudCalcWiiFitCrc1(void* buffer, u32 bytes)
{
    u16* data = buffer;
    u32 hi = 0;
    u16 lo = 0;
    u32 i;
    u32 length = bytes / sizeof(*data);
    for (i = 0; i < length; i++, data++)
    {
        hi += *data;
        lo += ~*data;
    }
    return (u16)hi << 16 | lo;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudCalcWiiFitCrc2
 *
 * Continues the Wii Fit pairing record checksum.
 */
static u32 __wudCalcWiiFitCrc2(void* buffer, u32 bytes, u32 crc)
{
    u16* data = buffer;
    u32 hi = (u16)(crc >> 16);
    u16 lo = (u16)crc;
    u32 i;
    u32 length = bytes / sizeof(*data);
    for (i = 0; i < length; i++, data++)
    {
        hi += *data;
        lo += ~*data;
    }
    return (u16)hi << 16 | lo;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetDevInfoFromWiiFit
 *
 * Init step: reads the Balance Board pairing from the Wii Fit save file.
 */
// 0x80388510
static WUDInitState __wudGetDevInfoFromWiiFit(void)
{
    const char* path = WUD_WII_FIT_PATH;
    const char* title = "RFNJ";
    u8 zero[16] = { 0 };
    WUDInitState nextState = WUD_STATE_INIT_GET_DEV_INFO_FROM_WII_FIT;
    s32 result;
    u32 savedCrc;
    u32 actualCrc;

    if (_wudNandLocked)
    {
        return nextState;
    }
    if (!_wudNandBufPtr || ((u32)_wudNandBufPtr & 31) != 0)
    {
#line 2745
        OSPanic(__FILE__, __LINE__, "Error: the workarea for synchronizing WBC pairing information is not allocated.\n");
    }
    switch (_wudNandPhase)
    {
    case WUD_STATE_START:
        result = NANDInit();
        _wudNandPhase = result == NAND_RESULT_OK ? WUD_NAND_OPEN : WUD_STATE_ERROR;
        break;
    case WUD_NAND_OPEN:
        if (SCGetProductGameRegion() == 0)
        {
            _wudNandLocked = TRUE;
            _wudNandWbcCrc = 0;
            result = NANDOpenAsync(path, &_wudNandFileInfo, NAND_ACCESS_READ, __wudNandResultCallback, &_wudNandBlock);
        }
        else
        {
            _wudNandPhase = WUD_NAND_DONE;
        }
        break;
    case WUD_NAND_SEEK:
        _wudNandLocked = TRUE;
        result = NANDSeekAsync(&_wudNandFileInfo, 0, NAND_SEEK_BEG, __wudNandResultCallback, &_wudNandBlock);
        break;
    case WUD_NAND_READ:
        _wudNandLocked = TRUE;
        result = NANDReadAsync(&_wudNandFileInfo, _wudNandBufPtr, WUD_WII_FIT_SAVE_SIZE, __wudNandResultCallback, &_wudNandBlock);
        break;
    case WUD_NAND_GET_DEV_INFO:
        memcpy(&_wudNandWbcInfo, _wudNandBufPtr + WUD_WII_FIT_PAIRING_POS, WUD_WII_FIT_PAIRING_SIZE);
        memcpy(&savedCrc, _wudNandBufPtr + WUD_WII_FIT_PAIRING_POS + WUD_WII_FIT_PAIRING_SIZE, sizeof(savedCrc));
        _wudNandWbcCrc = __wudCalcWiiFitCrc1(_wudNandBufPtr, WUD_WII_FIT_PAIRING_POS);
        actualCrc = __wudCalcWiiFitCrc2(_wudNandBufPtr + WUD_WII_FIT_PAIRING_POS,
            WUD_WII_FIT_PAIRING_SIZE,
            _wudNandWbcCrc);
        if (savedCrc != actualCrc)
        {
            _wudNandPhase = WUD_NAND_CLOSE;
            break;
        }
        if (WUD_BDCMP(_wudNandWbcInfo.devAddr, zero) == 0)
        {
            _wudNandPhase = WUD_NAND_CLOSE;
            break;
        }
        if (memcmp(OSGetAppGamename(), title, 4) != 0 && memcmp(_wudNandWbcInfo.linkKey, zero, LINK_KEY_LEN) == 0)
        {
            _wudNandPhase = WUD_NAND_CLOSE;
            break;
        }
        memset(_wudNandBufPtr, 0, WUD_WII_FIT_SAVE_SIZE);
        memset(&_scArray, 0, sizeof(_scArray));
        SCGetBtDeviceInfoArray(&_scArray);
        WUD_BDCPY(_scArray.devices[WUD_WBC_SC_INDEX].addr, _wudNandWbcInfo.devAddr);
        memcpy(&_scArray.devices[WUD_WBC_SC_INDEX].info, &_wudNandWbcInfo.info, sizeof(SCDevInfo));
        memcpy(_scArray.devices[WUD_WBC_SC_INDEX].info.at_0x14, _wudNandWbcInfo.linkKey, LINK_KEY_LEN);
        SCSetBtDeviceInfoArray(&_scArray);
        _wudNandLocked = TRUE;
        SCFlushAsync(__wudNandFlushCallback);
        break;
    case WUD_NAND_CLOSE:
        _wudNandLocked = TRUE;
        result = NANDCloseAsync(&_wudNandFileInfo, __wudNandResultCallback, &_wudNandBlock);
        break;
    default:
        nextState = WUD_STATE_INIT_GET_DEV_INFO;
        break;
    }
    return nextState;
}

/*
 * __wudInitHandler
 *
 * State machine of the library init, run from the init alarm.
 */
// 0x80388950
static void __wudInitHandler(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    switch (p->initState)
    {
    case WUD_STATE_INIT_WAIT_FOR_DEVICE_UP:
        p->initState = __wudInitWaitForDeviceUp();
        break;
    case WUD_STATE_INIT_WAIT_FOR_INITIALIZATION:
        p->initState = __wudInitWaitForInitialization();
        break;
    case WUD_STATE_INIT_GET_DEV_INFO:
        __wudInitDevInfo();
        break;
    case WUD_STATE_INIT_DONE:
        p->initState = __wudInitDone();
        break;
    case WUD_STATE_INIT_GET_DEV_INFO_FROM_WII_FIT:
        p->initState = __wudGetDevInfoFromWiiFit();
        break;
    }
}

/*
 * __wudInitHandler0
 *
 * Alarm entry of __wudInitHandler: switches to the handler stack.
 */
// 0x80388AA0
static void __wudInitHandler0(OSAlarm* pAlarm, OSContext* pContext)
{
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)__wudInitHandler, (u32)(_wudHandlerStack + sizeof(_wudHandlerStack)));
}

/*
 * __wudShutdownFlushCallback
 *
 * Settings flush completion for the shutdown sequence.
 */
// 0x80388AC0
static void __wudShutdownFlushCallback(u32 status)
{
    WUDControlBlock* p = &__rvl_wudcb;

    p->shutdownState = WUD_STATE_SHUTDOWN_DONE;
}

/*
 * __wudShutdownStoreSetting
 *
 * Flushes the controller map table at shutdown.
 */
static void __wudShutdownStoreSetting(void)
{
    BOOL success = _wudReadNand;

    if (SCCheckStatus() == SC_STATUS_BUSY)
    {
        return;
    }

    success &= SCSetBtDeviceInfoArray(&_scArray);
    success &= SCSetBtCmpDevInfoArray(&_spArray);

    if (success)
    {
        __rvl_wudcb.shutdownState = WUD_STATE_SHUTDOWN_FLUSH_SETTINGS;
        SCFlushAsync(__wudShutdownFlushCallback);
    }
    else
    {
        __rvl_wudcb.shutdownState = WUD_STATE_SHUTDOWN_DONE;
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudShutdownDone
 *
 * Shutdown step: cleans up the BTA stack.
 */
static void __wudShutdownDone(void)
{
    OSCancelAlarm(&__rvl_wudcb.alarm);
    BTA_DisableBluetooth();
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudShutdownHandler
 *
 * State machine of the shutdown, run from its alarm.
 */
// 0x80388AE0
static void __wudShutdownHandler(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    switch (p->shutdownState)
    {
    case WUD_STATE_SHUTDOWN_STORE_SETTINGS:
        __wudShutdownStoreSetting();
        break;
    case WUD_STATE_SHUTDOWN_DONE:
        __wudShutdownDone();
        break;
    }
}

/*
 * __wudShutdownHandler0
 *
 * Alarm entry of __wudShutdownHandler: switches to the handler stack.
 */
// 0x80388BA0
static void __wudShutdownHandler0(OSAlarm* pAlarm, OSContext* pContext)
{
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)__wudShutdownHandler, (u32)(_wudHandlerStack + sizeof(_wudHandlerStack)));
}

/*
 * __wudClearControlBlock
 *
 * Initialises the control block, the device tables and the BTA stack hooks.
 */
// 0x80388BC0
static void __wudClearControlBlock(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    int i;

    for (i = 0; i < WUD_MAX_DEV_ENTRY; i++)
    {
        WUDiSetDevAddrForHandle(i, NULL);
        WUDiSetQueueSizeForHandle(i, 0);
        WUDiSetNotAckNumForHandle(i, 0);
    }

    p->smpListTail = &p->smpList[WUD_MAX_DEV_ENTRY_FOR_SMP - 1];
    p->smpListHead = &p->smpList[0];

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
    {
        p->smpList[i].devInfo = &p->smpDevs[WUD_MAX_DEV_ENTRY_FOR_SMP - 1 - i];
        p->smpList[i].prev = i == 0 ? NULL : &p->smpList[i - 1];
        p->smpList[i].next = i == WUD_MAX_DEV_ENTRY_FOR_SMP - 1 ? NULL : &p->smpList[i + 1];
    }

    p->stdListTail = &p->stdList[WUD_MAX_DEV_ENTRY_FOR_STD - 1];
    p->stdListHead = &p->stdList[0];

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        p->stdList[i].devInfo = &p->stdDevs[i];
        p->stdList[i].prev = i == 0 ? NULL : &p->stdList[i - 1];
        p->stdList[i].next = i == WUD_MAX_DEV_ENTRY_FOR_STD - 1 ? NULL : &p->stdList[i + 1];
    }

    p->syncState = WUD_STATE_START;
    p->linkKeyState = WUD_STATE_START;
    p->deleteState = WUD_STATE_START;
    p->stackState = WUD_STATE_START;
    p->initState = WUD_STATE_START;
    p->shutdownState = WUD_STATE_START;

    p->syncSkipChecks = FALSE;
    p->syncType = WUD_SYNC_TYPE_STANDARD;
    p->syncLoopNum = 1;

    p->connectable = FALSE;
    p->discoverable = FALSE;

    p->libStatus = WUD_LIB_STATUS_0;
    p->pmID = 0;
    p->syncRssi = -65;

    memset(p->hostAddr, 0, BD_ADDR_LEN);
    memset(p->pairAddr, 0, BD_ADDR_LEN);

    p->bufferStatus0 = 0;
    p->bufferStatus1 = 10;

    __wudClearDevInfos();
}

/*
 * WUDInit
 *
 * Starts the Wii Remote driver: initialises BTA and the trace levels and starts the init alarm.
 */
// 0x80388F50
BOOL WUDInit(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    if (_wudInitialized)
    {
        return FALSE;
    }

    BTA_Init();
    bta_sys_set_trace_level(__bte_trace_level);
    L2CA_SetTraceLevel(__bte_trace_level);
    SDP_SetTraceLevel(__bte_trace_level);

    p->syncStdCB = NULL;
    p->syncSmpCB = NULL;
    p->clearDevCB = NULL;

    p->hidConnCB = NULL;
    p->hidRecvCB = NULL;

    p->initState = WUD_STATE_INIT_WAIT_FOR_DEVICE_UP;
    p->waitDeviceUpFrames = 20;

    SCInit();

    if (_linkedWBC && _initWBC)
    {
        _initWBC();
    }

    OSCreateAlarm(&p->alarm);
    OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(10), __wudInitHandler0);

    _wudInitialized = TRUE;
    _scFlush = FALSE;
    return TRUE;
}

/*
 * WUDRegisterAllocator
 *
 * Registers the allocator the BTE stack uses.
 */
// 0x80389060
void WUDRegisterAllocator(WUDAllocFunc pAllocFunc, WUDFreeFunc pFreeFunc)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    p->allocFunc = pAllocFunc;
    p->freeFunc = pFreeFunc;

    OSRestoreInterrupts(enabled);
}

/*
 * WUDGetAllocatedMemSize
 *
 * Returns the memory the BTE stack has allocated.
 */
u32 WUDGetAllocatedMemSize(void)
{
    return __ntd_get_allocated_mem_size();
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDShutdown
 *
 * Starts the shutdown sequence, optionally keeping the simple devices.
 */
// 0x803890B0
void WUDShutdown(BOOL saveSimpleDevs)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    int i;
    WUDDevInfoList* pIt;

    enabled = OSDisableInterrupts();

    if (WUDIsBusy())
    {
        OSCancelAlarm(&p->alarm);
    }

    memset(_scArray.devices, 0, sizeof(SCBtDeviceInfo) * WUD_MAX_DEV_ENTRY_FOR_STD);

    for (i = 0, pIt = __rvl_wudcb.stdListHead; pIt != NULL; pIt = pIt->next, i++)
    {
        WUD_BDCPY(_scArray.devices[i].addr, pIt->devInfo->devAddr);
        memcpy(&_scArray.devices[i].info, &pIt->devInfo->conf, sizeof(SCDevInfo));
    }
    _scArray.numRegist = __wudGetStdDevNumber();

    memset(_spArray.devices, 0, sizeof(_spArray.devices));
    if (saveSimpleDevs)
    {
        for (i = 0, pIt = __rvl_wudcb.smpListHead; pIt != NULL; pIt = pIt->next, i++)
        {
            WUD_BDCPY(_spArray.devices[i].addr, pIt->devInfo->devAddr);
            memcpy(_spArray.devices[i].name, &pIt->devInfo->conf, sizeof(_spArray.devices[i].name));
            memcpy(_spArray.devices[i].linkKey, pIt->devInfo->linkKey, LINK_KEY_LEN);
        }
        _spArray.numRegist = __wudGetSmpDevNumber();
    }
    else
    {
        _spArray.numRegist = 0;
    }

    p->shutdownState = WUD_STATE_SHUTDOWN_STORE_SETTINGS;
    OSCreateAlarm(&p->alarm);
    OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(10), __wudShutdownHandler0);
    p->libStatus = WUD_LIB_STATUS_4;
    OSRestoreInterrupts(enabled);
}

/*
 * WUDGetStatus
 *
 * Returns the library status.
 */
// 0x803892C0
WUDLibStatus WUDGetStatus(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled = OSDisableInterrupts();

    s8 libStatus = p->libStatus;

    OSRestoreInterrupts(enabled);
    return libStatus;
}

/*
 * WUDGetBufferStatus
 *
 * Returns the controller send buffer status.
 */
// 0x80389300
u8 WUDGetBufferStatus(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    u8 status;
    BOOL enabled = OSDisableInterrupts();

    status = p->bufferStatus1 - p->bufferStatus0;

    OSRestoreInterrupts(enabled);
    return status;
}

/*
 * WUDSetSniffMode
 *
 * Puts a link into sniff mode with the given interval.
 */
// 0x80389350
void WUDSetSniffMode(BD_ADDR addr, s32 interval)
{
    WUDControlBlock* p = &__rvl_wudcb;
    tBTM_PM_PWR_MD block;

    if (interval > 0)
    {
        block.mode = BTM_PM_MD_SNIFF;
    }
    else
    {
        block.mode = BTM_PM_MD_ACTIVE;
    }

    block.max = interval;
    block.min = interval;
    block.attempt = 1;
    block.timeout = 0;

    BTM_SetPowerMode(p->pmID, addr, &block);
}

/*
 * WUDSetSyncSimpleCallback
 *
 * Sets the callback that reports the result of a simple device sync and returns the previous one.
 */
// 0x803893C0
WUDSyncDeviceCallback WUDSetSyncSimpleCallback(WUDSyncDeviceCallback pCallback)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    WUDSyncDeviceCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->syncSmpCB;
    p->syncSmpCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
}

/*
 * WUDSetClearDeviceCallback
 *
 * Sets the callback that reports the result of a device clear and returns the previous one.
 */
WUDClearDeviceCallback WUDSetClearDeviceCallback(WUDClearDeviceCallback pCallback)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    WUDClearDeviceCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->clearDevCB;
    p->clearDevCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudStartSyncDevice
 *
 * Starts a device sync of the given type if the library is idle.
 */
// 0x80389410
static BOOL __wudStartSyncDevice(u8 syncType, s8 syncLoopNum, u8 target, BOOL syncSkipChecks)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL result = FALSE;
    BOOL enabled = OSDisableInterrupts();
    u32 status = p->libStatus;
    OSRestoreInterrupts(enabled);

    if (status == WUD_LIB_STATUS_3 && !WUDIsBusy())
    {
        enabled = OSDisableInterrupts();
        _wudTarget = target;
        p->syncState = WUD_STATE_SYNC_PREPARE_SEARCH;
        p->syncLoopNum = syncLoopNum;
        p->syncType = syncType;
        p->syncSkipChecks = syncSkipChecks ? 1 : 0;
        p->syncedNum = 0;
        p->waitStartSearchFrames = 50;
        p->waitIncomingFrames = 200;
        OSCreateAlarm(&p->alarm);
        OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(20), __wudSyncHandler0);
        OSRestoreInterrupts(enabled);
        result = TRUE;
    }
    return result;
}

/*
 * __wudStartSyncStandard
 *
 * Starts a standard device sync.
 */
static BOOL __wudStartSyncStandard(BOOL syncSkipChecks)
{
    return __wudStartSyncDevice(WUD_SYNC_TYPE_STANDARD, 3, 0, syncSkipChecks);
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDStartSyncDevice
 *
 * Starts a standard device sync.
 */
BOOL WUDStartSyncDevice(void)
{
    return __wudStartSyncStandard(FALSE);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudStartSyncSimple
 *
 * Starts a simple device sync.
 */
static BOOL __wudStartSyncSimple(BOOL syncSkipChecks)
{
    return __wudStartSyncDevice(WUD_SYNC_TYPE_SIMPLE, -1, 0, syncSkipChecks);
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDStartFastSyncSimple
 *
 * Starts a simple device sync without the link checks.
 */
// 0x80389560
BOOL WUDStartFastSyncSimple(void)
{
    return __wudStartSyncSimple(TRUE);
}

/*
 * WUDStartSyncSimple
 *
 * Starts a simple device sync with the link checks.
 */
BOOL WUDStartSyncSimple(void)
{
    return __wudStartSyncSimple(FALSE);
} // no copy in retail (dead-stripped)

/*
 * WUDStartSyncSpDevice
 *
 * Starts a sync for one special device.
 */
BOOL WUDStartSyncSpDevice(u8 target)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL success;
    BOOL enabled;
    WUDSyncDeviceCallback callback;

    success = __wudStartSyncDevice(WUD_SYNC_TYPE_SIMPLE, -1, target, FALSE);
    enabled = OSDisableInterrupts();
    callback = p->syncSmpCB;
    OSRestoreInterrupts(enabled);
    if (!success && callback != NULL)
    {
        callback(WUD_RESULT_SYNC_BUSY, 0);
    }
    return success;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudStopSyncDevice
 *
 * Cancels a running sync.
 */
static BOOL __wudStopSyncDevice(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL result = FALSE;
    BOOL enabled = OSDisableInterrupts();
    if (p->libStatus == WUD_LIB_STATUS_3)
    {
        if (p->syncLoopNum != 0)
        {
            if (p->syncState == WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT)
            {
                BTA_DmSearchCancel();
            }
            p->syncLoopNum = 0;
        }
        result = TRUE;
    }
    OSRestoreInterrupts(enabled);
    return result;
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDCancelSyncDevice
 *
 * Cancels a running device sync.
 */
// 0x80389580
BOOL WUDCancelSyncDevice(void)
{
    _wudAbortSync = TRUE;
    return __wudStopSyncDevice();
}

/*
 * WUDStopSyncSimple
 *
 * Cancels a running simple device sync.
 */
// 0x80389610
BOOL WUDStopSyncSimple(void)
{
    return __wudStopSyncDevice();
}

/*
 * WUDStartClearDevice
 *
 * Starts the removal of all registered devices.
 */
BOOL WUDStartClearDevice(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL success;
    BOOL enabled;
    u32 libStatus;

    success = FALSE;

    enabled = OSDisableInterrupts();
    libStatus = p->libStatus;

    OSRestoreInterrupts(enabled);

    if (libStatus == WUD_LIB_STATUS_3 && !WUDIsBusy())
    {
        enabled = OSDisableInterrupts();

        p->deleteState = WUD_STATE_DELETE_DISALLOW_INCOMING;

        OSCreateAlarm(&p->alarm);
        OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(20), __wudDeleteHandler0);

        OSRestoreInterrupts(enabled);

        success = TRUE;
    }

    return success;
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDSetDisableChannel
 *
 * Disables a range of the Bluetooth channels for adaptive frequency hopping.
 */
// 0x803896A0
BOOL WUDSetDisableChannel(s8 afhChannel)
{
    int first = 0;
    int last = 0;
    BOOL success = FALSE;
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    u32 libStatus;

    if ((u8)afhChannel > 13)
    {
        return FALSE;
    }

    enabled = OSDisableInterrupts();
    libStatus = p->libStatus;
    OSRestoreInterrupts(enabled);

    if (libStatus == WUD_LIB_STATUS_3)
    {
        if (!afhChannel)
        {
            first = 0xFF;
            last = 0xFF;
        }
        else
        {
            first = (afhChannel + 1) * 5 - 14;
            last = (afhChannel + 1) * 5 + 14;

            if (first < 0)
            {
                first = 0;
            }

            if (last > 78)
            {
                last = 78;
            }
        }

        BTM_SetAfhChannels(first, last);

        success = TRUE;
    }

    return success;
}

/*
 * WUDSetHidRecvCallback
 *
 * Sets the HID report receive callback.
 */
// 0x80389760
WUDHidRecvCallback WUDSetHidRecvCallback(WUDHidRecvCallback pCallback)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    WUDHidRecvCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->hidRecvCB;
    p->hidRecvCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
}

/*
 * WUDSetHidConnCallback
 *
 * Sets the HID connection callback.
 */
// 0x803897B0
WUDHidConnCallback WUDSetHidConnCallback(WUDHidConnCallback pCallback)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    WUDHidConnCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->hidConnCB;
    p->hidConnCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
}

/*
 * WUDSetVisibility
 *
 * Sets whether the console is discoverable and connectable.
 */
// 0x80389800
void WUDSetVisibility(u8 disc, u8 conn)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled = OSDisableInterrupts();

    p->discoverable = disc;
    p->connectable = conn;

    OSRestoreInterrupts(enabled);
    BTA_DmSetVisibility(disc, conn);
}

/*
 * WUDGetConnectable
 *
 * Returns whether the console is connectable.
 */
u8 WUDGetConnectable(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    u8 connectable;
    BOOL enabled = OSDisableInterrupts();

    connectable = p->connectable;

    OSRestoreInterrupts(enabled);
    return connectable;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudModuleRebootCallback
 *
 * Completion of the second controller reset command.
 */
// 0x80389860
static void __wudModuleRebootCallback(void* p1)
{
#pragma unused(p1)
    __wudInitSub();
}

/*
 * __wudModuleReboot
 *
 * Sends the controller reset command a second time.
 */
static void __wudModuleReboot(void)
{
    BTM_DeviceReset(__wudModuleRebootCallback);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudInstallPatchCallback
 *
 * Completion of the patch install command.
 */
// 0x80389870
static void __wudInstallPatchCallback(tBTM_VSC_CMPL* p1)
{
    if ((_wudPatchNum == _wudInstallNum && p1) || !p1)
    {
        __wudModuleReboot();
    }
    else
    {
        __wudInstallPatch();
    }
}

/*
 * __wudInstallPatch
 *
 * Installs the Bluetooth firmware patch.
 */
static void __wudInstallPatch(void)
{
    u8 buf[WUD_PATCH_BUFFER_SIZE];
    u8 num;

    num = MIN(_wudPatchNum - _wudInstallNum, WUD_MAX_PATCHES);
    buf[offsetof(WUDPatchList, num)] = num;

    memcpy(&buf[offsetof(WUDPatchList, cmds)],
        _wudPatchInstallCmd.cmds[_wudInstallNum].data,
        num * sizeof(WUDPatchCmd));

    _wudInstallNum += num;
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_INSTALL_PATCH,
        sizeof(num) + num * sizeof(WUDPatchCmd),
        buf,
        __wudInstallPatchCallback);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudWritePatchCallback
 *
 * Completion of a patch write command.
 */
// 0x80389940
static void __wudWritePatchCallback(tBTM_VSC_CMPL* p1)
{
    if (p1 != NULL)
    {
        if (_wudPatchSize == (u32)_wudPatchOffset)
        {
            _wudInstallNum = 0;
            _wudPatchNum = _wudPatchInstallCmd.num;
            __wudInstallPatch();
        }
        else
        {
            __wudWritePatch();
        }
    }
    else
    {
        __wudModuleReboot();
    }
}

/*
 * __wudWritePatch
 *
 * Writes the Bluetooth firmware patch.
 * The index is declared before the length here (the reference has them the other way round); with the reference's
 * order the copy inlined into __wudRemovePatchCallback allocates other registers.
 */
static void __wudWritePatch(void)
{
    u8 buf[WUD_PATCH_BUFFER_SIZE];
    int i;
    u8 length;

    length = MIN(_wudPatchSize - _wudPatchOffset, WUD_PATCH_BUFFER_SIZE - sizeof(u32));

    for (i = 0; i < (s32)sizeof(u32); i++)
    {
        buf[i] = _wudPatchAddress + _wudPatchOffset >> i * 8;
    }

    for (i = 0; i < (s32)length; i++)
    {
        buf[(s32)sizeof(u32) + i] = _wudPatchData[sizeof(_wudPatchSize) + sizeof(_wudPatchOffset) + _wudPatchOffset + i];
    }

    _wudPatchOffset += length;
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_WRITE_PATCH,
        (s32)sizeof(u32) + length,
        buf,
        __wudWritePatchCallback);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudRemovePatchCallback
 *
 * Completion of the patch remove command.
 */
// 0x80389B70
static void __wudRemovePatchCallback(tBTM_VSC_CMPL* p1)
{
    if (p1 != NULL)
    {
        _wudPatchOffset = 0;
        __wudWritePatch();
    }
    else
    {
        __wudModuleReboot();
    }
}

/*
 * __wudRemovePatch
 *
 * Removes the Bluetooth firmware patch.
 */
static void __wudRemovePatch(void)
{
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_INSTALL_PATCH,
        sizeof(_wudPatchRemoveCmd),
        _wudPatchRemoveCmd,
        __wudRemovePatchCallback);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSuperPeekPokeCallback
 *
 * Completion of the memory poke command.
 */
// 0x80389CF0
static void __wudSuperPeekPokeCallback(tBTM_VSC_CMPL* p1)
{
#pragma unused(p1)
    __wudRemovePatch();
}

/*
 * __wudSuperPeekPoke
 *
 * Writes a word to the Bluetooth controller memory.
 */
static void __wudSuperPeekPoke(void)
{
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_SUPER_PEEK_POKE,
        sizeof(_wudSuperPeekPokeCmd),
        _wudSuperPeekPokeCmd,
        __wudSuperPeekPokeCallback);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudAppendRuntimePatch
 *
 * Appends the runtime patch to the firmware patch.
 */
static void __wudAppendRuntimePatch(void)
{
    int i;

    _wudPatchSize = 0;
    _wudPatchAddress = 0;

    for (i = 0; i < (int)sizeof(u32); i++)
    {
        _wudPatchAddress <<= 8;
        _wudPatchAddress += _wudPatchData[3 - i];

        _wudPatchSize <<= 8;
        _wudPatchSize += _wudPatchData[7 - i];
    }

    if (__OSInIPL)
    {
        __wudSuperPeekPoke();
    }
    else
    {
        __wudRemovePatch();
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudCheckFirmwareVersion
 *
 * Reads the Bluetooth firmware version.
 */
static void __wudCheckFirmwareVersion(void)
{
    tBTM_VERSION_INFO version;
    BTM_ReadLocalVersion(&version);

    if ((version.hci_revision & 0xFFF) == 167)
    {
        __wudAppendRuntimePatch();
    }
    else
    {
        __wudInitSub();
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudInitSub
 *
 * Sets the link policy, power manager and page timeout after the stack came up.
 */
// 0x80389D10
static void __wudInitSub(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    int i;

    char devName[] = "Wii";
    DEV_CLASS devClass = {
        0x00, // No designated Major Service Classes
        0x04, // Major Device Class 4 (Audio/Video)
        0x48  // Minor Device Class 18 (Audio/Video -> Gaming/Toy)
    };

    BTA_DmSetDeviceName(devName);
    BTM_SetDeviceClass(devClass);

    BTM_RegisterForVSEvents(&__wudVendorSpecificEventStackCallback);
    BTM_RegisterForDeviceStatusNotif(&__wudDeviceStatusEventStackCallback);
    BTM_PmRegister(BTM_PM_REG_SET | BTM_PM_REG_NOTIF, &p->pmID, &__wudPowerMangeEventStackCallback);

    BTM_WritePageTimeout(32768);
    BTM_SetDefaultLinkPolicy(HCI_ENABLE_MASTER_SLAVE_SWITCH | HCI_ENABLE_SNIFF_MODE);
    BTM_SetDefaultLinkSuperTout(3200);

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (p->stdDevs[i].status == 1)
        {
            WUDiRegisterDevice(p->stdDevs[i].devAddr);
        }
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
    {
        if (p->smpDevs[i].status == 1)
        {
            WUDiRegisterDevice(p->smpDevs[i].devAddr);
        }
    }

    enabled = OSDisableInterrupts();
    p->libStatus = WUD_LIB_STATUS_3;
    _wudReadNand = TRUE;
    OSRestoreInterrupts(enabled);

    WUDSetVisibility(FALSE, TRUE);
}

/*
 * __wudEnableStack
 *
 * Enables the HID host of the stack.
 */
static void __wudEnableStack(void)
{
    WUDControlBlock* p = &__rvl_wudcb;

    BTA_HhEnable(BTA_SEC_AUTHENTICATE, WUDiHidHostEventCallback);

    p->stackState = WUD_STATE_STACK_GET_STORED_LINK_KEY;

    OSCreateAlarm(&p->alarm);
    OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(10), __wudStackHandler0);
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDiRegisterDevice
 *
 * Registers a device with the stack: link key and HID host entry.
 */
// 0x80389E70
void WUDiRegisterDevice(BD_ADDR addr)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    BOOL enabled;

    enabled = OSDisableInterrupts();
    pInfo = WUDiGetDevInfo(addr);

    BTA_DmAddDevice(pInfo->devAddr, pInfo->linkKey, 0, FALSE);

    if (WUD_DEV_NAME_IS_CNT(pInfo->conf.devName) || (WUD_DEV_NAME_IS_WBC(pInfo->conf.devName) && WUDIsLinkedWBC()))
    {
        tBTA_HH_DEV_DESCR desc;
        desc.dl_len = sizeof(_wudWiiRemoteDescriptor);
        desc.dsc_list = _wudWiiRemoteDescriptor;

        BTA_HhAddDev(pInfo->devAddr, pInfo->hhAttrMask, pInfo->subclass, pInfo->appID, desc);
    }

    if (pInfo->sync_type == 0 || pInfo->sync_type == 4 || pInfo->sync_type == 2 || pInfo->sync_type == 5)
    {
        p->devNums++;
    }
    else
    {
        p->devSmpNums++;
    }

    OSRestoreInterrupts(enabled);
}

/*
 * WUDiRemoveDevice
 *
 * Removes a device from the stack.
 */
// 0x80389FA0
void WUDiRemoveDevice(BD_ADDR addr)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    BOOL enabled = OSDisableInterrupts();

    pInfo = WUDiGetDevInfo(addr);

    if (pInfo != NULL)
    {
        if (WUD_DEV_NAME_IS_CNT(pInfo->conf.devName) || (WUD_DEV_NAME_IS_WBC(pInfo->conf.devName) && WUDIsLinkedWBC()))
        {
            BTA_HhRemoveDev(pInfo->devHandle);
        }

        BTA_DmRemoveDevice(pInfo->devAddr);

        if (pInfo->sync_type == 0 || pInfo->sync_type == 2 || pInfo->sync_type == 4 || pInfo->sync_type == 5)
        {
            p->devNums--;
        }
        else
        {
            p->devSmpNums--;
        }

        memset(pInfo, 0, sizeof *pInfo);
    }

    OSRestoreInterrupts(enabled);
}

/*
 * WUDiGetDevInfo
 *
 * Returns the table entry of a device address.
 */
// 0x8038A0B0
WUDDevInfo* WUDiGetDevInfo(BD_ADDR addr)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    BOOL enabled;
    int i;

    pInfo = NULL;
    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (WUD_BDCMP(p->stdDevs[i].devAddr, addr) == 0)
        {
            pInfo = &p->stdDevs[i];
            break;
        }
    }

    if (pInfo == NULL)
    {
        for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
        {
            if (WUD_BDCMP(p->smpDevs[i].devAddr, addr) == 0)
            {
                pInfo = &p->smpDevs[i];
                break;
            }
        }
    }

    OSRestoreInterrupts(enabled);
    return pInfo;
}

/*
 * __wudGetDevInfoByIndex
 *
 * Returns a device table entry by index.
 */
static WUDDevInfo* __wudGetDevInfoByIndex(int idx)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    if ((u32)idx <= WUD_MAX_DEV_ENTRY_FOR_STD - 1)
    {
        pInfo = &p->stdDevs[idx];
    }
    else
    {
        pInfo = &p->smpDevs[idx - WUD_MAX_DEV_ENTRY_FOR_STD];
    }

    OSRestoreInterrupts(enabled);
    return pInfo;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetNewStdDevInfo
 *
 * Returns an unused entry of the standard device table.
 */
static WUDDevInfo* __wudGetNewStdDevInfo(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo = NULL;
    int i;

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (p->stdDevs[i].status == 0)
        {
            pInfo = &p->stdDevs[i];
            break;
        }
    }
    return pInfo;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetNewSmpDevInfo
 *
 * Returns an unused entry of the simple device table.
 */
static WUDDevInfo* __wudGetNewSmpDevInfo(void)
{
    return __rvl_wudcb.smpListTail->devInfo;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetNewDevInfo
 *
 * Returns an unused device table entry.
 */
static WUDDevInfo* __wudGetNewDevInfo(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo = NULL;
    BOOL enabled = OSDisableInterrupts();

    if (p->syncType == WUD_SYNC_TYPE_STANDARD)
    {
        pInfo = __wudGetNewStdDevInfo();
    }
    else
    {
        pInfo = __wudGetNewSmpDevInfo();
    }
    OSRestoreInterrupts(enabled);
    return pInfo;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudRemoveDevInfo
 *
 * Clears the table entry of a device address.
 */
static void __wudRemoveDevInfo(BD_ADDR addr)
{
    WUDDevInfo* pInfo;
    BOOL enabled;

    pInfo = WUDiGetDevInfo(addr);
    if (pInfo == NULL)
    {
        return;
    }

    enabled = OSDisableInterrupts();
    memset(pInfo, 0, sizeof(WUDDevInfo));
    OSRestoreInterrupts(enabled);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudClearDevInfos
 *
 * Clears both device tables.
 */
static void __wudClearDevInfos(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    memset(p->stdDevs, 0, sizeof(WUDDevInfo) * WUD_MAX_DEV_ENTRY_FOR_STD);
    memset(p->smpDevs, 0, sizeof(WUDDevInfo) * WUD_MAX_DEV_ENTRY_FOR_SMP);

    p->devNums = 0;
    p->devSmpNums = 0;

    p->connectedNum = 0;
    p->linkedNum = 0;
    p->syncedNum = 0;

    OSRestoreInterrupts(enabled);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetStdDevNumber
 *
 * Returns the number of standard devices.
 */
static u8 __wudGetStdDevNumber(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->devNums;

    OSRestoreInterrupts(enabled);
    return num;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetSmpDevNumber
 *
 * Returns the number of simple devices.
 */
static u8 __wudGetSmpDevNumber(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->devSmpNums;

    OSRestoreInterrupts(enabled);
    return num;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetConnectionNumber
 *
 * Returns the number of connected devices.
 */
static u8 __wudGetConnectionNumber(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->connectedNum;

    OSRestoreInterrupts(enabled);
    return num;
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudGetLinkNumber
 *
 * Returns the number of linked devices.
 */
static u8 __wudGetLinkNumber(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->linkedNum;

    OSRestoreInterrupts(enabled);
    return num;
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDiMoveTopSmpDevInfoPtr
 *
 * Moves a simple device to the top of the simple device list.
 */
// 0x8038A190
void WUDiMoveTopSmpDevInfoPtr(WUDDevInfo* pInfo)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
    {
        if (WUD_BDCMP(p->smpList[i].devInfo->devAddr, pInfo->devAddr) != 0)
        {
            continue;
        }

        if (WUD_BDCMP(p->smpListHead->devInfo->devAddr,
                p->smpList[i].devInfo->devAddr)
            == 0)
        {
            break;
        }

        p->smpList[i].prev->next = p->smpList[i].next;

        if (WUD_BDCMP(p->smpListTail->devInfo->devAddr,
                p->smpList[i].devInfo->devAddr)
            == 0)
        {
            p->smpListTail = p->smpList[i].prev;
        }
        else
        {
            p->smpList[i].next->prev = p->smpList[i].prev;
        }

        p->smpList[i].next = p->smpListHead;
        p->smpListHead->prev = &p->smpList[i];
        p->smpListHead = &p->smpList[i];

        p->smpList[i].prev = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

/*
 * WUDiMoveBottomSmpDevInfoPtr
 *
 * Moves a simple device to the bottom of the simple device list.
 */
// 0x8038A2B0
void WUDiMoveBottomSmpDevInfoPtr(WUDDevInfo* pInfo)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
    {
        if (WUD_BDCMP(p->smpList[i].devInfo->devAddr, pInfo->devAddr) != 0)
        {
            continue;
        }

        if (WUD_BDCMP(p->smpListTail->devInfo->devAddr,
                p->smpList[i].devInfo->devAddr)
            == 0)
        {
            break;
        }

        p->smpList[i].next->prev = p->smpList[i].prev;

        if (WUD_BDCMP(p->smpListHead->devInfo->devAddr,
                p->smpList[i].devInfo->devAddr)
            == 0)
        {
            p->smpListHead = p->smpList[i].next;
        }
        else
        {
            p->smpList[i].prev->next = p->smpList[i].next;
        }

        p->smpList[i].prev = p->smpListTail;
        p->smpListTail->next = &p->smpList[i];
        p->smpListTail = &p->smpList[i];

        p->smpList[i].next = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

/*
 * __wudGetOldestSmpDevice
 *
 * Returns the simple device to drop when the table is full.
 */
static WUDDevInfo* __wudGetOldestSmpDevice(void)
{
    return __rvl_wudcb.smpListTail->devInfo;
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDiMoveTopOfDisconnectedSmpDevice
 *
 * Moves a simple device in front of the disconnected ones.
 */
// 0x8038A3D0
void WUDiMoveTopOfDisconnectedSmpDevice(WUDDevInfo* pInfo)
{
    WUDControlBlock* p = &__rvl_wudcb;
    int i;
    BOOL enabled;
    WUDDevInfoList* pIt;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
    {
        if (WUD_BDCMP(p->smpList[i].devInfo->devAddr, pInfo->devAddr) != 0)
        {
            continue;
        }

        for (pIt = p->smpListHead; pIt; pIt = pIt->next)
        {
            if (WUD_BDCMP(pIt->devInfo->devAddr, pInfo->devAddr) == 0)
            {
                continue;
            }

            if (pIt->devInfo->status != 1 && pIt->devInfo->status != 0)
            {
                continue;
            }

            if (WUD_BDCMP(p->smpListHead->devInfo->devAddr,
                    p->smpList[i].devInfo->devAddr)
                == 0)
            {
                if (pIt == p->smpListHead->next)
                {
                    break;
                }

                p->smpListHead = p->smpList[i].next;
            }
            else
            {
                p->smpList[i].prev->next = p->smpList[i].next;
            }

            p->smpList[i].next->prev = p->smpList[i].prev;

            if (pIt != p->smpListHead)
            {
                p->smpList[i].prev = pIt->prev;
                p->smpList[i].next = pIt;

                pIt->prev->next = &p->smpList[i];
                pIt->prev = &p->smpList[i];
            }
            else
            {
                p->smpList[i].prev = pIt;
                p->smpList[i].next = pIt->next;

                pIt->next->prev = &p->smpList[i];
                pIt->next = &p->smpList[i];
            }

            break;
        }
    }

    OSRestoreInterrupts(enabled);
}

/*
 * WUDiMoveTopStdDevInfoPtr
 *
 * Moves a standard device to the top of the standard device list.
 */
// 0x8038A540
void WUDiMoveTopStdDevInfoPtr(WUDDevInfo* pInfo)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (WUD_BDCMP(p->stdList[i].devInfo->devAddr, pInfo->devAddr) != 0)
        {
            continue;
        }

        if (WUD_BDCMP(p->stdListHead->devInfo->devAddr,
                p->stdList[i].devInfo->devAddr)
            == 0)
        {
            break;
        }

        p->stdList[i].prev->next = p->stdList[i].next;

        if (WUD_BDCMP(p->stdListTail->devInfo->devAddr,
                p->stdList[i].devInfo->devAddr)
            == 0)
        {
            p->stdListTail = p->stdList[i].prev;
        }
        else
        {
            p->stdList[i].next->prev = p->stdList[i].prev;
        }

        p->stdList[i].next = p->stdListHead;
        p->stdListHead->prev = &p->stdList[i];
        p->stdListHead = &p->stdList[i];

        p->stdList[i].prev = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

/*
 * WUDiMoveBottomStdDevInfoPtr
 *
 * Moves a standard device to the bottom of the standard device list.
 */
// 0x8038A660
void WUDiMoveBottomStdDevInfoPtr(WUDDevInfo* pInfo)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (WUD_BDCMP(p->stdList[i].devInfo->devAddr, pInfo->devAddr) != 0)
        {
            continue;
        }

        if (WUD_BDCMP(p->stdListTail->devInfo->devAddr,
                p->stdList[i].devInfo->devAddr)
            == 0)
        {
            break;
        }

        p->stdList[i].next->prev = p->stdList[i].prev;

        if (WUD_BDCMP(p->stdListHead->devInfo->devAddr,
                p->stdList[i].devInfo->devAddr)
            == 0)
        {
            p->stdListHead = p->stdList[i].next;
        }
        else
        {
            p->stdList[i].prev->next = p->stdList[i].next;
        }

        p->stdList[i].prev = p->stdListTail;
        p->stdListTail->next = &p->stdList[i];
        p->stdListTail = &p->stdList[i];

        p->stdList[i].next = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

/*
 * __wudGetOldestStdDevice
 *
 * Returns the standard device to drop when the table is full.
 */
static WUDDevInfo* __wudGetOldestStdDevice(void)
{
    return __rvl_wudcb.stdListTail->devInfo;
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDiMoveTopOfDisconnectedStdDevice
 *
 * Moves a standard device in front of the disconnected ones.
 */
// 0x8038A780
void WUDiMoveTopOfDisconnectedStdDevice(WUDDevInfo* pInfo)
{
    WUDControlBlock* p = &__rvl_wudcb;
    int i;
    BOOL enabled;
    WUDDevInfoList* pIt;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (WUD_BDCMP(p->stdList[i].devInfo->devAddr, pInfo->devAddr) != 0)
        {
            continue;
        }

        for (pIt = p->stdListHead; pIt; pIt = pIt->next)
        {
            if (WUD_BDCMP(pIt->devInfo->devAddr, pInfo->devAddr) == 0)
            {
                continue;
            }

            if (pIt->devInfo->status != 1 && pIt->devInfo->status != 0 && (WUD_DEV_NAME_IS_CNT(pIt->devInfo->conf.devName) || !WUDIsLinkedWBC()))
            {
                continue;
            }

            if (WUD_BDCMP(p->stdListHead->devInfo->devAddr,
                    p->stdList[i].devInfo->devAddr)
                == 0)
            {
                if (pIt == p->stdListHead->next)
                    break;

                p->stdListHead = p->stdList[i].next;
            }
            else
            {
                p->stdList[i].prev->next = p->stdList[i].next;
            }

            p->stdList[i].next->prev = p->stdList[i].prev;

            if (pIt != p->stdListHead)
            {
                p->stdList[i].prev = pIt->prev;
                p->stdList[i].next = pIt;

                pIt->prev->next = &p->stdList[i];
                pIt->prev = &p->stdList[i];
            }
            else
            {
                p->stdList[i].prev = pIt;
                p->stdList[i].next = pIt->next;

                pIt->next->prev = &p->stdList[i];
                pIt->next = &p->stdList[i];
            }

            break;
        }
    }

    OSRestoreInterrupts(enabled);
}

/*
 * WUDiMoveTopOfUnusedStdDevice
 *
 * Moves a standard device in front of the unused entries.
 */
// 0x8038A910
void WUDiMoveTopOfUnusedStdDevice(WUDDevInfo* pInfo)
{
    WUDControlBlock* p = &__rvl_wudcb;
    int i;
    BOOL intrStatus = OSDisableInterrupts();
    WUDDevInfoList* pIt;
    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++)
    {
        if (WUD_BDCMP(p->stdList[i].devInfo->devAddr, pInfo->devAddr) != 0)
        {
            continue;
        }

        for (pIt = p->stdListHead; pIt; pIt = pIt->next)
        {
            if (WUD_BDCMP(pIt->devInfo->devAddr, pInfo->devAddr) == 0)
                continue;

            if (pIt->devInfo->status != 0 && pIt != p->stdListTail)
                continue;

            if (WUD_BDCMP(
                    p->stdListHead->devInfo->devAddr,
                    p->stdList[i].devInfo->devAddr)
                == 0)
            {
                if (pIt == p->stdListHead->next)
                    break;

                p->stdListHead = p->stdList[i].next;
            }
            else
            {
                p->stdList[i].prev->next = p->stdList[i].next;
            }

            p->stdList[i].next->prev = p->stdList[i].prev;

            if (pIt == p->stdListTail && pIt->devInfo->status != 0)
            {
                p->stdList[i].prev = pIt;
                p->stdList[i].next = NULL;

                pIt->next = &p->stdList[i];

                p->stdListTail = &p->stdList[i];
            }
            else if (pIt != p->stdListHead)
            {
                p->stdList[i].prev = pIt->prev;
                p->stdList[i].next = pIt;

                pIt->prev->next = &p->stdList[i];
                pIt->prev = &p->stdList[i];
            }
            else
            {
                p->stdList[i].prev = pIt;
                p->stdList[i].next = pIt->next;

                pIt->next->prev = &p->stdList[i];
                pIt->next = &p->stdList[i];
            }

            break;
        }
    }

    OSRestoreInterrupts(intrStatus);
}

/*
 * WUDIsBusy
 *
 * Returns whether the library is in the middle of a sequence.
 */
// 0x8038AAB0
BOOL WUDIsBusy(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    if (p->syncState == WUD_STATE_START && p->deleteState == WUD_STATE_START && p->stackState == WUD_STATE_STACK_INITIALIZED && p->initState == WUD_STATE_INIT_INITIALIZED)
    {
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    OSRestoreInterrupts(enabled);
    return TRUE;
}

/*
 * __wudCleanupStackCallback
 *
 * Completion of the BTA clean-up.
 */
// 0x8038AB30
static void __wudCleanupStackCallback(tBTA_STATUS status)
{
    WUDControlBlock* p = &__rvl_wudcb;

    if (status == BTA_SUCCESS)
    {
        _wudInitialized = FALSE;
        p->libStatus = WUD_LIB_STATUS_0;
        return;
    }
}

/*
 * __wudSecurityEventStackCallback
 *
 * Event callback of the BTA device manager security API.
 */
// 0x8038AB50
static void __wudSecurityEventStackCallback(tBTA_DM_SEC_EVT event, tBTA_DM_SEC* pData)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    u8 i;

    tBTA_DM_ENABLE* pEnable;
    tBTA_DM_LINK_UP* pLinkUp;
    tBTA_DM_LINK_DOWN* pLinkDown;
    tBTA_DM_PIN_REQ* pPinReq;
    tBTA_DM_AUTH_CMPL* pAuthCmpl;

    switch (event)
    {
    case BTA_DM_ENABLE_EVT:
    {
        pEnable = &pData->enable;
        WUD_BDCPY(p->hostAddr, pEnable->bd_addr);

        __wudEnableStack();
        p->libStatus = WUD_LIB_STATUS_2;
        break;
    }

    case BTA_DM_DISABLE_EVT:
    {
        BTA_CleanUp(__wudCleanupStackCallback);
        break;
    }

    case BTA_DM_PIN_REQ_EVT:
    {
        pPinReq = &pData->pin_req;

        __wudSetPinCode(pPinReq->bd_addr);
        break;
    }

    case BTA_DM_AUTH_CMPL_EVT:
    {
        pAuthCmpl = &pData->auth_cmpl;

        if (!pAuthCmpl->success)
        {
            break;
        }

        pInfo = WUDiGetDevInfo(pAuthCmpl->bd_addr);

        if (WUD_BDCMP(_wudDiscWork.devAddr, pAuthCmpl->bd_addr) == 0)
        {
            _wudDiscWork.status = 12;

            if (pInfo == NULL)
            {
                pInfo = &_wudDiscWork;
            }
        }

        memcpy(pInfo->linkKey, pAuthCmpl->key, LINK_KEY_LEN);
        break;
    }

    case BTA_DM_AUTHORIZE_EVT:
    {
        break;
    }

    case BTA_DM_LINK_UP_EVT:
    {
        pLinkUp = &pData->link_up;

        pInfo = WUDiGetDevInfo(pLinkUp->bd_addr);
        if (pInfo == NULL && WUD_BDCMP(pLinkUp->bd_addr, _wudDiscWork.devAddr) == 0)
        {
            pInfo = &_wudDiscWork;
        }

        if (pInfo == NULL || __wudGetLinkNumber() == WUD_MAX_CHANNELS)
        {
            btm_remove_acl(pLinkUp->bd_addr);

            break;
        }

        pInfo->status = pInfo->status == 2 ? 12 : 3;
        p->linkedNum++;
        break;
    }

    case BTA_DM_LINK_DOWN_EVT:
    {
        pLinkDown = &pData->link_down;

        pInfo = WUDiGetDevInfo(pLinkDown->bd_addr);
        if (pInfo != NULL)
        {
            pInfo->status = 1;
            p->linkedNum--;

            if (WUD_BDCMP(_wudDiscWork.devAddr, pLinkDown->bd_addr) == 0)
            {
                p->syncState = WUD_STATE_ERROR;
            }

            if (pLinkDown->status == HCI_ERR_PEER_POWER_OFF)
            {
                for (i = 0; i < WUD_MAX_CHANNELS; i++)
                {
                    if (WUD_BDCMP(
                            _scArray.devices[WUD_MAX_DEV_ENTRY_FOR_STD + i]
                                .addr,
                            pLinkDown->bd_addr)
                        == 0)
                    {
                        memset(&_scArray.devices[WUD_MAX_DEV_ENTRY_FOR_STD + i],
                            0,
                            sizeof(SCBtDeviceInfo));

                        _scFlush = TRUE;
                    }
                }
            }
        }
        else if (WUD_BDCMP(_wudDiscWork.devAddr, pLinkDown->bd_addr) == 0)
        {
            p->syncState = WUD_STATE_ERROR;
            p->linkedNum--;
        }

        if (p->linkedNum <= 255 && p->linkedNum >= 250)
        {
            OSReport("WARNING: link num count is reset.\n");
            p->linkedNum = 0;
        }
        break;
    }

    case BTA_DM_SIG_STRENGTH_EVT:
    {
        break;
    }

    case BTA_DM_BUSY_LEVEL_EVT:
    {
        break;
    }
    }
}

/*
 * __wudResetAuthFailCount
 *
 * Resets the authentication failure counter.
 */
static void __wudResetAuthFailCount(void)
{
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_WRITE_PATCH,
        sizeof(_wudResetAuthCountCmd),
        _wudResetAuthCountCmd,
        NULL);
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudSearchEventStackCallback
 *
 * Event callback of the BTA device search.
 */
// 0x8038AED0
static void __wudSearchEventStackCallback(tBTA_DM_SEARCH_EVT event, tBTA_DM_SEARCH* pData)
{
    s32 timeout;

    switch (event)
    {
    case BTA_DM_INQ_RES_EVT:
    {
        tBTA_DM_INQ_RES* pResp = &pData->inq_res;

        _wudDiscRssi = pResp->rssi;

        if (__rvl_wudcb.syncSkipChecks == TRUE || (__rvl_wudcb.syncSkipChecks == FALSE && __wudGetLinkNumber() < WUD_MAX_CHANNELS - 1))
        {
            timeout = 6400;
        }
        else
        {
            timeout = 32768;
        }

        BTM_WritePageTimeout(timeout);
        break;
    }

    case BTA_DM_INQ_CMPL_EVT:
    {
        break;
    }

    case BTA_DM_DISC_RES_EVT:
    {
        tBTA_DM_DISC_RES* dmDiscRes = &pData->disc_res;

        WUD_BDCPY(_wudDiscResp.devAddr, dmDiscRes->bd_addr);
        memcpy(_wudDiscResp.devName, dmDiscRes->bd_name, sizeof(_wudDiscResp.devName));

        _wudDiscResp.services = dmDiscRes->services;
        _wudDiscNumResps++;

        break;
    }

    case BTA_DM_DISC_CMPL_EVT:
    {
        __rvl_wudcb.syncState = WUD_STATE_SYNC_CHECK_SEARCH_RESULT;
        break;
    }

    case BTA_DM_SEARCH_CANCEL_CMPL_EVT:
    {
        __wudResetAuthFailCount();
        _wudDiscNumResps = 0;
        memset(&_wudDiscResp, 0, sizeof(WUDDiscResp));

        __rvl_wudcb.syncState = WUD_STATE_SYNC_CHECK_SEARCH_RESULT;
        break;
    }

    default:
    {
        break;
    }
    }
}

/*
 * __wudProcSyncEvent
 *
 * Starts the automatic reconnect sync.
 * Debug-map name, matched to the reference's WUDiAutoSync by position (unconfirmed).
 */
static void __wudProcSyncEvent(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDSyncDeviceCallback pSyncCallback;
    BOOL enabled;

    if (WUDIsBusy())
    {
        return;
    }

    enabled = OSDisableInterrupts();
    pSyncCallback = p->syncStdCB;
    OSRestoreInterrupts(enabled);

    if (pSyncCallback != NULL)
    {
        pSyncCallback(0, 0);
    }
    else
    {
        WUDStartSyncDevice();
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudProcDeleteEvent
 *
 * Deletes every stored link key.
 * Debug-map name, matched to the reference's WUDiDeleteAllLinkKeys by position (unconfirmed).
 */
static void __wudProcDeleteEvent(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    WUDClearDeviceCallback pClearCallback;
    s32 result;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    pClearCallback = p->clearDevCB;
    result = WUDIsBusy() ? -1 /* WUD_RESULT_DELETE_BUSY */
                         : WUD_RESULT_DELETE_WAITING;

    OSRestoreInterrupts(enabled);

    if (pClearCallback != NULL)
    {
        pClearCallback(result);
    }
    else
    {
        WUDStartClearDevice();
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * __wudVendorSpecificEventStackCallback
 *
 * Callback for the vendor specific HCI events of the controller.
 */
// 0x8038B020
static void __wudVendorSpecificEventStackCallback(UINT8 len, UINT8* pData)
{
#pragma unused(len)
    u8 event = pData[0];
    WUDControlBlock* p = &__rvl_wudcb;

    switch (event)
    {
    case WUD_VSE_INITIATE_PAIRING:
        __wudProcSyncEvent();
        break;
    case WUD_VSE_DELETE_ALL_KEYS:
        __wudProcDeleteEvent();
        break;
    case WUD_VSE_SI_PORT_STATUS:
        p->serialPortStatus = pData[1];
        break;
    case WUD_VSE_WATCH_DOG_RESET_HW:
#line 5387
        OSPanic(__FILE__, __LINE__, "MODULE FATAL ERROR\n");
        break;
    }
}

/*
 * __wudDeviceStatusEventStackCallback
 *
 * Callback for the Bluetooth device status.
 */
// 0x8038B2A0
static void __wudDeviceStatusEventStackCallback(tBTM_DEV_STATUS status)
{
    if (status == BTM_DEV_STATUS_CMD_TOUT)
    {
        OSReport("---- WARNING: USB FATAL ERROR! ----\n");
    }
}

/*
 * __wudLinkKeyEventStackCallback
 *
 * Callback for the stored link key commands.
 */
// 0x8038B2C0
static void __wudLinkKeyEventStackCallback(void* p1)
{
    tBTM_BD_ADDR_LINK_KEY_PAIR* pPair;
    WUDControlBlock* p = &__rvl_wudcb;
    WUDDevInfo* pInfo;
    int i;

    tBTM_STORED_LINK_KEYS_EVT* pData = p1;
    tBTM_RETURN_LINK_KEYS_EVT* pReturn;

    switch (pData->event)
    {
    case BTM_CB_EVT_RETURN_LINK_KEYS:
    {
        pReturn = p1;

        pPair = (tBTM_BD_ADDR_LINK_KEY_PAIR*)(pReturn + 1);
        i = 0;

        while (i < pReturn->num_keys)
        {
            pInfo = WUDiGetDevInfo(pPair->bd_addr);

            if (pInfo == NULL)
            {
                pInfo = __wudGetNewDevInfo();

                if (pInfo == NULL)
                {
                    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++)
                    {
                        if (p->smpDevs[i].status == 0)
                        {
                            pInfo = &p->smpDevs[i];
                            break;
                        }
                    }
                }

                if (pInfo)
                {
                    pInfo->unk_0x5C = 1;
                    pInfo->status = 1;

                    WUD_BDCPY(pInfo->devAddr, pPair->bd_addr);
                    memcpy(pInfo->linkKey, pPair->link_key, LINK_KEY_LEN);
                }
            }
            else
            {
                WUD_BDCPY(pInfo->devAddr, pPair->bd_addr);
                memcpy(pInfo->linkKey, pPair->link_key, LINK_KEY_LEN);

                if (pInfo->unk_0x5C == 2)
                {
                    pInfo->unk_0x5C = 3;
                }

                WUD_BDCPY(p->pairAddr, pPair->bd_addr);
            }

            pPair++;
            i++;
        }

        break;
    }

    case BTM_CB_EVT_READ_STORED_LINK_KEYS:
    {
        p->linkKeyState = WUD_STATE_START;
        break;
    }

    case BTM_CB_EVT_WRITE_STORED_LINK_KEYS:
    {
        p->linkKeyState = WUD_STATE_START;
        break;
    }

    case BTM_CB_EVT_DELETE_STORED_LINK_KEYS:
    {
        p->linkKeyState = WUD_STATE_START;
        break;
    }

    default:
    {
#line 5544
        OSPanic(__FILE__, __LINE__, "Unknown event\n");
    }
    }
}

// 0x8038B4B0
static void __wudPowerMangeEventStackCallback(BD_ADDR addr, tBTM_PM_STATUS status, UINT16 value,
    UINT8 hciStatus)
{
#pragma unused(value)

    WUDDevInfo* pInfo;

    pInfo = WUDiGetDevInfo(addr);
    if (pInfo == NULL)
    {
        if (WUD_BDCMP(_wudDiscWork.devAddr, addr) == 0)
        {
            pInfo = &_wudDiscWork;
        }
        else
        {
            return;
        }
    }

    switch (status)
    {
    case BTM_PM_STS_ACTIVE:
    {
        pInfo->status = 8;
        break;
    }

    case BTM_PM_STS_SNIFF:
    {
        pInfo->status = 9;
        break;
    }
    }
}

/*
 * _WUDGetDevAddr
 *
 * Returns the address of the device behind a handle.
 */
// 0x8038B550
BD_ADDR_PTR _WUDGetDevAddr(UINT8 handle)
{
    BD_ADDR_PTR pAddr;
    BOOL enabled = OSDisableInterrupts();

    if (handle < WUD_MAX_DEV_ENTRY)
    {
        pAddr = _dev_handle_to_bda[handle];
    }
    else
    {
        pAddr = NULL;
    }

    OSRestoreInterrupts(enabled);
    return pAddr;
}

/*
 * _WUDGetQueuedSize
 *
 * Returns the number of reports queued for a handle.
 */
// 0x8038B5B0
u16 _WUDGetQueuedSize(s8 handle)
{
    u16 queuedSize;
    BOOL enabled = OSDisableInterrupts();

    if ((u8)handle <= WUD_MAX_DEV_ENTRY - 1)
    {
        queuedSize = _dev_handle_queue_size[(u8)handle];
    }
    else
    {
        queuedSize = 0;
    }

    OSRestoreInterrupts(enabled);
    return queuedSize;
}

/*
 * _WUDGetNotAckedSize
 *
 * Returns the number of reports not yet acknowledged for a handle.
 */
// 0x8038B610
u16 _WUDGetNotAckedSize(s8 handle)
{
    u16 notAckedSize;
    BOOL enabled = OSDisableInterrupts();

    if ((u8)handle <= WUD_MAX_DEV_ENTRY - 1)
    {
        notAckedSize = _dev_handle_notack_num[(u8)handle];
    }
    else
    {
        notAckedSize = 0;
    }

    OSRestoreInterrupts(enabled);
    return notAckedSize;
}

/*
 * _WUDGetLinkNumber
 *
 * Returns the number of linked devices.
 */
// 0x8038B670
u8 _WUDGetLinkNumber(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->linkedNum;

    OSRestoreInterrupts(enabled);
    return num;
}

/*
 * _WUDEnableTestMode
 *
 * Enables the Bluetooth test mode.
 */
BOOL _WUDEnableTestMode(void)
{
    return BTM_EnableTestMode() == BTM_SUCCESS;
} // no copy in retail (dead-stripped or inlined)

/*
 * _WUDStartSyncDevice
 *
 * Starts a sync with a device given by name and address.
 */
void _WUDStartSyncDevice(BD_ADDR devAddr, const char* devName)
{
    WUDControlBlock* p = &__rvl_wudcb;
    BOOL enabled;

    if (WUDGetStatus() == WUD_LIB_STATUS_3 && !WUDIsBusy())
    {
        enabled = OSDisableInterrupts();
        p->syncState = WUD_STATE_SYNC_IS_EXISTED_DEVICE;
        p->syncedNum = 0;
        memcpy(_wudDiscResp.devName, devName, 16);
        WUD_BDCPY(_wudDiscResp.devAddr, devAddr);
        OSCreateAlarm(&p->alarm);
        OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(20), __wudSyncHandler0);
        OSRestoreInterrupts(enabled);
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * _WUDDeleteStoredDevice
 *
 * Deletes the stored device.
 */
void _WUDDeleteStoredDevice(void)
{
    WUDControlBlock* p = &__rvl_wudcb;
    __wudProcDeleteEvent();
    while (p->deleteState != WUD_STATE_START)
    {
    }
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDRegisterDevice
 *
 * Registers a device from outside the sync sequence.
 */
BOOL WUDRegisterDevice(BD_ADDR devAddr, LINK_KEY linkKey, const SCDevInfo* info)
{
    BD_ADDR empty = { 0 };
    WUDDevInfo* pInfo;
    BOOL enabled;
    int index;

    if (WUD_BDCMP(empty, devAddr) == 0)
    {
        return FALSE;
    }
    enabled = OSDisableInterrupts();
    pInfo = WUDiGetDevInfo(devAddr);
    if (pInfo == NULL && WUD_DEV_NAME_IS_WBC(info->devName))
    {
        pInfo = __wudGetWbcDevice();
    }
    if (pInfo != NULL)
    {
        if (pInfo->status > 1)
        {
            OSRestoreInterrupts(enabled);
            return FALSE;
        }
        WUDiMoveBottomStdDevInfoPtr(pInfo);
        WUDiRemoveDevice(pInfo->devAddr);
    }
    else
    {
        if (__wudGetStdDevNumber() == WUD_MAX_DEV_ENTRY_FOR_STD)
        {
            WUDiRemoveDevice(__wudGetOldestStdDevice()->devAddr);
        }
    }

    pInfo = __wudGetNewStdDevInfo();
    if (pInfo == NULL)
    {
        OSRestoreInterrupts(enabled);
        return FALSE;
    }
    if (pInfo->status != 0)
    {
        OSRestoreInterrupts(enabled);
        return FALSE;
    }
    WUD_BDCPY(pInfo->devAddr, devAddr);
    memcpy(&pInfo->conf, info, sizeof(pInfo->conf));
    memcpy(pInfo->linkKey, linkKey, LINK_KEY_LEN);
    pInfo->subclass = 2;
    pInfo->hhAttrMask = 0x8074;
    pInfo->appID = 3;
    pInfo->status = 1;
    pInfo->sync_type = 0;
    pInfo->unk_0x5C = 3;
    pInfo->unk_0x5A = 0;
    WUDiRegisterDevice(pInfo->devAddr);
    WUDiMoveTopStdDevInfoPtr(pInfo);
    WUDiMoveTopOfUnusedStdDevice(pInfo);

    index = __wudGetStdDevNumber() - 1;
    WUD_BDCPY(_scArray.devices[index].addr, pInfo->devAddr);
    memcpy(&_scArray.devices[index].info, &pInfo->conf, sizeof(pInfo->conf));
    OSRestoreInterrupts(enabled);
    return TRUE;
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDiGetDiscoverDevice
 *
 * Returns the device record of the current sync.
 */
// 0x8038B6B0
WUDDevInfo* WUDiGetDiscoverDevice(void)
{
    return &_wudDiscWork;
}

/*
 * WUDSetDeviceHistory
 *
 * Records the last device used on a channel.
 */
// 0x8038B6C0
void WUDSetDeviceHistory(WUDChannel channel, const BD_ADDR addr)
{
    if (addr == NULL)
    {
        memset(&_scArray.devices[SC_MAX_DEV_ENTRY_FOR_STD + channel], 0, sizeof(SCBtDeviceInfo));
    }
    else
    {
        WUD_BDCPY(_scArray.devices[SC_MAX_DEV_ENTRY_FOR_STD + channel].addr, addr);
    }
    _scFlush = TRUE;
}

/*
 * WUDIsLatestDevice
 *
 * Returns whether an address is the last device used on a channel.
 */
// 0x8038B740
BOOL WUDIsLatestDevice(WUDChannel channel, const BD_ADDR addr)
{
    if (addr == NULL)
    {
        return FALSE;
    }
    return WUD_BDCMP(_scArray.devices[SC_MAX_DEV_ENTRY_FOR_STD + channel].addr, addr) == 0 ? TRUE : FALSE;
}

/*
 * WUDUpdateSCSetting
 *
 * Writes the device tables to the system configuration.
 */
// 0x8038B7A0
void WUDUpdateSCSetting(void)
{
    if (_scFlush && SCSetBtDeviceInfoArray(&_scArray))
    {
        SCFlushAsync(NULL);
        _scFlush = FALSE;
    }
}

/*
 * WUDiSetDevAddrForHandle
 *
 * Sets the device address of a handle.
 */
// 0x8038B7F0
void WUDiSetDevAddrForHandle(UINT8 handle, BD_ADDR addr)
{
    _dev_handle_to_bda[handle] = addr;
}

/*
 * WUDiGetDevAddrForHandle
 *
 * Returns the device address of a handle.
 */
// 0x8038B810
BD_ADDR_PTR WUDiGetDevAddrForHandle(UINT8 handle)
{
    return _dev_handle_to_bda[handle];
}

/*
 * WUDiSetQueueSizeForHandle
 *
 * Sets the queued report count of a handle.
 */
// 0x8038B830
void WUDiSetQueueSizeForHandle(UINT8 handle, u16 size)
{
    _dev_handle_queue_size[handle] = size;
}

/*
 * WUDiGetQueueSizeForHandle
 *
 * Returns the queued report count of a handle.
 */
u16 WUDiGetQueueSizeForHandle(UINT8 handle)
{
    return _dev_handle_queue_size[handle];
} // no copy in retail (dead-stripped or inlined)

/*
 * WUDiSetNotAckNumForHandle
 *
 * Sets the unacknowledged report count of a handle.
 */
// 0x8038B850
void WUDiSetNotAckNumForHandle(UINT8 handle, u16 count)
{
    _dev_handle_notack_num[handle] = count;
}

/*
 * WUDiGetNotAckNumForHandle
 *
 * Returns the unacknowledged report count of a handle.
 */
u16 WUDiGetNotAckNumForHandle(UINT8 handle)
{
    return _dev_handle_notack_num[handle];
} // no copy in retail (dead-stripped or inlined)
