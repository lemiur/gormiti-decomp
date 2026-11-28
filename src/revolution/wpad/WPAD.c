// Reference: robojumper/sdk_2009-12-11 source/wpad/WPAD.c
//
// The Wii Remote library core: the per-channel control blocks, the 1 ms manager alarm that sends queued output
// reports and watches the controllers, the connection callbacks of WUD, the public WPAD calls, the command builders
// (WPADiSend...) and the Motion Plus certificate check. The reference decompiles exactly this drop (Dec 11 2009); its
// code is kept, with this project's header names (WPADControlBlock, WPADCommand, WPADCmdQueue).
#include <revolution/wpad/__wpad.h>
#include <revolution/hardware.h>
#include <revolution/sc.h>
#include <revolution/vi/__vi.h>
#include <revolution/wud/__wud.h>
#include <string.h>

#define MIN(x, y) ((x) < (y) ? (x) : (y))

// Hollywood GPIO output register (__ACRRestrictedRegs word index) and its sensor bar power bit; names invented.
#define ACR_GPIO_OUT        (0xC0 / 4)
#define ACR_GPIO_SENSOR_BAR (1 << 8)

// Balance Board calibration blocks (WPADGetBLCalibration); the reference marks the third and fifth guessed.
#define WPAD_BLCLB_BLK1_ADDR 0x24
#define WPAD_BLCLB_BLK3_ADDR 0x32
#define WPAD_BLCLB_BLK4_ADDR 0x50
#define WPAD_BLCLB_BLK5_ADDR 0x60

#define WPAD_BLCLB_BLK3_LEN 0x0E
#define WPAD_BLCLB_BLK5_LEN 0x10

// Vitality Sensor calibration block (WPADGetVSMCalibration).
#define WPAD_VSMCLB_ADDR1 0x20
#define WPAD_VSMCLB_LEN   0x08

static void* __wpadNoAlloc(u32 size);
static BOOL __wpadNoFree(void* ptr);

static BOOL OnShutdown(BOOL final, u32 event);
static void __wpadSyncCallback(s32 chan, s32 result);
static s32 __wpadSync(s32 chan);
static s32 __wpadSendDataSub(s32 chan, WPADCommand cmdBlk);
static s32 __wpadSendData(s32 chan, WPADCommand cmdBlk);
static void __wpadCalcRadioQuality(s32 chan);
static u32 __wpadFmt2Size(u32 fmt);
static u8 __wpadIsButtonChanged(u16 lhs, u16 rhs);
static u8 __wpadIsAnalogChanged(s32 lhs, s32 rhs, s32 minDiff);
static BOOL __wpadCalcAnalogNoise(WPADControlBlock* p_wpd, WPADNZFilter filter_type, BOOL analogChanged);
static BOOL __wpadIsControllerDataChanged(WPADControlBlock* p_wpd, void* lhs, void* rhs);
static void __wpadCalcRecalibration(s32 chan, void* status);
static void __wpadCalcControllerData(s32 chan);
static BOOL __wpadProcExtCommand(s32 chan, BOOL previousSuccess);
static void __wpadRumbleMotor(s32 chan, BOOL procSuccess);
static BOOL __wpadProcCommand(s32 chan, BOOL previousSuccess);
static void __wpadCalcSystemSettings(void);
static void __wpadCalcAfh(void);

static BOOL __wpadCalcReconnectWait(void);
static void __wpadManageHandler(OSAlarm* alarm, OSContext* context);
static void __wpadManageHandler0(OSAlarm* alarm, OSContext* context);
static void __wpadClearControlBlock(s32 chan);
static void __wpadInitSub(void);

static void __wpadShutdown(BOOL saveSimpleDevs);
static void __wpadCleanup(void);

static void __wpadResetModule(BOOL saveSimpleDevs);
static void __wpadReconnectStart(BOOL saveSimpleDevs);

static void __wpadSetupConnectionCallback(s32 chan, s32 result);
static void __wpadAbortConnectionCallback(s32 chan, s32 result);
static void __wpadInitConnectionCallback(s32 chan, s32 result);
static s32 __wpadRetrieveChannel(WUDDevInfo* devInfo);
static void __wpadConnectionCallback(WUDDevInfo* devInfo, u8 success);
static void __wpadReceiveCallback(UINT8 dev_handle, UINT8* p_rpt, UINT16 len);
static s32 __wpadGetConnectionStatus(s32 chan);

static void __wpadDisconnectCallback(s32 chan, s32 result);
static inline void __wpadDisconnect(s32 chan, BOOL sleep);

static void __wpadInfoCallback(s32 chan, s32 result);

static BOOL __wpadIsBusyStream(s32 chan);

static void __wpadDpdCallback(s32 chan, s32 result);

static void VsmPwmCallback(s32 chan, s32 result);

static void __wpadMplsCallback(s32 chan, s32 result);

static s8 __wpadGetQueueSize(WPADCmdQueue* cmdQueue);

static BOOL __wpadPushCommand(WPADCmdQueue* cmdQueue, WPADCommand cmdBlk);
static BOOL __wpadGetCommand(WPADCmdQueue* cmdQueue, WPADCommand* cmdBlkOut);
static BOOL __wpadPopCommand(WPADCmdQueue* cmdQueue);
static BOOL __wpadSetSensorBarPower(BOOL enabled);
static void __wpadSetScreenSaverFlag(BOOL disabled);
static u8 __wpadGetDpdSensitivity(void);
static u8 __wpadGetSensorBarPosition(void);
static u32 __wpadGetMotorMode(void);
static u8 __wpadClampSpeakerVolume(u8 volume);
static u8 __wpadGetSpeakerVolume(void);
static u16 __wpadGetBTEBufferStatus(s32 chan);
static u16 __wpadGetBTMBufferStatus(s32 chan);

static void __wpadCertFailed(s32 chan);
static void __wpadCertCalcMulX(s32 chan);
static void __wpadCertCalcModX(s32 chan);
static void __wpadCertCalcMulY(s32 chan);
static void __wpadCertCalcModY(s32 chan);
static void __wpadCertCheckResult(s32 chan);
static void __wpadCertChallengeCallback(s32 chan, s32 result);
static void __wpadCertChallenge(s32 chan);
static void __wpadCertProbeReadyCallback(s32 chan, s32 result);
static void __wpadCertProbeReady(s32 chan);
static void __wpadCertGetParamCallback(s32 chan, s32 result);
static u8 __wpadCertGetParam(s32 chan, u32* certParamOut);
static void __wpadCertGetParamX(s32 chan);
static void __wpadCertVerifyParamX(s32 chan);
static inline void __wpadCertGetParamY(s32 chan);
static void __wpadCertVerifyParamY(s32 chan);
static void __wpadCertWork(s32 chan);

// Modulus and public value of the Motion Plus certificate check, as lint numbers (digit count, 16 digits, spare).
static const u32 certn[1 + 16 + 1] = {
    16,

    0xA3DC5F11, 0x1B2EC797,
    0xAC9657B8, 0xCBEB788D,
    0x991EF8B8, 0x70CAA54E,
    0x071CE896, 0x63252CD0,
    0xFD8B6316, 0x9E835020,
    0xBF9ED1EF, 0x0F870932,
    0xBC88B819, 0xAF2C02E5,
    0x657BBFB9, 0x81194F1C,

    0
};

static const u32 certv[1 + 16 + 1] = {
    16,

    0x99D2071A, 0x8D823A01,
    0x4C50A978, 0xD8A5BFFF,
    0x4CAF5CE8, 0x13A71CBA,
    0x6FCFF21B, 0x8C5399BF,
    0x8896982D, 0xCB6EC891,
    0x6BA136DA, 0x25B8F224,
    0x8F0F42C0, 0x15EA9941,
    0xFDD1903E, 0x1AF308B6,

    0
};

// Library banner embedded in the retail binary.
const char* __WPADVersion = "<< RVL_SDK - WPAD \trelease build: Dec 11 2009 15:59:48 (0x4302_145) >>";
static OSShutdownFunctionInfo ShutdownFunctionInfo;

static OSAlarm _wpadManageAlarm;
WPADControlBlock __rvl_wpadcb[WPAD_MAX_CONTROLLERS];
static s8 _wpadHandle2PortTable[WUD_MAX_DEV_ENTRY];
// Stack of the manager (__wpadManageHandler), which the alarm handler runs on a fiber.
static u8 __wpadManageHandlerStack[0x1000] __attribute__((aligned(32)));
WPADControlBlock* __rvl_p_wpadcb[WPAD_MAX_CONTROLLERS];

// A reconnect in progress: the saveSimpleDevs argument of the pending module reset, -1 when none is pending.
static s32 _wpadOnReconnect = -1;
// Samples that differ this often in a row count as a real change; as many equal samples let the counter decay.
static u16 _wpad_diff_count_threshold[WPAD_MAX_NZFILTERS] = {6, 4, 6, 12};
static u16 _wpad_hyst_count_threshold[WPAD_MAX_NZFILTERS] = {30, 30, 30, 30};

// Game identification handed to the extension libraries.
static u8 _wpadGameType;
static const char* _wpadGameCode;

// Settings read from the system configuration (SC).
static u8 _wpadSleepTime;
static u8 _wpadDpdSense;
static u8 _wpadSensorBarPos;
static BOOL _wpadRumbleFlag;
static u8 _wpadSpeakerVol;
static u8 _wpadSCSetting;
static u8 _wpadShutdownFlag;
static s8 _wpadAfhChannel;
static u8 _wpadIsUsedChannel[WPAD_MAX_CONTROLLERS];
static s8 _wpadInfoResult[WPAD_MAX_CONTROLLERS];
static BOOL _wpadInitialized;
// Set by KPAD: the sampling and connect callbacks belong to it, and WPAD warns when a game replaces them.
static BOOL _wpadUsedCallback;

// Extension families the application enabled, and their initialisers: the extension libraries override these weak
// definitions when they are linked.
DECL_WEAK BOOL _enabledBLK;
DECL_WEAK BOOL _enabledTBL;
DECL_WEAK BOOL _enabledTKO;
DECL_WEAK BOOL _enabledDRM;
DECL_WEAK BOOL _enabledGTR;
DECL_WEAK BOOL _enabledTRN;
DECL_WEAK BOOL _enabledVSM;
DECL_WEAK WPADInitFunc _wpadBLKInit;
DECL_WEAK WPADInitFunc _wpadTBLInit;
DECL_WEAK WPADInitFunc _wpadTKOInit;
DECL_WEAK WPADInitFunc _wpadDRMInit;
DECL_WEAK WPADInitFunc _wpadGTRInit;
DECL_WEAK WPADInitFunc _wpadTRNInit;
DECL_WEAK WPADInitFunc _wpadVSMInit;

static s32 _wpadReconnectWait;
static BOOL _wpadStartup;
// Manager ticks since the last rumble report and extension command of each channel, and the tick counters of the
// manager's periodic jobs.
static u8 _wpadRumbleCnt[WPAD_MAX_CONTROLLERS];
static u8 _wpadExtCnt[WPAD_MAX_CONTROLLERS];
static u16 _wpadAfhCnt;
static u8 _wpadCheckCnt;
static u16 _wpadSenseCnt;
static u8 _wpadRegisterShutdownFunc;

// Allocator installed while the library is torn down for a fatal error: it never hands out memory.
// 0x80374D40
static void* __wpadNoAlloc(u32 size) {
    return NULL;
}

// Free function of the fatal-error allocator.
// 0x80374D50
static BOOL __wpadNoFree(void* ptr) {
    return FALSE;
}

// Whether the application enabled the Vitality Sensor.
// 0x80374D60
BOOL WPADIsEnabledVSM(void) {
    return _enabledVSM;
}

// Whether the application enabled the train controller.
// 0x80374D70
BOOL WPADIsEnabledTRN(void) {
    return _enabledTRN;
}

// Whether the application enabled the guitar.
// 0x80374D80
BOOL WPADIsEnabledGTR(void) {
    return _enabledGTR;
}

// Whether the application enabled the drums.
// 0x80374D90
BOOL WPADIsEnabledDRM(void) {
    return _enabledDRM;
}

// Whether the application enabled the taiko drum.
// 0x80374DA0
BOOL WPADIsEnabledTKO(void) {
    return _enabledTKO;
}

// Whether the application enabled the turntable.
// 0x80374DB0
BOOL WPADIsEnabledTBL(void) {
    return _enabledTBL;
}

// Whether the application enabled bulk extensions.
// 0x80374DC0
BOOL WPADIsEnabledBLK(void) {
    return _enabledBLK;
}

// Whether the Balance Board library is linked.
BOOL WPADIsEnabledWBC(void) {
    return WUDIsLinkedWBC();
} // no copy in retail

// Default Balance Board hooks: the Balance Board library overrides them when it is linked.
// 0x80374DD0
DECL_WEAK s32 WBCSetupCalibration(void) {
    return WPAD_ERR_OK;
}

// 0x80374DE0
DECL_WEAK s32 WBCGetCalibrationStatus(void) {
    return 0;
}

// 0x80374DF0
DECL_WEAK s32 WBCGetBatteryLevel(u8 battery) {
    return 0;
}

// 0x80374E00
DECL_WEAK s32 WBCRead(WPADBLStatus* status, f64* weight, s32 size) {
    return WPAD_ERR_NO_CONTROLLER;
}

// 0x80374E10
DECL_WEAK s32 WBCSetZEROPoint(f64* zero, s32 size) {
    return WPAD_ERR_NO_CONTROLLER;
}

// 0x80374E20
DECL_WEAK s32 WBCGetTGCWeight(f64 weight, f64* tgcWeight, WPADBLStatus* status) {
    return WPAD_ERR_NO_CONTROLLER;
}

// Debug message switches: empty in the release library.
void _WPADEnableDebugMsgs(void) {
} // no copy in retail

void _WPADDisableDebugMsgs(void) {
} // no copy in retail

// Shutdown function: cancels a running pairing, then tears the library down (fatal error, shutdown) or starts the
// reconnect that keeps the controllers paired across a restart or a return to the menu.
// 0x80374E30
static BOOL OnShutdown(BOOL final, u32 event) {
    WUDLibStatus wudLibStatus = WUDGetStatus();

    if (final != FALSE || wudLibStatus == WUD_LIB_STATUS_0) {
        return TRUE;
    }

    if (wudLibStatus == WUD_LIB_STATUS_4 || wudLibStatus == WUD_LIB_STATUS_1 || wudLibStatus == WUD_LIB_STATUS_2) {
        return FALSE;
    }

    if (WUDIsBusy()) {
        WPADCancelSyncDevice();
        return FALSE;
    }

    BOOL isCleanup;
    switch (event) {
    case OS_SHUTDOWN_EVENT_FATAL:
        WPADRegisterAllocator(__wpadNoAlloc, __wpadNoFree);
        // fall through

    case OS_SHUTDOWN_EVENT_SHUTDOWN:
    case OS_SHUTDOWN_EVENT_3:
        isCleanup = TRUE;
        break;

    case OS_SHUTDOWN_EVENT_1:
    case OS_SHUTDOWN_EVENT_RESTART:
    case OS_SHUTDOWN_EVENT_LAUNCH_APP:
        isCleanup = FALSE;
        break;

    case OS_SHUTDOWN_EVENT_RETURN_TO_MENU:
        isCleanup = __OSIsReturnToIdle ? TRUE : FALSE;
        break;

    default:
        ASSERTMSG1(FALSE, "WPAD: OnShutDown(): Unknown event %d\n", event);
    }

    if (isCleanup) {
        __wpadCleanup();
    } else {
        __wpadReconnectStart(TRUE);
    }

    return FALSE;
}

// Command callback of the synchronous calls: stores the result and wakes the waiting thread.
static void __wpadSyncCallback(s32 chan, s32 result) {
    _wpadInfoResult[chan] = result;

    OSWakeupThread(&__rvl_p_wpadcb[chan]->threadQueue);
} // no copy in retail

// Waits for __wpadSyncCallback and returns the command's result.
static s32 __wpadSync(s32 chan) {
    OSSleepThread(&__rvl_p_wpadcb[chan]->threadQueue);

    return _wpadInfoResult[chan];
} // no copy in retail (inlined)

static OSShutdownFunctionInfo ShutdownFunctionInfo = {
    OnShutdown,
    127,
    NULL,
    NULL
};

// Sends one output report to the controller: records what the reply will complete (read, status request, command
// callback), then hands the report to the HID host with the rumble bit of the channel.
// 0x80374FE0
static s32 __wpadSendDataSub(s32 chan, WPADCommand cmdBlk) {
    BOOL intrStatus;
    BOOL rumbleFlag;
    s8 devHandle;
    WPADControlBlock* p_wpd;
    UINT8 rep_id;
    BT_HDR* p_buf;
    u8* rptData;
    s32 status;
    u8* cmdData;
    UINT16 len;

    p_buf = NULL;
    p_wpd = __rvl_p_wpadcb[chan];

    rep_id = cmdBlk.reportId;
    cmdData = cmdBlk.data;
    len = cmdBlk.length;

    ASSERTLINE(rep_id >= 0x10 && rep_id <= 0x1a, 1138);

    intrStatus = OSDisableInterrupts();

    status = p_wpd->status;

    devHandle = p_wpd->devHandle;
    if (devHandle < 0) {
        OSRestoreInterrupts(intrStatus);
        return WPAD_ERR_INVALID;
    }

    p_wpd->status = WPAD_ERR_BUSY;
    rumbleFlag = p_wpd->motorRunning & _wpadRumbleFlag;

    if (rep_id == RPTID_SET_RUMBLE) {
        p_wpd->status = status;
    } else if (rep_id == RPTID_SEND_SPEAKER_DATA) {
        ASSERTLINE(p_wpd->audioFrames > 0, 1160);

        p_wpd->status = status;
        --p_wpd->audioFrames;
    } else {
        switch (rep_id) {
        case RPTID_WRITE_DATA:
            break;

        case RPTID_READ_DATA:
            p_wpd->wmReadErr = 0;
            p_wpd->wmReadAddr = cmdBlk.readAddress;
            p_wpd->wmReadLength = cmdBlk.readLength;
            p_wpd->wmReadDataPtr = cmdBlk.readBuf;
            break;

        case RPTID_REQUEST_STATUS:
            p_wpd->status = status;
            p_wpd->infoOut = cmdBlk.info;
            p_wpd->statusReqBusy = TRUE;
            break;

        default:
            cmdData[0] |= (1 << RPT_OUT_FLAG_REQUEST_ACK_RPT);
            break;
        }

        p_wpd->cmdBlkCallback = cmdBlk.callback;
        p_wpd->lastReportId = rep_id;
        p_wpd->lastReportSendTime = __OSGetSystemTime() + OS_TIMER_CLOCK * 2;
        p_wpd->cmdTimeoutAction = 0;
    }

    OSRestoreInterrupts(intrStatus);

    p_buf = GKI_getbuf((u8)(len + 18));
    ASSERTLINE(p_buf != NULL, 1202);

    p_buf->len = (u8)(len + 1);
    p_buf->offset = 10;

    rptData = (u8*)(p_buf + 1) + p_buf->offset;
    rptData[0] = rep_id;
    memcpy(&rptData[1], cmdData, len);

    if (rumbleFlag) {
        rptData[RPT_OUT_FLAGS] |= (1 << RPT_OUT_FLAG_RUMBLE);
    } else {
        rptData[RPT_OUT_FLAGS] &= ~(1 << RPT_OUT_FLAG_RUMBLE);
    }

    BTA_HhSendData((UINT8)devHandle, p_buf);
    return WPAD_ERR_OK;
}

// Sends a queued report once the channel is connected and idle; a channel that stays busy for over a second without
// answering is disconnected.
static s32 __wpadSendData(s32 chan, WPADCommand cmdBlk) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    s32 connStatus = p_wpd->statusReqBusy ? WPAD_ERR_BUSY : __wpadGetConnectionStatus(chan);

    OSRestoreInterrupts(intrStatus);

    if (connStatus == WPAD_ERR_OK) {
        connStatus = __wpadSendDataSub(chan, cmdBlk);
    } else if (connStatus == WPAD_ERR_BUSY) {
        if ((__OSGetSystemTime() - p_wpd->lastReportSendTime) / OS_TIMER_CLOCK > 1) {
            p_wpd->lastReportSendTime = __OSGetSystemTime();
            __wpadDisconnect(chan, FALSE);
        }
    }

    return connStatus;
} // (inlined)

// Every ten manager ticks: folds the share of expected reports that arrived into the channel's radio sensitivity
// (a running percentage) and moves the radio quality between good and bad with hysteresis.
// 0x803751B0
static void __wpadCalcRadioQuality(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];
    u32 two = 2;

    if (_wpadSenseCnt != 10) {
        return;
    }

    u16 a = p_wpd->radioSensitivity * 9;
    a += (u16)(p_wpd->packetCnt * 100 / two);
    a /= 10;
    a = MIN(100, a);

    p_wpd->radioSensitivity = a;
    p_wpd->packetCnt = 0;

    if (p_wpd->radioQuality != WPAD_RADIO_QUALITY_GOOD) {
        if (a > 85) {
            p_wpd->radioQuality = WPAD_RADIO_QUALITY_GOOD;
            p_wpd->radioQualityOkMs = 0;
        } else if (a > 80) {
            ++p_wpd->radioQualityOkMs;

            if (p_wpd->radioQualityOkMs >= 20) {
                p_wpd->radioQuality = WPAD_RADIO_QUALITY_GOOD;
                p_wpd->radioQualityOkMs = 0;
            }
        }
    } else {
        if (a < 75) {
            p_wpd->radioQuality = WPAD_RADIO_QUALITY_BAD;
            p_wpd->radioQualityOkMs = 0;
        } else if (a < 80) {
            ++p_wpd->radioQualityOkMs;

            if (p_wpd->radioQualityOkMs >= 1) {
                p_wpd->radioQuality = WPAD_RADIO_QUALITY_BAD;
                p_wpd->radioQualityOkMs = 0;
            }
        }
    }
}

// Size of the status structure a data format fills.
// 0x803752C0
static u32 __wpadFmt2Size(u32 fmt) {
    u32 fmtSize;

    switch (fmt) {
    case WPAD_FMT_FS_BTN:
    case WPAD_FMT_FS_BTN_ACC:
    case WPAD_FMT_FS_BTN_ACC_DPD:
        fmtSize = sizeof(WPADFSStatus);
        break;

    case WPAD_FMT_CLASSIC_BTN:
    case WPAD_FMT_CLASSIC_BTN_ACC:
    case WPAD_FMT_CLASSIC_BTN_ACC_DPD:

    case WPAD_FMT_GUITAR:
    case WPAD_FMT_DRUM:
    case WPAD_FMT_TAIKO:
    case WPAD_FMT_TURNTABLE:
        fmtSize = sizeof(WPADCLStatus);
        break;

    case WPAD_FMT_BULK:
        fmtSize = sizeof(WPADBKStatus);
        break;

    case WPAD_FMT_TRAIN:
        fmtSize = sizeof(WPADTRStatus);
        break;

    case WPAD_FMT_BALANCE_CHECKER:
        fmtSize = sizeof(WPADBLStatus);
        break;

    case WPAD_FMT_VSM:
        fmtSize = sizeof(WPADVSStatus);
        break;

    case WPAD_FMT_BTN_ACC_DPD_EXTENDED:
        fmtSize = sizeof(WPADStatusEx);
        break;

    case WPAD_FMT_MOTION_PLUS:
        fmtSize = sizeof(WPADMPStatus);
        break;

    default:
        fmtSize = sizeof(WPADStatus);
        break;
    }

    return fmtSize;
}

// Whether two button words differ.
static u8 __wpadIsButtonChanged(u16 lhs, u16 rhs) {
    return lhs != rhs ? TRUE : FALSE;
} // (inlined)

// Whether two analog readings differ by more than `minDiff`.
static u8 __wpadIsAnalogChanged(s32 lhs, s32 rhs, s32 minDiff) {
    s32 diff = lhs - rhs < 0 ? rhs - lhs : lhs - rhs;

    return diff > minDiff ? TRUE : FALSE;
} // (inlined)

// Noise filter of one analog group: a change counts only after it was seen more often in a row than the filter's
// threshold; runs of unchanged samples let the counter decay.
static BOOL __wpadCalcAnalogNoise(WPADControlBlock* p_wpd, WPADNZFilter filter_type, BOOL analogChanged) {
    ASSERTLINE(filter_type >= 0 && filter_type < WPAD_MAX_NZFILTERS, 1387);

    if (analogChanged) {
        p_wpd->filterDiff[filter_type]++;

        if (p_wpd->filterDiff[filter_type] > _wpad_diff_count_threshold[filter_type]) {
            p_wpd->filterDiff[filter_type] = 0;
            p_wpd->filterSame[filter_type] = 0;
            return TRUE;
        }
    } else {
        p_wpd->filterSame[filter_type] = (p_wpd->filterSame[filter_type] + 1) % _wpad_hyst_count_threshold[filter_type];

        if (p_wpd->filterSame[filter_type] == _wpad_hyst_count_threshold[filter_type] - 1
            && p_wpd->filterDiff[filter_type])
        {
            p_wpd->filterDiff[filter_type]--;
        }
    }

    return FALSE;
} // (inlined)

// Whether the new sample `lhs` differs from the last kept one `rhs` beyond the noise filters: the auto-sleep timer
// and the screen saver only restart on a real change.
// 0x80375330
static BOOL __wpadIsControllerDataChanged(WPADControlBlock* p_wpd, void* lhs, void* rhs) {
    WPADStatus* lhsCore = lhs;
    WPADStatus* rhsCore = rhs;
    u8 isChanged = FALSE;

    if ((lhsCore->err == WPAD_ERR_OK || lhsCore->err == WPAD_ERR_CORRUPTED)
        && (rhsCore->err == WPAD_ERR_OK || rhsCore->err == WPAD_ERR_CORRUPTED))
    {
        isChanged |= __wpadIsButtonChanged(lhsCore->button, rhsCore->button);

        isChanged |= __wpadCalcAnalogNoise(p_wpd, WPAD_NZFILTER_ACC,
                                           __wpadIsAnalogChanged(lhsCore->accX, rhsCore->accX, 12)
                                               | __wpadIsAnalogChanged(lhsCore->accY, rhsCore->accY, 12)
                                               | __wpadIsAnalogChanged(lhsCore->accZ, rhsCore->accZ, 12));

        isChanged |= __wpadCalcAnalogNoise(p_wpd, WPAD_NZFILTER_DPD,
                                           __wpadIsAnalogChanged(lhsCore->obj[0].x, rhsCore->obj[0].x, 2)
                                               | __wpadIsAnalogChanged(lhsCore->obj[0].y, rhsCore->obj[0].y, 2)
                                               | __wpadIsAnalogChanged(lhsCore->obj[1].x, rhsCore->obj[1].x, 2)
                                               | __wpadIsAnalogChanged(lhsCore->obj[1].y, rhsCore->obj[1].y, 2)
                                               | __wpadIsAnalogChanged(lhsCore->obj[2].x, rhsCore->obj[2].x, 2)
                                               | __wpadIsAnalogChanged(lhsCore->obj[2].y, rhsCore->obj[2].y, 2)
                                               | __wpadIsAnalogChanged(lhsCore->obj[3].x, rhsCore->obj[3].x, 2)
                                               | __wpadIsAnalogChanged(lhsCore->obj[3].y, rhsCore->obj[3].y, 2));
    }

    if (lhsCore->err == WPAD_ERR_OK && rhsCore->err == WPAD_ERR_OK) {
        switch (p_wpd->dataFormat) {
        case WPAD_FMT_FS_BTN:
        case WPAD_FMT_FS_BTN_ACC:
        case WPAD_FMT_FS_BTN_ACC_DPD: {
            WPADFSStatus* lhsFS = lhs;
            WPADFSStatus* rhsFS = rhs;

            isChanged |= __wpadCalcAnalogNoise(p_wpd, WPAD_NZFILTER_EXT,
                                               __wpadIsAnalogChanged(lhsFS->fsAccX, rhsFS->fsAccX, 12)
                                                   | __wpadIsAnalogChanged(lhsFS->fsAccY, rhsFS->fsAccY, 12)
                                                   | __wpadIsAnalogChanged(lhsFS->fsAccZ, rhsFS->fsAccZ, 12));

            isChanged |= __wpadIsAnalogChanged(lhsFS->fsStickX, rhsFS->fsStickX, 1);
            isChanged |= __wpadIsAnalogChanged(lhsFS->fsStickY, rhsFS->fsStickY, 1);
        } break;

        case WPAD_FMT_CLASSIC_BTN:
        case WPAD_FMT_CLASSIC_BTN_ACC:
        case WPAD_FMT_CLASSIC_BTN_ACC_DPD:

        case WPAD_FMT_GUITAR:
        case WPAD_FMT_DRUM:
        case WPAD_FMT_TAIKO:
        case WPAD_FMT_TURNTABLE: {
            WPADCLStatus* lhsCL = lhs;
            WPADCLStatus* rhsCL = rhs;

            s32 leftStickDiv;
            s32 rightStickDiv;
            s32 triggerDiv;
            switch (p_wpd->devMode) {
            case WPAD_DEV_MODE_CLASSIC_REDUCED:
                leftStickDiv = 16;
                rightStickDiv = 32;
                triggerDiv = 8;
                break;

            case WPAD_DEV_MODE_CLASSIC_STANDARD:
                leftStickDiv = 4;
                rightStickDiv = 4;
                triggerDiv = 1;
                break;

            default:
                leftStickDiv = 1;
                rightStickDiv = 1;
                triggerDiv = 1;
                break;
            }

            isChanged |= __wpadIsButtonChanged(lhsCL->clButton, rhsCL->clButton);

            isChanged |= __wpadIsAnalogChanged(lhsCL->clLStickX / leftStickDiv, rhsCL->clLStickX / leftStickDiv, 1);
            isChanged |= __wpadIsAnalogChanged(lhsCL->clLStickY / leftStickDiv, rhsCL->clLStickY / leftStickDiv, 1);
            isChanged |= __wpadIsAnalogChanged(lhsCL->clRStickX / rightStickDiv, rhsCL->clRStickX / rightStickDiv, 1);
            isChanged |= __wpadIsAnalogChanged(lhsCL->clRStickY / rightStickDiv, rhsCL->clRStickY / rightStickDiv, 1);
            isChanged |= __wpadIsAnalogChanged(lhsCL->clTriggerL / triggerDiv, rhsCL->clTriggerL / triggerDiv, 1);
            isChanged |= __wpadIsAnalogChanged(lhsCL->clTriggerR / triggerDiv, rhsCL->clTriggerR / triggerDiv, 1);
        } break;

        case WPAD_FMT_TRAIN: {
            WPADTRStatus* lhsTR = lhs;
            WPADTRStatus* rhsTR = rhs;

            isChanged |= __wpadIsButtonChanged(lhsTR->trButton, rhsTR->trButton);
            isChanged |= __wpadIsAnalogChanged(lhsTR->brake, rhsTR->brake, 1);
            isChanged |= __wpadIsAnalogChanged(lhsTR->mascon, rhsTR->mascon, 1);
        } break;

        case WPAD_FMT_BALANCE_CHECKER: {
            WPADBLStatus* lhsBL = lhs;
            WPADBLStatus* rhsBL = rhs;

            isChanged |= __wpadCalcAnalogNoise(p_wpd, WPAD_NZFILTER_EXT,
                                               __wpadIsAnalogChanged(lhsBL->press[0], rhsBL->press[0], 50)
                                                   | __wpadIsAnalogChanged(lhsBL->press[1], rhsBL->press[1], 50)
                                                   | __wpadIsAnalogChanged(lhsBL->press[2], rhsBL->press[2], 50)
                                                   | __wpadIsAnalogChanged(lhsBL->press[3], rhsBL->press[3], 50));
        } break;

        case WPAD_FMT_VSM: {
            WPADVSStatus* lhsVS = lhs;

            if (p_wpd->currPwmDuty) {
                isChanged |= lhsVS->unknown42 > 200 ? TRUE : FALSE;
            }
        } break;

        case WPAD_FMT_MOTION_PLUS: {
            WPADMPStatus* lhsMP = lhs;
            WPADMPStatus* rhsMP = rhs;

            isChanged |= __wpadCalcAnalogNoise(p_wpd, WPAD_NZFILTER_MPLS,
                                               __wpadIsAnalogChanged(lhsMP->pitch, rhsMP->pitch, 64)
                                                   | __wpadIsAnalogChanged(lhsMP->yaw, rhsMP->yaw, 64)
                                                   | __wpadIsAnalogChanged(lhsMP->roll, rhsMP->roll, 64));

            if (lhsMP->stat & WPAD_MPLS_STATUS_EXTENSION_CONNECTED
                && rhsMP->stat & WPAD_MPLS_STATUS_EXTENSION_CONNECTED)
            {
                if (p_wpd->devMode == WPAD_DEV_MODE_MPLS_PT_FS) {
                    isChanged |= __wpadCalcAnalogNoise(
                        p_wpd, WPAD_NZFILTER_EXT,
                        __wpadIsAnalogChanged(lhsMP->ext.fs.fsAccX, rhsMP->ext.fs.fsAccX, 12)
                            | __wpadIsAnalogChanged(lhsMP->ext.fs.fsAccY, rhsMP->ext.fs.fsAccY, 12)
                            | __wpadIsAnalogChanged(lhsMP->ext.fs.fsAccZ, rhsMP->ext.fs.fsAccZ, 12));

                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.fs.fsStickX, rhsMP->ext.fs.fsStickX, 1);
                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.fs.fsStickY, rhsMP->ext.fs.fsStickY, 1);
                } else if (p_wpd->devMode == WPAD_DEV_MODE_MPLS_PT_CLASSIC) {
                    s32 lStickDiv = 16;
                    s32 rStickDiv = 32;
                    s32 triggerDiv = 8;

                    isChanged |= __wpadIsButtonChanged(lhsMP->ext.cl.clButton, rhsMP->ext.cl.clButton);

                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.cl.clLStickX / lStickDiv,
                                                       rhsMP->ext.cl.clLStickX / lStickDiv, 1);
                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.cl.clLStickY / lStickDiv,
                                                       rhsMP->ext.cl.clLStickY / lStickDiv, 1);
                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.cl.clRStickX / rStickDiv,
                                                       rhsMP->ext.cl.clRStickX / rStickDiv, 1);
                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.cl.clRStickY / rStickDiv,
                                                       rhsMP->ext.cl.clRStickY / rStickDiv, 1);
                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.cl.clTriggerL / triggerDiv,
                                                       rhsMP->ext.cl.clTriggerL / triggerDiv, 1);
                    isChanged |= __wpadIsAnalogChanged(lhsMP->ext.cl.clTriggerR / triggerDiv,
                                                       rhsMP->ext.cl.clTriggerR / triggerDiv, 1);
                }
            }
        } break;
        }
    }

    return isChanged;
}

// Counts the manager ticks the recalibration combination is held (A, B, plus and minus on the Wii Remote with a
// Nunchuk or Classic Controller attached, or on the Classic Controller) and recalibrates after 600.
// 0x80375FE0
static void __wpadCalcRecalibration(s32 chan, void* status) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    WPADCLStatus* clStatus = status;
    WPADMPStatus* mpStatus = status;

    s8 recalibrateComboPressed = 0;
    u16 clPressed = 0;

    if (clStatus->base.err != WPAD_ERR_OK && clStatus->base.err != WPAD_ERR_CORRUPTED) {
        return;
    }

    if (clStatus->base.button == (WPAD_BUTTON_A | WPAD_BUTTON_B | WPAD_BUTTON_PLUS | WPAD_BUTTON_MINUS)
        && (p_wpd->dataFormat == WPAD_FMT_FS_BTN || p_wpd->dataFormat == WPAD_FMT_FS_BTN_ACC
            || p_wpd->dataFormat == WPAD_FMT_FS_BTN_ACC_DPD || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN
            || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD
            || p_wpd->dataFormat == WPAD_FMT_MOTION_PLUS))
    {
        recalibrateComboPressed = 1;
    }

    if (p_wpd->devType == WPAD_DEV_CLASSIC) {
        clPressed = clStatus->clButton;
    }

    if (p_wpd->devType == WPAD_DEV_MPLS_PT_CLASSIC) {
        clPressed = mpStatus->ext.cl.clButton;
    }

    if (clPressed == (WPAD_CL_BUTTON_A | WPAD_CL_BUTTON_B | WPAD_CL_BUTTON_PLUS | WPAD_CL_BUTTON_MINUS)
        && (p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC
            || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD || p_wpd->dataFormat == WPAD_FMT_MOTION_PLUS))
    {
        recalibrateComboPressed = 1;
    }

    p_wpd->recalibrateCount += recalibrateComboPressed;

    if (p_wpd->recalibrateCount > 600) {
        WPADRecalibrate(chan);
    }
}

// Every fifth manager tick: compares the newest sample with the last kept one, keeps it on a change and restarts the
// auto-sleep timer, or disconnects the controller once it has been idle for the auto-sleep time.
// 0x803760D0
static void __wpadCalcControllerData(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL isChanged = FALSE;
    BOOL screenSaverFlag = FALSE;

    if (_wpadCheckCnt != 5) {
        return;
    }

    BOOL intrStatus = OSDisableInterrupts();

    u8 rxBufIndex = p_wpd->rxBufIndex != 0 ? 0 : 1;
    WPADStatus* status = &p_wpd->rxBufs[rxBufIndex].base;

    OSRestoreInterrupts(intrStatus);

    isChanged = __wpadIsControllerDataChanged(p_wpd, status, p_wpd->prBuf);

    __wpadCalcRecalibration(chan, status);

    if (isChanged) {
        screenSaverFlag = TRUE;
        p_wpd->lastUpdateTime = __OSGetSystemTime();
        memcpy(p_wpd->prBuf, status, sizeof p_wpd->prBuf);
    } else if (_wpadSleepTime) {
        s32 time = (__OSGetSystemTime() - p_wpd->lastUpdateTime) / OS_TIMER_CLOCK;

        if (time > _wpadSleepTime * 60) {
            __wpadDisconnect(chan, FALSE);
        }
    }

    if (p_wpd->prBuf[0].base.err != WPAD_ERR_OK && p_wpd->prBuf[0].base.err != WPAD_ERR_CORRUPTED) {
        memcpy(p_wpd->prBuf, status, sizeof p_wpd->prBuf);
    }

    __wpadSetScreenSaverFlag(screenSaverFlag);
}

// Every fifth manager tick: sends the next queued extension command (data format changes always, the others only
// while an extension is attached) when no standard command went out this tick.
static BOOL __wpadProcExtCommand(s32 chan, BOOL previousSuccess) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL success = FALSE;

    if (previousSuccess) {
        return TRUE;
    }

    if (_wpadExtCnt[chan] != 5) {
        goto end;
    }

    WPADCommand cmdBlk;
    if (!__wpadGetCommand(&p_wpd->extCmdQueue, &cmdBlk)) {
        goto end;
    }

    if (cmdBlk.reportId != RPTID_SET_DATA_REPORT_MODE && !p_wpd->info.attach) {
        goto end;
    }

    if (__wpadSendData(chan, cmdBlk) != WPAD_ERR_OK) {
        goto end;
    }

    __wpadPopCommand(&p_wpd->extCmdQueue);
    success = TRUE;
    _wpadExtCnt[chan] = 0;

end:
    _wpadExtCnt[chan] = _wpadExtCnt[chan] == 5 ? _wpadExtCnt[chan] : _wpadExtCnt[chan] + 1;

    return success;
} // no copy in retail (inlined)

// Keeps the rumble state alive: when no command carried the rumble bit for five ticks, sends a rumble report.
static void __wpadRumbleMotor(s32 chan, BOOL procSuccess) {
    WPADCommand cmdBlk;

    if (procSuccess == TRUE || __wpadGetQueueSize(&__rvl_p_wpadcb[chan]->stdCmdQueue) > 0) {
        __rvl_p_wpadcb[chan]->motorBusy = FALSE;
    } else if (_wpadRumbleCnt[chan] == 5) {
        __rvl_p_wpadcb[chan]->motorBusy = FALSE;

        cmdBlk.reportId = RPTID_SET_RUMBLE;
        cmdBlk.length = RPT10_SIZE;
        cmdBlk.data[RPT10_RUMBLE] = FALSE;
        cmdBlk.callback = NULL;
        __wpadSendDataSub(chan, cmdBlk);
    }

    _wpadRumbleCnt[chan] = __rvl_p_wpadcb[chan]->motorBusy ? _wpadRumbleCnt[chan] + 1 : 0;
} // no copy in retail (inlined)

// Sends the next queued standard command.
static BOOL __wpadProcCommand(s32 chan, BOOL previousSuccess) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (previousSuccess) {
        return TRUE;
    }

    WPADCommand cmdBlk;
    if (__wpadGetCommand(&p_wpd->stdCmdQueue, &cmdBlk) && __wpadSendData(chan, cmdBlk) == WPAD_ERR_OK) {
        __wpadPopCommand(&p_wpd->stdCmdQueue);
        return TRUE;
    }

    return FALSE;
} // no copy in retail (inlined)

// Rereads the system settings (pointer sensitivity, sensor bar position, rumble, speaker volume) once SC has
// flagged a change.
static void __wpadCalcSystemSettings(void) {
    if (SCCheckStatus() != SC_STATUS_OK) {
        return;
    }

    WUDUpdateSCSetting();

    if (_wpadSCSetting) {
        _wpadDpdSense = __wpadGetDpdSensitivity();
        _wpadSensorBarPos = __wpadGetSensorBarPosition();
        _wpadRumbleFlag = __wpadGetMotorMode();
        _wpadSpeakerVol = __wpadGetSpeakerVolume();

        _wpadSCSetting = FALSE;
    }
} // no copy in retail (inlined)

// Once a minute: passes a change of the WiFi channel the system publishes on to WUD, which keeps Bluetooth off it.
static void __wpadCalcAfh(void) {
    if (_wpadAfhCnt != 60000) {
        return;
    }

    u8* currAfhChannel = OSPhysicalToCached(OS_PHYS_WIFI_AFH_CHANNEL);
    DCInvalidateRange(currAfhChannel, sizeof *currAfhChannel);

    if (_wpadAfhChannel == *currAfhChannel) {
        return;
    }

    BOOL intrStatus = OSDisableInterrupts();

    _wpadAfhChannel = *currAfhChannel;

    OSRestoreInterrupts(intrStatus);

    WUDSetDisableChannel(_wpadAfhChannel);
} // no copy in retail (inlined)

// Sets the WiFi channel to keep Bluetooth off at once, unless the manager just did (then it is retried shortly).
void WPADSetDisableChannelImm(u8 afhChannel) {
    BOOL reset = FALSE;
    BOOL intrStatus = OSDisableInterrupts();

    if (_wpadAfhCnt < 100) {
        _wpadAfhCnt = 60000 - (100 - _wpadAfhCnt);
    } else {
        _wpadAfhChannel = afhChannel;
        _wpadAfhCnt = 0;

        reset = TRUE;
    }

    OSRestoreInterrupts(intrStatus);

    if (reset) {
        WUDSetDisableChannel(_wpadAfhChannel);
    }
} // no copy in retail (dead-stripped)

// Counts down a pending reconnect and resets the module when it expires; TRUE while a reconnect is pending.
static BOOL __wpadCalcReconnectWait(void) {
    if (_wpadOnReconnect >= 0) {
        if (--_wpadReconnectWait <= 0) {
            __wpadResetModule(_wpadOnReconnect);
        }

        return TRUE;
    }

    return FALSE;
} // no copy in retail (inlined)

// The 1 ms manager: installs the WUD callbacks once WUD is up, then per channel sends queued commands, keeps the
// rumble alive, watches the controller data and the radio quality, and runs the certificate check.
// 0x80376270
static void __wpadManageHandler(OSAlarm* alarm, OSContext* context) {
    s32 status = WPADGetStatus();

    if (status != WUD_LIB_STATUS_3) {
        if (status == WUD_LIB_STATUS_2 && !_wpadInitialized) {
            _wpadInitialized = TRUE;
            _wpadReconnectWait = 50;

            WUDSetHidConnCallback(__wpadConnectionCallback);
            WUDSetHidRecvCallback(__wpadReceiveCallback);
        }

        return;
    }

    if (__wpadCalcReconnectWait()) {
        return;
    }

    __wpadCalcAfh();
    __wpadCalcSystemSettings();

    s32 chan;
    BOOL procSuccess;
    for (chan = WPAD_CHAN0; chan < WPAD_MAX_CONTROLLERS; ++chan) {
        procSuccess = FALSE;

        if (__rvl_p_wpadcb[chan]->used) {
            procSuccess |= __wpadProcExtCommand(chan, procSuccess);
            procSuccess |= __wpadProcCommand(chan, procSuccess);

            __wpadRumbleMotor(chan, procSuccess);
            __wpadCalcControllerData(chan);
            __wpadCalcRadioQuality(chan);
        }

        if (__rvl_p_wpadcb[chan]->extWasDisconnected && __rvl_p_wpadcb[chan]->reconnectExtMs-- < 0) {
            __rvl_p_wpadcb[chan]->extWasDisconnected = FALSE;
        }

        __wpadCertWork(chan);

        if (__rvl_p_wpadcb[chan]->devType == WPAD_DEV_MOTION_PLUS
            || __rvl_p_wpadcb[chan]->devType == WPAD_DEV_MPLS_PT_FS
            || __rvl_p_wpadcb[chan]->devType == WPAD_DEV_MPLS_PT_CLASSIC
            || __rvl_p_wpadcb[chan]->devType == WPAD_DEV_MPLS_PT_FUTURE)
        {
            if (__rvl_p_wpadcb[chan]->mplsUptimeMs < 200) {
                ++__rvl_p_wpadcb[chan]->mplsUptimeMs;
            }
        }
    }

    _wpadSenseCnt = _wpadSenseCnt == 10 ? 0 : _wpadSenseCnt + 1;
    _wpadCheckCnt = _wpadCheckCnt == 5 ? 0 : _wpadCheckCnt + 1;
    _wpadAfhCnt = _wpadAfhCnt == 60000 ? 0 : _wpadAfhCnt + 1;

    BTA_HhGetAclQueueInfo();
}

// Alarm handler: runs the manager on its own stack.
// 0x80376CC0
static void __wpadManageHandler0(OSAlarm* alarm, OSContext* context) {
    OSSwitchFiberEx((u32)alarm, (u32)context, 0, 0, (u32)__wpadManageHandler,
                    (u32)&__wpadManageHandlerStack[sizeof __wpadManageHandlerStack]);
}

// Resets a channel's control block to the disconnected state.
// 0x80376CE0
static void __wpadClearControlBlock(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];
    WPADStatus* status;
    int filter;

    p_wpd->infoOut = NULL;

    p_wpd->motorRunning = FALSE;

    p_wpd->cmdBlkCallback = NULL;
    p_wpd->extensionCallback = NULL;
    p_wpd->samplingCallback = NULL;

    p_wpd->samplingBuf = NULL;
    p_wpd->samplingBufIndex = 0;
    p_wpd->samplingBufLength = 0;

    p_wpd->dataFormat = WPAD_FMT_CORE_BTN;
    p_wpd->status = WPAD_ERR_NO_CONTROLLER;
    p_wpd->devType = WPAD_DEV_NONE;
    p_wpd->devMode = WPAD_DEV_MODE_NORMAL;

    p_wpd->calibrated = FALSE;
    p_wpd->recalibrateCount = 0;

    p_wpd->statusReqBusy = FALSE;

    p_wpd->defaultDpdSize = 12;
    p_wpd->currentDpdCommand = WPAD_DPD_DISABLE;
    p_wpd->pendingDpdCommand = 0;

    for (filter = 0; filter < WPAD_MAX_NZFILTERS; ++filter) {
        p_wpd->filterDiff[filter] = 0;
        p_wpd->filterSame[filter] = 0;
    }

    p_wpd->lastUpdateTime = __OSGetSystemTime();
    p_wpd->lastReportSendTime = __OSGetSystemTime();
    p_wpd->cmdTimeoutAction = 0;
    p_wpd->field_0x90D = 0;
    p_wpd->field_0x908 = 0;
    p_wpd->wmReadDataPtr = NULL;
    p_wpd->wmReadAddr = 0;
    p_wpd->wmReadLength = 0;
    p_wpd->wmReadErr = 0;
    p_wpd->devHandle = WUD_DEV_HANDLE_INVALID;
    p_wpd->used = FALSE;
    p_wpd->handshakeFinished = FALSE;
    p_wpd->oldFw = 0;
    p_wpd->radioQuality = WPAD_RADIO_QUALITY_BAD;
    p_wpd->radioQualityOkMs = 0;
    p_wpd->audioFrames = 0;
    p_wpd->keyIdx = 0;
    p_wpd->radioSensitivity = 0;
    p_wpd->packetCnt = 0;
    p_wpd->disconnect = TRUE;
    p_wpd->getInfoBusy = FALSE;
    p_wpd->getInfoCB = NULL;
    p_wpd->savePower = FALSE;
    p_wpd->blcBattery = 4;
    p_wpd->savedDevType = WPAD_DEV_NONE;
    p_wpd->extWasDisconnected = FALSE;
    p_wpd->reconnectExtMs = 0;
    p_wpd->interleaveFlags = WPAD_ILBUF_NONE;

    memset(&p_wpd->info, 0, sizeof p_wpd->info);
    memset(&p_wpd->wmReadDataBuf, 0, sizeof p_wpd->wmReadDataBuf);
    memset(&p_wpd->devConf, 0, sizeof p_wpd->devConf);
    memset(&p_wpd->extConf, 0, sizeof p_wpd->extConf);
    memset(&p_wpd->key, 0, sizeof p_wpd->key);
    memset(&p_wpd->ft, 0, sizeof p_wpd->ft);
    memset(&p_wpd->sb, 0, sizeof p_wpd->sb);
    memset(&p_wpd->gameInfo, 0, sizeof p_wpd->gameInfo);

    p_wpd->rxBufIndex = 0;
    memset(p_wpd->rxBufs, 0, sizeof p_wpd->rxBufs);
    status = &p_wpd->rxBufs[0].base;
    status->err = WPAD_ERR_NO_CONTROLLER;
    status = &p_wpd->rxBufs[1].base;
    status->err = WPAD_ERR_NO_CONTROLLER;
    memcpy(p_wpd->prBuf, &p_wpd->rxBufs[0], sizeof p_wpd->prBuf);

    p_wpd->gameInfoErr[0] = -1;
    p_wpd->gameInfoErr[1] = -1;

    p_wpd->stdCmdQueue.commands = p_wpd->stdCmdQueueList;
    p_wpd->stdCmdQueue.capacity = WPAD_COMMAND_CMD_MAX_LEN;
    p_wpd->extCmdQueue.commands = p_wpd->extCmdQueueList;
    p_wpd->extCmdQueue.capacity = WPAD_COMMAND_EXT_MAX_LEN;

    WPADiClearQueue(&p_wpd->stdCmdQueue);
    WPADiClearQueue(&p_wpd->extCmdQueue);

    p_wpd->isInitingMpls = FALSE;
    p_wpd->controlMplsBusy = FALSE;
    p_wpd->mplsCBReadBuf[0] = 0;
    p_wpd->mplsCBReadBuf[1] = 0;
    p_wpd->pendingMplsCommand = 0;
    p_wpd->mplsCBCounter = 3;
    p_wpd->noParseMplsCount = 5;
    p_wpd->controlMplsCB = NULL;
    p_wpd->mplsUptimeMs = 0;

    p_wpd->certChallengeRandomBit = -1;
    p_wpd->certWorkBusy = FALSE;
    p_wpd->certState = WPAD_STATE_CERT_INVALID_STATE;
    p_wpd->certValidityStatus = WPAD_CERT_UNCHECKED;
    p_wpd->certStateWorkMs = 3000;
    p_wpd->certWorkCounter = 2;
    p_wpd->wmParamOffset = 0;
    p_wpd->certParamPtr = NULL;

    memset(p_wpd->certLintX, 0, sizeof p_wpd->certLintX);
    memset(p_wpd->certLintY, 0, sizeof p_wpd->certLintY);
    memset(p_wpd->certLintBig, 0, sizeof p_wpd->certLintBig);
    LINTGetSize(p_wpd->certLintX) = LINTGetSize(p_wpd->certLintY) = LINTGetSize(p_wpd->certLintBig) = 1;

    p_wpd->noParseExtCount = 0;
    p_wpd->extErr = WPAD_ERR_NO_CONTROLLER;
    p_wpd->extDevType = WPAD_DEV_NONE;
    p_wpd->extDataLength = 0;
    memset(&p_wpd->extDataBuf, 0, sizeof p_wpd->extDataBuf);

    WPADiClearMemBlock(chan);

    p_wpd->field_0xAE4 = 0;

    _wpadExtCnt[chan] = 0;
    _wpadRumbleCnt[chan] = 0;
}

// Sets up the library once WUD is initialised: the control blocks, the settings read from SC, the extension
// libraries' initialisers and the manager alarm.
// 0x80377020
static void __wpadInitSub(void) {
    __wpadSetSensorBarPower(TRUE);

    s32 chan;
    int i;
    for (i = 0; i < WUD_MAX_DEV_ENTRY; ++i) {
        _wpadHandle2PortTable[i] = WUD_DEV_HANDLE_INVALID;
    }

    for (chan = 0; chan < WPAD_MAX_CONTROLLERS; ++chan) {
        __rvl_p_wpadcb[chan] = &__rvl_wpadcb[chan];

        _wpadIsUsedChannel[chan] = FALSE;

        __rvl_p_wpadcb[chan]->connectCallback = NULL;
        __wpadClearControlBlock(chan);
        OSInitThreadQueue(&__rvl_wpadcb[chan].threadQueue);
        __rvl_p_wpadcb[chan]->certMayVerifyByCalibBlock = FALSE;

        _wpadExtCnt[chan] = 0;
        _wpadRumbleCnt[chan] = 0;
    }

    _wpadSleepTime = 5;
    _wpadGameCode = OSGetAppGamename();
    _wpadGameType = OSGetAppType();
    _wpadDpdSense = __wpadGetDpdSensitivity();
    _wpadSensorBarPos = __wpadGetSensorBarPosition();
    _wpadRumbleFlag = __wpadGetMotorMode();
    _wpadSpeakerVol = __wpadGetSpeakerVolume();
    _wpadSenseCnt = 0;
    _wpadCheckCnt = 0;
    _wpadAfhCnt = 0;
    _wpadShutdownFlag = FALSE;
    _wpadSCSetting = TRUE;
    _wpadAfhChannel = -1;
    _wpadUsedCallback = FALSE;

    OSRegisterVersion(__WPADVersion);

    if (_wpadVSMInit) {
        _wpadVSMInit();
    }
    if (_wpadTRNInit) {
        _wpadTRNInit();
    }
    if (_wpadGTRInit) {
        _wpadGTRInit();
    }
    if (_wpadDRMInit) {
        _wpadDRMInit();
    }
    if (_wpadTKOInit) {
        _wpadTKOInit();
    }
    if (_wpadTBLInit) {
        _wpadTBLInit();
    }
    if (_wpadBLKInit) {
        _wpadBLKInit();
    }

    OSCreateAlarm(&_wpadManageAlarm);
    OSSetPeriodicAlarm(&_wpadManageAlarm, OSGetTime(), OSMillisecondsToTicks(1), __wpadManageHandler0);
}

// Initialises the library: registers the shutdown function and starts WUD.
// 0x803772B0
void WPADInit(void) {
    _wpadStartup = TRUE;

    if (!_wpadRegisterShutdownFunc) {
        OSRegisterShutdownFunction(&ShutdownFunctionInfo);
        _wpadRegisterShutdownFunc = TRUE;
    }

    BOOL wudInitSuccess = WUDInit();
    if (wudInitSuccess) {
        _wpadInitialized = FALSE;
        _wpadOnReconnect = -1;
        _wpadReconnectWait = 50;
        __wpadInitSub();
    }
}

// Shutdown entry point: empty in this drop (OnShutdown does the work).
void WPADShutdown(void) {
} // no copy in retail (dead-stripped)

// Stops the manager and shuts WUD down.
static void __wpadShutdown(BOOL saveSimpleDevs) {
    OSCancelAlarm(&_wpadManageAlarm);
    WUDSetHidRecvCallback(NULL);
    WUDShutdown(saveSimpleDevs);
} // no copy in retail (inlined)

// Final teardown: hides the console from the controllers, forgets the channel history and shuts down.
static void __wpadCleanup(void) {
    BOOL intrStatus = OSDisableInterrupts();

    if (_wpadShutdownFlag) {
        OSRestoreInterrupts(intrStatus);
        return;
    }

    _wpadShutdownFlag = TRUE;
    WUDSetVisibility(FALSE, FALSE);

    s32 chan;
    for (chan = WPAD_CHAN0; chan < WPAD_MAX_CONTROLLERS; ++chan) {
        WUDSetDeviceHistory(chan, NULL);
    }

    __wpadShutdown(FALSE);

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (inlined)

// Reconnect entry point: empty in this drop (__WPADReconnect does the work).
void WPADReconnect(void) {
} // no copy in retail (dead-stripped)

// Resets the Bluetooth controller and shuts down; WUD reconnects the controllers when it is started again.
static void __wpadResetModule(BOOL saveSimpleDevs) {
    BTA_DmSendHciReset();
    __wpadShutdown(saveSimpleDevs);
} // no copy in retail (inlined)

// Schedules the module reset of a reconnect (the manager runs it after _wpadReconnectWait ticks).
static void __wpadReconnectStart(BOOL saveSimpleDevs) {
    BOOL intrStatus = OSDisableInterrupts();

    if (!_wpadStartup) {
        OSRestoreInterrupts(intrStatus);
        return;
    }

    if (_wpadShutdownFlag) {
        OSRestoreInterrupts(intrStatus);
        return;
    }

    _wpadShutdownFlag = TRUE;
    _wpadOnReconnect = saveSimpleDevs ? TRUE : FALSE;

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (inlined)

// Starts a reconnect from the system menu (IPL) only.
void __WPADReconnect(BOOL saveSimpleDevs) {
    if (__OSInIPL) {
        __wpadReconnectStart(saveSimpleDevs);
    }
} // no copy in retail (dead-stripped)

// Empty in this drop.
void WPADClearPortMapTable(void) {
} // no copy in retail (dead-stripped)

// Always succeeds in this drop (the manager follows the system's WiFi channel itself).
BOOL WPADSetDisableChannel(void) {
    return TRUE;
} // no copy in retail (dead-stripped)

// The pairing calls forward to WUD.
BOOL WPADStartSyncDevice(void) {
    return WUDStartSyncDevice();
} // no copy in retail (dead-stripped)

BOOL WPADStartFastSyncDevice(void) {
    return WUDStartFastSyncDevice();
} // no copy in retail (dead-stripped)

BOOL WPADStartSimpleSync(void) {
    return WUDStartSyncSimple();
} // no copy in retail (dead-stripped)

// 0x80377320
BOOL WPADStartFastSimpleSync(void) {
    return WUDStartFastSyncSimple();
}

// 0x80377330
BOOL WPADStopSimpleSync(void) {
    return WUDStopSyncSimple();
}

BOOL WPADCancelSyncDevice(void) {
    return WUDCancelSyncDevice();
} // no copy in retail (dead-stripped or inlined)

BOOL WPADStartClearDevice(void) {
    return WUDStartClearDevice();
} // no copy in retail (dead-stripped)

int WPADGetRegisteredDevNum(void) {
    return WUDGetRegisteredDevNum();
} // no copy in retail (dead-stripped)

int WPADGetTemporaryDevNum(void) {
    return WUDGetTemporaryDevNum();
} // no copy in retail (dead-stripped)

WPADSyncDeviceCallback WPADSetSyncDeviceCallback(WPADSyncDeviceCallback cb) {
    return WUDSetSyncDeviceCallback(cb);
} // no copy in retail (dead-stripped)

// 0x80377340
WPADSyncDeviceCallback WPADSetSimpleSyncCallback(WPADSyncDeviceCallback cb) {
    return WUDSetSyncSimpleCallback(cb);
}

WPADClearDeviceCallback WPADSetClearDeviceCallback(WPADClearDeviceCallback cb) {
    return WUDSetClearDeviceCallback(cb);
} // no copy in retail (dead-stripped)

// Installs the allocator WUD takes its device memory from.
// 0x80377350
void WPADRegisterAllocator(WPADAlloc alloc, WPADFree free) {
    WUDRegisterAllocator(alloc, free);
}

u32 WPADGetWorkMemorySize(void) {
    return WUDGetAllocatedMemSize();
} // no copy in retail (dead-stripped)

// 0x80377360
s32 WPADGetStatus(void) {
    return WUDGetStatus();
}

// The radio sensitivity of a channel: the share of expected reports that arrived, in percent.
// 0x80377370
u8 WPADGetRadioSensitivity(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    u8 radioSensitivity = p_wpd->radioSensitivity;

    OSRestoreInterrupts(intrStatus);

    return radioSensitivity;
}

// Copies the Bluetooth address of the controller on a channel (zeros when none is connected).
void WPADGetAddress(s32 chan, BD_ADDR addr) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(addr != NULL, 2666);

    BOOL intrStatus = OSDisableInterrupts();

    s8 dev_handle = p_wpd->devHandle;

    OSRestoreInterrupts(intrStatus);

    BD_ADDR_PTR devAddr = _WUDGetDevAddr(dev_handle);

    if (devAddr) {
        memcpy(addr, devAddr, BD_ADDR_LEN);
    } else {
        memset(addr, 0, BD_ADDR_LEN);
    }
} // no copy in retail (dead-stripped or inlined)

// Maps a pointer sensor object to the screen for the sensor bar position: below the screen the vertical range is
// shifted.
void WPADGetCalibratedDPDObject(DPDObject* dst, const DPDObject* src) {
    const f32 offset_y = 288.0f;
    const f32 max_y = 768.0f;
    const f32 narrow_y = 480.0f;

    ASSERTLINE(src != NULL && dst != NULL, 2700);

    f32 y;

    if (WPADGetSensorBarPosition() == SC_SENSOR_BAR_TOP) {
        y = src->y * max_y / narrow_y;
    } else {
        y = (src->y - offset_y) * max_y / narrow_y;
    }

    if (dst != src) {
        *dst = *src;
    }

    dst->y = y;
} // no copy in retail (dead-stripped)

// 0x803773C0
u8 WPADGetSensorBarPosition(void) {
    BOOL intrStatus = OSDisableInterrupts();

    u8 sensorBarPos = _wpadSensorBarPos;

    OSRestoreInterrupts(intrStatus);

    return sensorBarPos;
}

// Whether the console accepts new controller connections.
BOOL WPADSetAcceptConnection(BOOL accept) {
    u8 connectable = accept ? TRUE : FALSE;
    BOOL success = FALSE;

    if (WPADGetStatus() == WUD_LIB_STATUS_3 && !WUDIsBusy()) {
        WUDSetVisibility(FALSE, connectable);
        success = TRUE;
    }

    return success;
} // no copy in retail (dead-stripped)

BOOL WPADGetAcceptConnection(void) {
    return WUDGetConnectable() == TRUE ? TRUE : FALSE;
} // no copy in retail (dead-stripped)

// Command callback of the last setup read: the connection is complete.
// 0x80377400
static void __wpadSetupConnectionCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (result == WPAD_ERR_OK) {
        p_wpd->handshakeFinished = TRUE;

        if (p_wpd->connectCallback) {
            p_wpd->connectCallback(chan, result);
        }
    } else {
        __wpadDisconnect(chan, FALSE);
    }
}

// Command callback of the setup commands: a failed command drops the connection.
// 0x803774D0
static void __wpadAbortConnectionCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (result != WPAD_ERR_OK) {
        WPADiClearQueue(&p_wpd->stdCmdQueue);
        __wpadDisconnect(chan, FALSE);
    }
}

// Command callback of the first read of a new connection (whether address 0x1770 answers): queues the setup
// commands (core data format, pointer sensor off, LEDs, the two game info blocks, the calibration, a status
// request).
// 0x803775C0
static void __wpadInitConnectionCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (result == WPAD_ERR_NO_CONTROLLER) {
        return;
    }

    u32 address;

    BOOL intrStatus = OSDisableInterrupts();

    p_wpd->oldFw = result == WPAD_ERR_OK ? 1 : 0;
    p_wpd->status = WPAD_ERR_OK;

    OSRestoreInterrupts(intrStatus);

    u16 size = result == WPAD_ERR_OK ? 20 : 42;
    address = result == WPAD_ERR_OK ? WM_ADDR_MEM_176C : WM_ADDR_MEM_DEV_CONFIG_0;
    u8 port = p_wpd->devType == WPAD_DEV_BALANCE_CHECKER ? 1 : 1 << chan;

    WPADiSendSetReportType(&p_wpd->stdCmdQueue, 0, p_wpd->savePower, __wpadAbortConnectionCallback);
    WPADiSendDPDCSB(&p_wpd->stdCmdQueue, FALSE, __wpadAbortConnectionCallback);
    WPADiSendSetPort(&p_wpd->stdCmdQueue, port, __wpadAbortConnectionCallback);
    WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, sizeof(WPADMEMGameInfo), WM_ADDR_MEM_GAME_INFO_0,
                      __wpadAbortConnectionCallback);
    WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, sizeof(WPADMEMGameInfo), WM_ADDR_MEM_GAME_INFO_1,
                      __wpadAbortConnectionCallback);
    WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, size, address, __wpadSetupConnectionCallback);
    WPADiSendGetContStat(&p_wpd->stdCmdQueue, NULL, NULL);
}

// Picks the channel of a new connection: channel 3 for the Balance Board, else the free channel the device last
// used, else the first free one.
// 0x80377E90
static s32 __wpadRetrieveChannel(WUDDevInfo* devInfo) {
    BD_ADDR_PTR devAddr;
    int i;
    s32 chan = WPAD_CHAN_INVALID;

    u8 devHandle = devInfo->devHandle;
    devAddr = _WUDGetDevAddr(devHandle);

    if (WUD_DEV_NAME_IS_WBC(devInfo->conf.devName)) {
        chan = WPAD_CHAN3;

        if (__rvl_p_wpadcb[chan]->used) {
            btm_remove_acl(devAddr);
            return WPAD_CHAN_INVALID;
        }
    } else {
        for (i = 0; i < WPAD_MAX_CONTROLLERS; ++i) {
            if (WUDIsLatestDevice(i, devAddr) && !_wpadIsUsedChannel[i]) {
                chan = i;
                break;
            }

            if (!_wpadIsUsedChannel[i] && chan < WPAD_CHAN0) {
                chan = i;
            }
        }
    }

    ASSERTLINE((chan >= 0) && (chan < WPAD_MAX_CONTROLLERS), 2922);
    ASSERTLINE(__rvl_p_wpadcb[chan]->used == FALSE, 2923);

    if (!WUDIsLatestDevice(chan, devAddr)) {
        WUDSetDeviceHistory(chan, devAddr);
    }

    _wpadIsUsedChannel[chan] = TRUE;
    return chan;
}

// WUD's connection callback: sets up the channel of a new controller and starts the setup reads, or fails the
// pending commands of a lost one and clears its channel.
// 0x80377FB0
static void __wpadConnectionCallback(WUDDevInfo* devInfo, u8 success) {
    UINT8 dev_handle = devInfo->devHandle;

    ASSERTMSG(dev_handle <= WUD_MAX_DEV_ENTRY, "__wpadConnectionCallback(): Illegal dev_handle\n");

    s32 chan;
    WPADControlBlock* p_wpd;
    WPADCommand cmdBlk;

    if (success) {
        chan = __wpadRetrieveChannel(devInfo);
        if (chan < 0) {
            return;
        }

        _wpadHandle2PortTable[dev_handle] = (UINT8)chan;

        __wpadClearControlBlock(chan);
        p_wpd = __rvl_p_wpadcb[chan];

        if (WUD_DEV_NAME_IS_CNT(&devInfo->conf.devName)) {
            p_wpd->devType = WPAD_DEV_CORE;
            p_wpd->dataFormat = WPAD_FMT_CORE_BTN;
        } else if (WUD_DEV_NAME_IS_WBC(&devInfo->conf.devName) && WUDIsLinkedWBC()) {
            p_wpd->devType = WPAD_DEV_BALANCE_CHECKER;
            p_wpd->dataFormat = WPAD_FMT_BALANCE_CHECKER;
        } else {
            p_wpd->devType = WPAD_DEV_FUTURE;
            p_wpd->dataFormat = WPAD_FMT_CORE_BTN;
        }

        p_wpd->devHandle = dev_handle;
        p_wpd->used = TRUE;
        p_wpd->status = WPAD_ERR_OK;
        p_wpd->radioSensitivity = 100;
        p_wpd->disconnect = FALSE;
        p_wpd->extState = WPAD_STATE_EXT_UNINITIALIZED;
        p_wpd->savedDevType = p_wpd->devType;

        WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, 1, WM_ADDR_MEM_1770,
                          __wpadInitConnectionCallback);
        __wpadSetScreenSaverFlag(TRUE);
    } else {
        chan = _wpadHandle2PortTable[dev_handle];
        _wpadHandle2PortTable[dev_handle] = WUD_DEV_HANDLE_INVALID;
        if (chan == WUD_DEV_HANDLE_INVALID) {
            return;
        }

        // The assertion lets chan == WPAD_MAX_CONTROLLERS through, one past the control block table.
        ASSERTLINE(chan <= WPAD_MAX_CONTROLLERS, 2991);

        p_wpd = __rvl_p_wpadcb[chan];
        p_wpd->status = WPAD_ERR_NO_CONTROLLER;

        if (p_wpd->cmdBlkCallback) {
            p_wpd->cmdBlkCallback(chan, WPAD_ERR_NO_CONTROLLER);
        } else if (p_wpd->memBlock.callback) {
            p_wpd->memBlock.callback(chan, WPAD_ERR_NO_CONTROLLER);
        }

        while (__wpadGetCommand(&p_wpd->stdCmdQueue, &cmdBlk)) {
            if (cmdBlk.callback) {
                cmdBlk.callback(chan, WPAD_ERR_NO_CONTROLLER);
            }

            __wpadPopCommand(&p_wpd->stdCmdQueue);
        }

        if (p_wpd->samplingBuf) {
            WPADSetAutoSamplingBuf(chan, p_wpd->samplingBuf, p_wpd->samplingBufLength);
        }

        __wpadClearControlBlock(chan);
        _wpadIsUsedChannel[chan] = FALSE;

        if (p_wpd->connectCallback) {
            p_wpd->connectCallback(chan, WPAD_ERR_NO_CONTROLLER);
        }
    }
}

// WUD's receive callback: hands an input report to the parser of the channel the device handle is mapped to.
// 0x80378440
static void __wpadReceiveCallback(UINT8 dev_handle, UINT8* p_rpt, UINT16 len) {
    ASSERTMSG(dev_handle <= WUD_MAX_DEV_ENTRY, "__wpadReceiveCallback(): Illegal dev_handle!\n");

    if (dev_handle > WUD_MAX_DEV_ENTRY) {
        return;
    }

    UINT8 port = _wpadHandle2PortTable[dev_handle];

    if (port < (u32)WPAD_MAX_CONTROLLERS) {
        WPADiHIDParser(port, p_rpt);
    }
}

// The connection status of a channel (WPAD_ERR_NO_CONTROLLER, WPAD_ERR_BUSY, WPAD_ERR_OK).
static s32 __wpadGetConnectionStatus(s32 chan) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3088);

    BOOL intrStatus = OSDisableInterrupts();

    s32 connStatus = p_wpd->status;

    OSRestoreInterrupts(intrStatus);

    return connStatus;
} // no copy in retail (inlined)

// The acceleration of one g on each axis, for the Wii Remote or the Nunchuk, from their calibration.
// 0x80378470
void WPADGetAccGravityUnit(s32 chan, u32 type, WPADAccGravityUnit* acc) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3112);
    ASSERTLINE(p_wpd->status != WPAD_ERR_NO_CONTROLLER, 3113);
    ASSERTLINE(acc != NULL, 3114);

    BOOL intrStatus = OSDisableInterrupts();

    if (acc != NULL) {
        switch (type) {
        case WPAD_ACC_GRAVITY_UNIT_CORE:
            acc->x = p_wpd->devConf.acc1g.x - p_wpd->devConf.acc0g.x;
            acc->y = p_wpd->devConf.acc1g.y - p_wpd->devConf.acc0g.y;
            acc->z = p_wpd->devConf.acc1g.z - p_wpd->devConf.acc0g.z;
            break;

        case WPAD_ACC_GRAVITY_UNIT_FS:
            acc->x = p_wpd->extConf.fs.acc1g.x - p_wpd->extConf.fs.acc0g.x;
            acc->y = p_wpd->extConf.fs.acc1g.y - p_wpd->extConf.fs.acc0g.y;
            acc->z = p_wpd->extConf.fs.acc1g.z - p_wpd->extConf.fs.acc0g.z;
            break;
        }
    }

    OSRestoreInterrupts(intrStatus);
}

// The trigger rest positions of the Classic Controller.
void WPADGetCLTriggerThreshold(s32 chan, u8* left, u8* right) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3152);
    ASSERTLINE(p_wpd->status != WPAD_ERR_NO_CONTROLLER, 3153);
    ASSERTLINE(p_wpd->devType == WPAD_DEV_CLASSIC, 3154);
    ASSERTLINE(left != NULL && right != NULL, 3155);

    BOOL intrStatus = OSDisableInterrupts();

    *left = p_wpd->extConf.cl.triggerL;
    *right = p_wpd->extConf.cl.triggerR;

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (dead-stripped)

// Command callback of the LED report that precedes a sleep disconnect: closes the HID connection.
// 0x80378550
static void __wpadDisconnectCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (result == WPAD_ERR_NO_CONTROLLER) {
        return;
    }

    BTA_HhClose(p_wpd->devHandle);
}

// Drops a connection: a sleep switches the LEDs off and then closes the HID connection, otherwise the ACL link is
// removed at once.
static inline void __wpadDisconnect(s32 chan, BOOL sleep) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    s32 connStatus = __wpadGetConnectionStatus(chan);
    if (connStatus == WPAD_ERR_NO_CONTROLLER) {
        return;
    }

    if (sleep) {
        BOOL intrStatus = OSDisableInterrupts();

        if (p_wpd->disconnect) {
            OSRestoreInterrupts(intrStatus);
            return;
        }

        p_wpd->disconnect = TRUE;

        OSRestoreInterrupts(intrStatus);

        WPADControlLed(chan, 0, __wpadDisconnectCallback);
    } else {
        BD_ADDR devAddr;
        WPADGetAddress(chan, devAddr);

        btm_remove_acl(devAddr);
    }
} // no copy in retail (inlined)

// Disconnects the controller on a channel and forgets it as the channel's last device.
// 0x80378580
void WPADDisconnect(s32 chan) {
    s32 connStatus = __wpadGetConnectionStatus(chan);
    if (connStatus == WPAD_ERR_NO_CONTROLLER) {
        return;
    }

    WUDSetDeviceHistory(chan, NULL);
    __wpadDisconnect(chan, TRUE);
}

// Sets the idle time in minutes after which a controller is disconnected (0: never).
// 0x80378640
void WPADSetAutoSleepTime(u8 time) {
    BOOL intrStatus = OSDisableInterrupts();

    _wpadSleepTime = time;

    OSRestoreInterrupts(intrStatus);
}

// Restarts the auto-sleep timer of a channel.
void WPADResetAutoSleepTimeCount(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    p_wpd->lastUpdateTime = __OSGetSystemTime();

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (dead-stripped)

// Milliseconds since the auto-sleep timer of a channel last restarted.
u32 WPADGetAutoSleepTimeCount(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    OSTime time = __OSGetSystemTime();
    u32 count = OSTicksToMilliseconds(OSDiffTick(time, p_wpd->lastUpdateTime));

    OSRestoreInterrupts(intrStatus);

    return count;
} // no copy in retail (dead-stripped)

// The device type of a channel and its status: no controller, busy until the connection setup is complete, or OK.
// 0x80378680
s32 WPADProbe(s32 chan, WPADDeviceType* devType) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3332);

    BOOL intrStatus = OSDisableInterrupts();

    if (devType) {
        *devType = p_wpd->devType;
    }

    s32 status = p_wpd->status;
    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (p_wpd->devType == WPAD_DEV_NONE) {
            status = WPAD_ERR_NO_CONTROLLER;
        } else if (!p_wpd->handshakeFinished) {
            status = WPAD_ERR_BUSY;
        }
    }

    OSRestoreInterrupts(intrStatus);

    return status;
}

// Installs the callback run after each new sample; warns when it replaces KPAD's.
// 0x80378710
WPADSamplingCallback WPADSetSamplingCallback(s32 chan, WPADSamplingCallback cb) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3371);

    if (WPADIsUsedCallbackByKPAD()) {
        OSReport("WARNING: Overwritten the callback needed by KPAD.\n");
        OSReport("         Please call KPADSetSamplingCallback instead of WPADSetSamplingCallback.\n");
    }

    WPADSamplingCallback old;
    BOOL intrStatus = OSDisableInterrupts();

    old = p_wpd->samplingCallback;
    p_wpd->samplingCallback = cb;

    OSRestoreInterrupts(intrStatus);

    return old;
}

// Installs the connect/disconnect callback; warns when it replaces KPAD's.
// 0x803787A0
WPADConnectCallback WPADSetConnectCallback(s32 chan, WPADConnectCallback cb) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3402);

    if (WPADIsUsedCallbackByKPAD()) {
        OSReport("WARNING: Overwritten the callback needed by KPAD.\n");
        OSReport("         Please call KPADSetConnectCallback instead of WPADSetConnectCallback.\n");
    }

    WPADConnectCallback old;
    BOOL intrStatus = OSDisableInterrupts();

    old = p_wpd->connectCallback;
    p_wpd->connectCallback = cb;

    OSRestoreInterrupts(intrStatus);

    return old;
}

// Installs the callback run when an extension is attached or removed.
// 0x80378830
WPADExtensionCallback WPADSetExtensionCallback(s32 chan, WPADExtensionCallback cb) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3434);

    WPADExtensionCallback old;
    BOOL intrStatus = OSDisableInterrupts();

    old = p_wpd->extensionCallback;
    p_wpd->extensionCallback = cb;

    OSRestoreInterrupts(intrStatus);

    return old;
}

// 0x80378890
u32 WPADGetDataFormat(s32 chan) {
    u32 format;

    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(0 <= chan && chan < WPAD_MAX_CONTROLLERS, 3477);

    BOOL intrStatus = OSDisableInterrupts();

    format = p_wpd->dataFormat;

    OSRestoreInterrupts(intrStatus);

    return format;
}

// Queues the report that switches the controller to a data format.
// 0x803788E0
s32 WPADSetDataFormat(s32 chan, u32 fmt) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(0 <= chan && chan < WPAD_MAX_CONTROLLERS, 3524);
    ASSERTLINE(WUDIsLinkedWBC() || fmt != WPAD_FMT_BALANCE_CHECKER, 3525);
    ASSERTLINE(WPADIsEnabledTRN() || fmt != WPAD_FMT_TRAIN, 3526);
    ASSERTLINE(WPADIsEnabledGTR() || fmt != WPAD_FMT_GUITAR, 3527);
    ASSERTLINE(WPADIsEnabledDRM() || fmt != WPAD_FMT_DRUM, 3528);
    ASSERTLINE(WPADIsEnabledVSM() || fmt != WPAD_FMT_VSM, 3529);
    ASSERTLINE(WPADIsEnabledTKO() || fmt != WPAD_FMT_TAIKO, 3530);
    ASSERTLINE(WPADIsEnabledTBL() || fmt != WPAD_FMT_TURNTABLE, 3531);
    ASSERTLINE(WPADIsEnabledBLK() || fmt != WPAD_FMT_BULK, 3532);

    s32 status;
    BOOL intrStatus = OSDisableInterrupts();

    BOOL handshakeFinished = p_wpd->handshakeFinished;
    status = p_wpd->status;
    u32 currFormat = p_wpd->dataFormat;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return WPAD_ERR_NO_CONTROLLER;
    }

    if (!handshakeFinished) {
        return WPAD_ERR_BUSY;
    }

    if (currFormat == fmt) {
        return WPAD_ERR_OK;
    }

    if (WPADiSendSetReportType(&p_wpd->stdCmdQueue, fmt, p_wpd->savePower, NULL)) {
        intrStatus = OSDisableInterrupts();

        p_wpd->dataFormat = fmt;
        p_wpd->interleaveFlags = WPAD_ILBUF_NONE;

        OSRestoreInterrupts(intrStatus);

        status = WPAD_ERR_OK;
    } else {
        status = WPAD_ERR_BUSY;
    }

    return status;
}

// Reads the controller status synchronously (sleeps the calling thread until the reply).
s32 WPADGetInfo(s32 chan, WPADInfo* info) {
    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3575);

    s32 result = WPADGetInfoAsync(chan, info, __wpadSyncCallback);

    if (result == WPAD_ERR_BUSY) {
        return result;
    }

    return __wpadSync(chan);
} // no copy in retail (dead-stripped)

// Command callback of WPADGetInfoAsync: passes the result on and frees the request slot.
// 0x803789A0
static void __wpadInfoCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (p_wpd->getInfoCB) {
        p_wpd->getInfoCB(chan, result);
    }

    p_wpd->getInfoCB = NULL;
    p_wpd->getInfoBusy = FALSE;
}

// Queues a status request; the reply fills `info` (battery, extension, LEDs) and runs `cb`.
// 0x80378A00
s32 WPADGetInfoAsync(s32 chan, WPADInfo* info, WPADCallback cb) {
    BOOL handshakeFinished;
    s32 status;

    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3619);

    BOOL intrStatus = OSDisableInterrupts();

    handshakeFinished = p_wpd->handshakeFinished;
    status = p_wpd->status;
    u8 getInfoBusy = p_wpd->getInfoBusy;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        goto end;
    }

    if (!handshakeFinished || getInfoBusy) {
        status = WPAD_ERR_BUSY;
        goto end;
    }

    intrStatus = OSDisableInterrupts();

    p_wpd->getInfoBusy = TRUE;
    p_wpd->getInfoCB = cb;

    OSRestoreInterrupts(intrStatus);

    if (WPADiSendGetContStat(&p_wpd->stdCmdQueue, info, __wpadInfoCallback)) {
        status = WPAD_ERR_OK;
        goto end;
    }

    status = WPAD_ERR_BUSY;

    intrStatus = OSDisableInterrupts();

    p_wpd->getInfoBusy = FALSE;
    p_wpd->getInfoCB = NULL;

    OSRestoreInterrupts(intrStatus);

end:
    if (status != WPAD_ERR_OK && cb) {
        cb(chan, status);
    }

    return status;
}

// How the controller on a channel was paired (standard or simple sync), from WUD's device record.
s32 WPADGetSyncType(s32 chan, u8* type) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(type != NULL, 3684);
    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3685);

    BOOL intrStatus = OSDisableInterrupts();

    if (p_wpd->status == WPAD_ERR_NO_CONTROLLER || p_wpd->devType == WPAD_DEV_NONE || !p_wpd->handshakeFinished) {
        OSRestoreInterrupts(intrStatus);
        return WPAD_ERR_NO_CONTROLLER;
    }

    s8 syncType = _WUDGetSyncType(p_wpd->devHandle);

    OSRestoreInterrupts(intrStatus);

    if (syncType < 0) {
        return WPAD_ERR_NO_CONTROLLER;
    }

    *type = syncType;
    return WPAD_ERR_OK;
} // no copy in retail (dead-stripped)

// Starts or stops the rumble motor (the manager sends the rumble bit with the next report); ignored while rumble
// is disabled in the settings, except to stop it.
// 0x80378C20
void WPADControlMotor(s32 chan, u32 command) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3723);
    ASSERTLINE((WPAD_MOTOR_STOP == command) || (WPAD_MOTOR_RUMBLE == command), 3724);

    BOOL intrStatus = OSDisableInterrupts();

    s32 status = p_wpd->status;

    if (status == WPAD_ERR_NO_CONTROLLER) {
        OSRestoreInterrupts(intrStatus);
        return;
    }

    if (!_wpadRumbleFlag && (command != WPAD_MOTOR_STOP || p_wpd->motorRunning != TRUE)) {
        OSRestoreInterrupts(intrStatus);
        return;
    }

    if ((command == WPAD_MOTOR_STOP && p_wpd->motorRunning == FALSE)
        || (command == WPAD_MOTOR_RUMBLE && p_wpd->motorRunning == TRUE))
    {
        OSRestoreInterrupts(intrStatus);
        return;
    }

    p_wpd->motorRunning = command == WPAD_MOTOR_STOP ? FALSE : TRUE;
    p_wpd->motorBusy = TRUE;

    OSRestoreInterrupts(intrStatus);
}

// Enables or disables the rumble of all controllers.
// 0x80378CF0
void WPADEnableMotor(BOOL enabled) {
    BOOL intrStatus = OSDisableInterrupts();

    _wpadRumbleFlag = enabled;

    OSRestoreInterrupts(intrStatus);
}

// 0x80378D30
BOOL WPADIsMotorEnabled(void) {
    BOOL enabled;

    BOOL intrStatus = OSDisableInterrupts();

    enabled = _wpadRumbleFlag;

    OSRestoreInterrupts(intrStatus);

    return enabled;
}

// Queues the report that sets the player LEDs.
// 0x80378D70
s32 WPADControlLed(s32 chan, u8 ledFlags, WPADCallback cb) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL success;
    BOOL intrStatus;
    BOOL handshakeFinished;
    s32 status;

    status = WPAD_ERR_OK;

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3818);

    intrStatus = OSDisableInterrupts();

    status = p_wpd->status;
    handshakeFinished = p_wpd->handshakeFinished;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        goto end;
    }

    if (!handshakeFinished) {
        status = WPAD_ERR_BUSY;
        goto end;
    }

    success = WPADiSendSetPort(&p_wpd->stdCmdQueue, ledFlags, cb);

    status = success ? WPAD_CESUCCESS : WPAD_CEBUSY;

end:
    if (status != WPAD_ERR_OK && cb) {
        cb(chan, status);
    }

    return status;
}

// Writes the speaker volume and the rumble setting back to the system configuration.
// 0x80378F60
BOOL WPADSaveConfig(WPADSaveCallback cb) {
    BOOL success = TRUE;

    if (SCCheckStatus() != SC_STATUS_OK) {
        return FALSE;
    }

    BOOL intrStatus = OSDisableInterrupts();

    u8 speakerVol = _wpadSpeakerVol;
    u8 rumble = _wpadRumbleFlag ? TRUE : FALSE;

    OSRestoreInterrupts(intrStatus);

    success &= SCSetWpadSpeakerVolume(speakerVol);
    success &= SCSetWpadMotorMode(rumble);

    if (success) {
        SCFlushAsync(cb);
    } else if (cb) {
        cb(SC_STATUS_FATAL);
    }

    return success;
}

// Copies the newest sample of a channel (just the core status while it carries an error).
// 0x80379010
void WPADRead(s32 chan, WPADStatus* status) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3905);
    ASSERTLINE(status != NULL, 3906);

    BOOL intrStatus = OSDisableInterrupts();

    u8 rxBufIndex = p_wpd->rxBufIndex != 0 ? 0 : 1;
    WPADStatus* rxStatus = &p_wpd->rxBufs[rxBufIndex].base;
    u32 fmtSize = __wpadFmt2Size(p_wpd->dataFormat);

    if (rxStatus->err != WPAD_ERR_OK) {
        fmtSize = sizeof(WPADStatus);
    }

    memcpy(status, rxStatus, fmtSize);

    OSRestoreInterrupts(intrStatus);
}

// Installs a ring buffer of `length` samples (of the current data format's size) that every new sample is copied
// into; the samples start out flagged as missing.
// 0x803790B0
void WPADSetAutoSamplingBuf(s32 chan, void* buf, u32 length) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3944);
    ASSERTLINE((buf && length > 0) || (buf == NULL), 3945);

    BOOL intrStatus = OSDisableInterrupts();

    s8 defaultErr = p_wpd->status == WPAD_ERR_NO_CONTROLLER ? WPAD_CENODEV : WPAD_CEINVAL;
    u32 fmtSize = __wpadFmt2Size(p_wpd->dataFormat);

    int i;
    if (buf) {
        memset(buf, 0, fmtSize * length);

        for (i = 0; i < length; ++i) {
            ((WPADStatus*)((u32)buf + i * fmtSize))->err = defaultErr;
        }

        p_wpd->samplingBufIndex = -1;
        p_wpd->samplingBufLength = length;
    }

    p_wpd->samplingBuf = buf;

    OSRestoreInterrupts(intrStatus);
}

// Index of the newest sample in the auto-sampling buffer.
// 0x80379210
int WPADGetLatestIndexInBuf(s32 chan) {
    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 3982);

    BOOL intrStatus = OSDisableInterrupts();

    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];
    u32 index = p_wpd->samplingBufIndex;

    OSRestoreInterrupts(intrStatus);

    if (index == -1) {
        return 0;
    }

    return index;
}

// Drops impossible direction combinations from the newest sample (left with right, up with down, keeping left and
// up), on the Wii Remote and on the Classic Controller style extensions.
// 0x80379270
void WPADiExcludeButton(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    u8 rxBufIndex = p_wpd->rxBufIndex != 0 ? 0 : 1;
    void* rxBuf = &p_wpd->rxBufs[rxBufIndex];

    WPADStatus* status = rxBuf;

    if ((status->button & (WPAD_BUTTON_LEFT | WPAD_BUTTON_RIGHT)) == (WPAD_BUTTON_LEFT | WPAD_BUTTON_RIGHT)) {
        status->button &= ~WPAD_BUTTON_RIGHT;
    }

    if ((status->button & (WPAD_BUTTON_UP | WPAD_BUTTON_DOWN)) == (WPAD_BUTTON_UP | WPAD_BUTTON_DOWN)) {
        status->button &= ~WPAD_BUTTON_DOWN;
    }

    WPADCLStatus* clStatus;
    if (p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC
        || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD || p_wpd->dataFormat == WPAD_FMT_GUITAR
        || p_wpd->dataFormat == WPAD_FMT_DRUM || p_wpd->dataFormat == WPAD_FMT_TAIKO)
    {
        clStatus = rxBuf;

        if ((clStatus->clButton & (WPAD_CL_BUTTON_LEFT | WPAD_CL_BUTTON_RIGHT))
            == (WPAD_CL_BUTTON_LEFT | WPAD_CL_BUTTON_RIGHT))
        {
            clStatus->clButton &= ~WPAD_CL_BUTTON_RIGHT;
        }

        if ((clStatus->clButton & (WPAD_CL_BUTTON_UP | WPAD_CL_BUTTON_DOWN))
            == (WPAD_CL_BUTTON_UP | WPAD_CL_BUTTON_DOWN))
        {
            clStatus->clButton &= ~WPAD_CL_BUTTON_DOWN;
        }
    }

    // The train controller's buttons use the Classic Controller's layout.
    WPADTRStatus* trStatus;
    if (p_wpd->dataFormat == WPAD_FMT_TRAIN) {
        trStatus = rxBuf;

        if ((trStatus->trButton & (WPAD_CL_BUTTON_LEFT | WPAD_CL_BUTTON_RIGHT))
            == (WPAD_CL_BUTTON_LEFT | WPAD_CL_BUTTON_RIGHT))
        {
            trStatus->trButton &= ~WPAD_CL_BUTTON_RIGHT;
        }

        if ((trStatus->trButton & (WPAD_CL_BUTTON_UP | WPAD_CL_BUTTON_DOWN))
            == (WPAD_CL_BUTTON_UP | WPAD_CL_BUTTON_DOWN))
        {
            trStatus->trButton &= ~WPAD_CL_BUTTON_DOWN;
        }
    }

    OSRestoreInterrupts(intrStatus);
}

// Hands the newest sample to the application: copies it into the auto-sampling buffer, runs the sampling callback
// and counts it for the radio sensitivity.
// 0x80379390
void WPADiCopyOut(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    u32 fmtSize;
    u8 rxBufIndex = p_wpd->rxBufIndex != 0 ? 0 : 1;
    WPADStatus* status = &p_wpd->rxBufs[rxBufIndex].base;
    fmtSize = __wpadFmt2Size(p_wpd->dataFormat);

    WPADStatus* statusOut;
    if (p_wpd->samplingBuf) {
        ++p_wpd->samplingBufIndex;
        if (p_wpd->samplingBufIndex >= p_wpd->samplingBufLength) {
            p_wpd->samplingBufIndex = 0;
        }

        statusOut = (WPADStatus*)((u32)p_wpd->samplingBuf + p_wpd->samplingBufIndex * fmtSize);

        if (status->err != WPAD_ERR_OK) {
            fmtSize = sizeof(WPADStatus);
        }

        memcpy(statusOut, status, fmtSize);
    }

    if (p_wpd->samplingCallback) {
        p_wpd->samplingCallback(chan);
    }

    ++p_wpd->packetCnt;

    OSRestoreInterrupts(intrStatus);
}

// 0x80379490
BOOL WPADIsSpeakerEnabled(s32 chan) {
    BOOL enabled;

    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    enabled = p_wpd->info.speaker;

    OSRestoreInterrupts(intrStatus);

    return enabled;
}

// Switches the speaker on (with its configuration and the current volume) or off, mutes or unmutes it, or starts
// playback; the on and off sequences end with a status request that runs `cb`.
// 0x803794E0
s32 WPADControlSpeaker(s32 chan, u32 command, WPADCallback cb) {
    // Speaker configuration: format, sample rate, volume (filled in below) and two trailing bytes.
    u8 data[SPK_CONFIG_SIZE] = {0x00, 0x00, 0xD0, 0x07, 0x40, 0x0C, 0x0E};

    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    BOOL speakerEnabled = p_wpd->info.speaker;
    BOOL handshakeFinished;
    s32 status = p_wpd->status;
    handshakeFinished = p_wpd->handshakeFinished;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        goto end;
    }

    if (!handshakeFinished) {
        status = WPAD_ERR_BUSY;
        goto end;
    }

    if (command == WPAD_SPEAKER_OFF) {
        if (!speakerEnabled) {
            status = WPAD_ERR_OK;
            goto end;
        }

        intrStatus = OSDisableInterrupts();

        if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 5)) {
            WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, TRUE, NULL);
            WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x01, WM_REG_SPEAKER_01, NULL);
            WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x00, WM_REG_SPEAKER_09, NULL);
            WPADiSendEnableSpeaker(&p_wpd->stdCmdQueue, FALSE, NULL);
            WPADiSendGetContStat(&p_wpd->stdCmdQueue, NULL, cb);

            OSRestoreInterrupts(intrStatus);

            return WPAD_ERR_OK;
        }

        status = WPAD_ERR_BUSY;
        OSRestoreInterrupts(intrStatus);
    } else {
        switch (command) {
        case WPAD_SPEAKER_ON:
        case WPAD_SPEAKER_5:
            intrStatus = OSDisableInterrupts();

            if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 7)) {
                WPADiSendEnableSpeaker(&p_wpd->stdCmdQueue, TRUE, NULL);
                WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, TRUE, NULL);
                WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x01, WM_REG_SPEAKER_09, NULL);
                WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x80, WM_REG_SPEAKER_01, NULL);

                data[4] = _wpadSpeakerVol;
                WPADiSendWriteData(&p_wpd->stdCmdQueue, &data, sizeof data, WM_REG_SPEAKER_01, NULL);
                WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, FALSE, NULL);
                WPADiSendGetContStat(&p_wpd->stdCmdQueue, NULL, cb);

                OSRestoreInterrupts(intrStatus);

                return WPAD_ERR_OK;
            }

            status = WPAD_ERR_BUSY;

            OSRestoreInterrupts(intrStatus);

            break;

        case WPAD_SPEAKER_MUTE:
            if (!WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, TRUE, cb)) {
                status = WPAD_ERR_BUSY;
                goto end;
            }

            return WPAD_ERR_OK;

        case WPAD_SPEAKER_UNMUTE:
            if (!WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, FALSE, cb)) {
                status = WPAD_ERR_BUSY;
                goto end;
            }

            return WPAD_ERR_OK;

        case WPAD_SPEAKER_PLAY:
            if (!WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x01, WM_REG_SPEAKER_08, cb)) {
                status = WPAD_ERR_BUSY;
                goto end;
            }

            return WPAD_ERR_OK;
        }
    }

end:
    if (cb) {
        cb(chan, status);
    }

    return status;
}

// 0x8037AAE0
u8 WPADGetSpeakerVolume(void) {
    BOOL intrStatus = OSDisableInterrupts();

    u8 speakerVolume = _wpadSpeakerVol;

    OSRestoreInterrupts(intrStatus);

    return speakerVolume;
}

// Sets the speaker volume used by the next WPADControlSpeaker(WPAD_SPEAKER_ON).
// 0x8037AB20
void WPADSetSpeakerVolume(u8 volume) {
    BOOL intrStatus = OSDisableInterrupts();

    _wpadSpeakerVol = __wpadClampSpeakerVolume(volume);

    OSRestoreInterrupts(intrStatus);
}

// Whether audio data must wait: bad radio, full Bluetooth buffers, an extension being identified, a long command
// queue or an audio report still pending.
// 0x8037AB70
static BOOL __wpadIsBusyStream(s32 chan) {
    BOOL intrStatus;

    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    intrStatus = OSDisableInterrupts();

    u8 radioQuality = p_wpd->radioQuality;
    WPADDeviceType devType = p_wpd->devType;
    u8 bufferStatus = WUDGetBufferStatus();

    // The BTE buffer status is read but not tested in this drop.
    u16 btmBufferStatus;
    u8 audioFrames;

    s8 queueSize = __wpadGetQueueSize(&p_wpd->stdCmdQueue);

    __wpadGetBTEBufferStatus(chan);
    btmBufferStatus = __wpadGetBTMBufferStatus(chan);
    audioFrames = p_wpd->audioFrames;

    u8 linkNumber = _WUDGetLinkNumber();

    OSRestoreInterrupts(intrStatus);

    if (radioQuality != WPAD_RADIO_QUALITY_GOOD || btmBufferStatus > 3 || bufferStatus == 10
        || bufferStatus >= linkNumber * 2 + 2 || devType == WPAD_DEV_INITIALIZING || queueSize >= 21
        || audioFrames >= 1)
    {
        return TRUE;
    } else {
        return FALSE;
    }
}

// Whether WPADSendStreamData would accept audio data now.
// 0x8037ACB0
BOOL WPADCanSendStreamData(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    BOOL handshakeFinished;
    s32 status = p_wpd->status;
    handshakeFinished = p_wpd->handshakeFinished;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER || !handshakeFinished || __wpadIsBusyStream(chan)) {
        return FALSE;
    } else {
        return TRUE;
    }
}

// Queues one audio report of up to 20 bytes for the speaker.
// 0x8037AD40
s32 WPADSendStreamData(s32 chan, void* p_buf, u16 len) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(p_buf != NULL, 4420);
    ASSERTLINE(len >= 0 && len <= 20, 4421);

    BOOL intrStatus = OSDisableInterrupts();

    BOOL handshakeFinished;
    s32 status = p_wpd->status;
    handshakeFinished = p_wpd->handshakeFinished;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return WPAD_ERR_NO_CONTROLLER;
    }

    if (!handshakeFinished) {
        return WPAD_ERR_BUSY;
    }

    if (__wpadIsBusyStream(chan)) {
        return WPAD_ERR_BUSY;
    }

    if (!WPADiSendStreamData(&p_wpd->stdCmdQueue, p_buf, len)) {
        return WPAD_ERR_BUSY;
    }

    intrStatus = OSDisableInterrupts();

    ++p_wpd->audioFrames;

    OSRestoreInterrupts(intrStatus);

    return WPAD_ERR_OK;
}

// Sets the pointer sensor sensitivity (1 to 5) the next WPADControlDpd uses.
void WPADSetDpdSensitivity(u8 sensitivity) {
    ASSERTMSG(0 < sensitivity && sensitivity <= 5, "Sensitivity must be from 1 to 5.\n");

    BOOL intrStatus = OSDisableInterrupts();

    _wpadDpdSense = sensitivity;

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (dead-stripped)

// 0x8037AF50
u8 WPADGetDpdSensitivity(void) {
    BOOL intrStatus = OSDisableInterrupts();

    u8 dpdSensitivity = _wpadDpdSense;

    OSRestoreInterrupts(intrStatus);

    return dpdSensitivity;
}

// Writes the pointer sensor sensitivity back to the system configuration.
BOOL WPADSaveDpdSensitivity(WPADSaveCallback cb) {
    BOOL success = TRUE;

    if (SCCheckStatus() != SC_STATUS_OK) {
        return FALSE;
    }

    success = SCSetBtDpdSensibility(_wpadDpdSense);

    if (success) {
        SCFlushAsync(cb);
    } else {
        if (cb) {
            cb(SC_STATUS_FATAL);
        }
    }

    return success;
} // no copy in retail (dead-stripped)

// Switches the sensor bar on or off.
BOOL WPADSetSensorBarPower(BOOL enabled) {
    return __wpadSetSensorBarPower(enabled);
} // no copy in retail (dead-stripped)

// The calibrated corner points of the pointer sensor.
void WPADGetDpdCornerPoints(s32 chan, DPDObject* points) {
    // The control block is fetched before the channel is checked.
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE((0 <= chan) && (chan < WPAD_MAX_CONTROLLERS), 4536);
    ASSERTLINE(p_wpd->status != WPAD_ERR_NO_CONTROLLER, 4537);

    BOOL intrStatus = OSDisableInterrupts();

    memcpy(points, p_wpd->devConf.obj, sizeof *points * WPAD_DPD_MAX_OBJECTS);

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (dead-stripped)

// The pointer sensor mode in use (WPAD_DPD_DISABLE while the sensor is off).
u8 WPADGetDpdFormat(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    int format;

    if (p_wpd->info.dpd) {
        format = p_wpd->currentDpdCommand;
    } else {
        format = WPAD_DPD_DISABLE;
    }

    OSRestoreInterrupts(intrStatus);

    return format;
} // no copy in retail (dead-stripped)

// 0x8037AF90
BOOL WPADIsDpdEnabled(s32 chan) {
    BOOL enabled;

    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    enabled = p_wpd->info.dpd;

    OSRestoreInterrupts(intrStatus);

    return enabled;
}

// Command callback of the pointer sensor sequences: the requested mode is now in effect.
// 0x8037AFE0
static void __wpadDpdCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    p_wpd->currentDpdCommand = p_wpd->pendingDpdCommand;
    p_wpd->dpdBusy = FALSE;
    p_wpd->info.dpd = p_wpd->pendingDpdCommand == WPAD_DPD_DISABLE ? FALSE : TRUE;
}

// Switches the pointer sensor off, or on in a mode (basic, standard, extended) with the sensitivity setting's two
// configuration blocks.
// 0x8037B020
s32 WPADControlDpd(s32 chan, u32 command, WPADCallback cb) {
    static const u8 cfg1[WPAD_MAX_DPD_SENS][DPD_CONFIG1_SIZE] = {
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0x64, 0x00, 0xFE},
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0x96, 0x00, 0xB4},
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0xAA, 0x00, 0x64},
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0xC8, 0x00, 0x36},
        {0x07, 0x00, 0x00, 0x71, 0x01, 0x00, 0x72, 0x00, 0x20},
    };

    static const u8 cfg2[WPAD_MAX_DPD_SENS][DPD_CONFIG2_SIZE] = {
        {0xFD, 0x05},
        {0xB3, 0x04},
        {0x63, 0x03},
        {0x35, 0x03},
        {0x1F, 0x03},
    };

    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    BOOL dpdEnabled = p_wpd->info.dpd;
    BOOL handshakeFinished;

    u8 pendingCmd = p_wpd->pendingDpdCommand;
    s32 status = p_wpd->status;
    handshakeFinished = p_wpd->handshakeFinished;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        goto end;
    }

    if (!handshakeFinished) {
        status = WPAD_ERR_BUSY;
        goto end;
    }

    if (command == WPAD_DPD_DISABLE) {
        if (!dpdEnabled) {
            status = WPAD_ERR_OK;
            goto end;
        }

        intrStatus = OSDisableInterrupts();

        if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 3)) {
            p_wpd->pendingDpdCommand = command;

            WPADiSendEnableDPD(&p_wpd->stdCmdQueue, FALSE, NULL);
            WPADiSendDPDCSB(&p_wpd->stdCmdQueue, FALSE, __wpadDpdCallback);
            WPADiSendGetContStat(&p_wpd->stdCmdQueue, NULL, cb);

            OSRestoreInterrupts(intrStatus);

            return WPAD_ERR_OK;
        }

        status = WPAD_ERR_BUSY;

        OSRestoreInterrupts(intrStatus);
    } else {
        if (command == pendingCmd) {
            goto end;
        }

        intrStatus = OSDisableInterrupts();

        if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 8)) {
            p_wpd->pendingDpdCommand = command;
            p_wpd->dpdBusy = TRUE;

            WPADiSendEnableDPD(&p_wpd->stdCmdQueue, TRUE, NULL);
            WPADiSendDPDCSB(&p_wpd->stdCmdQueue, TRUE, NULL);
            WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x01, WM_REG_DPD_30, NULL);
            WPADiSendWriteData(&p_wpd->stdCmdQueue, cfg1[_wpadDpdSense - 1], sizeof cfg1[_wpadDpdSense - 1],
                               WM_REG_DPD_CONFIG_BLOCK_1, NULL);
            WPADiSendWriteData(&p_wpd->stdCmdQueue, cfg2[_wpadDpdSense - 1], sizeof cfg2[_wpadDpdSense - 1],
                               WM_REG_DPD_CONFIG_BLOCK_2, NULL);
            WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, command, WM_REG_DPD_DATA_FORMAT, NULL);
            WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x08, WM_REG_DPD_30, __wpadDpdCallback);
            WPADiSendGetContStat(&p_wpd->stdCmdQueue, NULL, cb);

            OSRestoreInterrupts(intrStatus);

            return WPAD_ERR_OK;
        }

        status = WPAD_ERR_BUSY;

        OSRestoreInterrupts(intrStatus);
    }

end:
    if (cb) {
        cb(chan, status);
    }

    return status;
}

// Writes one byte to extension register 0xFB (a gimmick of some extensions).
s32 WPADControlExtGimmick(s32 chan, s32 value, WPADCallback cb) {
    u8 data = value;

    return WPADWriteExtReg(chan, &data, sizeof data, WPAD_EXT_REG_EXTENSION, 0xFB, cb);
} // no copy in retail (dead-stripped)

// Sends a Balance Board command (enable, disable, or the 0x55 command) to extension register 0xF1.
// 0x8037C0A0
s32 WPADControlBLC(s32 chan, u8 command, WPADCallback cb) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(WUDIsLinkedWBC(), 4763);

    BOOL intrStatus = OSDisableInterrupts();

    s32 status = p_wpd->status;
    BOOL handshakeFinished = p_wpd->handshakeFinished;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        goto end;
    }

    if (!handshakeFinished || !WUDIsLinkedWBC()) {
        status = WPAD_ERR_BUSY;
        goto end;
    } else {
        u8 data[7];
        data[0] = data[1] = data[2] = 0xAA;
        data[3] = 0x55;
        data[4] = data[5] = data[6] = command;

        intrStatus = OSDisableInterrupts();

        switch (command) {
        case WPAD_BLC_ENABLE:
            if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 4)) {
                WPADWriteExtReg(chan, data, sizeof data, WPAD_EXT_REG_EXTENSION, 0xF1, NULL);
                WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, NULL);
                WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, NULL);
                WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, cb);

                OSRestoreInterrupts(intrStatus);

                return WPAD_ERR_OK;
            }

            status = WPAD_ERR_BUSY;
            break;

        case WPAD_BLC_CMD_55:
            status = WPADWriteExtReg(chan, data, sizeof data, WPAD_EXT_REG_EXTENSION, 0xF1, cb);

            if (status == WPAD_ERR_OK) {
                OSRestoreInterrupts(intrStatus);
                return WPAD_ERR_OK;
            }

            break;

        case WPAD_BLC_DISABLE:
            status = WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, cb);

            if (status == WPAD_ERR_OK) {
                OSRestoreInterrupts(intrStatus);
                return WPAD_ERR_OK;
            }

            break;

        default:
            status = WPAD_ERR_BUSY;
            break;
        }
    }

    OSRestoreInterrupts(intrStatus);

end:
    if (cb) {
        cb(chan, status);
    }

    return status;
}

// Writes one Balance Board register (0x20..0x23, 0xF1..0xF5).
s32 WPADSetBLReg(s32 chan, u8 data, u16 addr, WPADCallback cb) {
    ASSERTLINE((addr >= 0x20 && addr < 0x24) || (addr >= 0xF1 && addr < 0xF6), 4858);
    ASSERTLINE(WUDIsLinkedWBC(), 4859);

    if ((addr >= 0x20 && addr < 0x24) || (addr >= 0xF1 && addr < 0xF6)) {
        return WPADWriteExtReg(chan, &data, sizeof data, WPAD_EXT_REG_EXTENSION, addr, cb);
    } else {
        return WPAD_ERR_BUSY;
    }
} // no copy in retail (dead-stripped)

// Reads one Balance Board register.
s32 WPADGetBLReg(s32 chan, u8* data, u16 addr, WPADCallback cb) {
    ASSERTLINE((addr >= 0x20 && addr < 0x24) || (addr >= 0xF1 && addr < 0xF6), 4888);
    ASSERTLINE(WUDIsLinkedWBC(), 4889);

    if (((addr >= 0x20 && addr < 0x24) || (addr >= 0xF1 && addr < 0xF6)) && WUDIsLinkedWBC()) {
        return WPADReadExtReg(chan, data, sizeof *data, WPAD_EXT_REG_EXTENSION, addr, cb);
    } else {
        return WPAD_ERR_BUSY;
    }
} // no copy in retail (dead-stripped)

// Reads part of the Balance Board's calibration blocks.
s32 WPADGetBLCalibration(s32 chan, void* data, u16 addr, u16 len, WPADCallback cb) {
    ASSERTLINE((addr >= WPAD_BLCLB_BLK1_ADDR && addr + (len - 1) < WPAD_BLCLB_BLK3_ADDR + WPAD_BLCLB_BLK3_LEN)
                   || (addr >= WPAD_BLCLB_BLK4_ADDR && addr + (len - 1) < WPAD_BLCLB_BLK5_ADDR + WPAD_BLCLB_BLK5_LEN),
               4920);
    ASSERTLINE(WUDIsLinkedWBC(), 4921);

    if (((addr >= WPAD_BLCLB_BLK1_ADDR && addr + (len - 1) < WPAD_BLCLB_BLK3_ADDR + WPAD_BLCLB_BLK3_LEN)
         || (addr >= WPAD_BLCLB_BLK4_ADDR && addr + (len - 1) < WPAD_BLCLB_BLK5_ADDR + WPAD_BLCLB_BLK5_LEN))
        && WUDIsLinkedWBC())
    {
        return WPADReadExtReg(chan, data, len, WPAD_EXT_REG_EXTENSION, addr, cb);
    } else {
        return WPAD_ERR_BUSY;
    }
} // no copy in retail (dead-stripped)

// Hands WUD the Balance Board work area.
void WPADRegisterBLCWorkarea(void* workArea) {
    WUDRegisterWbcBuf(workArea);
} // no copy in retail (dead-stripped)

// Command callback of WPADSetVSMLEDDrivePWMDuty: the written duty is now in effect.
static void VsmPwmCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    WPADCallback cb = p_wpd->vsmCallback;
    p_wpd->vsmCallback = NULL;

    p_wpd->currPwmDuty = result == WPAD_ERR_OK ? p_wpd->pendingPwmDuty : p_wpd->currPwmDuty;

    OSRestoreInterrupts(intrStatus);

    if (cb) {
        cb(chan, result);
    }
} // no copy in retail (dead-stripped)

// The Vitality Sensor's LED drive duty and its potentiometer and input source registers (0xF1..0xF4).
s32 WPADSetVSMLEDDrivePWMDuty(s32 chan, u8 duty, WPADCallback cb) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    p_wpd->pendingPwmDuty = duty;
    p_wpd->vsmCallback = cb;

    OSRestoreInterrupts(intrStatus);

    return WPADWriteExtReg(chan, &duty, sizeof duty, WPAD_EXT_REG_EXTENSION, 0xF1, VsmPwmCallback);
} // no copy in retail (dead-stripped)

s32 WPADGetVSMLEDDrivePWMDuty(s32 chan, u8* duty, WPADCallback cb) {
    return WPADReadExtReg(chan, duty, sizeof *duty, WPAD_EXT_REG_EXTENSION, 0xF1, cb);
} // no copy in retail (dead-stripped)

s32 WPADSetVSMPOT1State(s32 chan, u8 state, WPADCallback cb) {
    return WPADWriteExtReg(chan, &state, sizeof state, WPAD_EXT_REG_EXTENSION, 0xF2, cb);
} // no copy in retail (dead-stripped)

s32 WPADGetVSMPOT1State(s32 chan, u8* state, WPADCallback cb) {
    return WPADReadExtReg(chan, state, sizeof *state, WPAD_EXT_REG_EXTENSION, 0xF2, cb);
} // no copy in retail (dead-stripped)

s32 WPADSetVSMPOT2State(s32 chan, u8 state, WPADCallback cb) {
    return WPADWriteExtReg(chan, &state, sizeof state, WPAD_EXT_REG_EXTENSION, 0xF3, cb);
} // no copy in retail (dead-stripped)

s32 WPADGetVSMPOT2State(s32 chan, u8* state, WPADCallback cb) {
    return WPADReadExtReg(chan, state, sizeof *state, WPAD_EXT_REG_EXTENSION, 0xF3, cb);
} // no copy in retail (dead-stripped)

s32 WPADSetVSMInputSource(s32 chan, u8 source, WPADCallback cb) {
    return WPADWriteExtReg(chan, &source, sizeof source, WPAD_EXT_REG_EXTENSION, 0xF4, cb);
} // no copy in retail (dead-stripped)

s32 WPADGetVSMInputSource(s32 chan, u8* source, WPADCallback cb) {
    return WPADReadExtReg(chan, source, sizeof *source, WPAD_EXT_REG_EXTENSION, 0xF4, cb);
} // no copy in retail (dead-stripped)

// Reads part of the Vitality Sensor's calibration block.
s32 WPADGetVSMCalibration(s32 chan, void* data, u16 addr, u16 len, WPADCallback cb) {
    ASSERTLINE(addr >= WPAD_VSMCLB_ADDR1 && addr + (len - 1) < WPAD_VSMCLB_ADDR1 + WPAD_VSMCLB_LEN, 5151);

    if (addr >= WPAD_VSMCLB_ADDR1 && addr + (len - 1) < WPAD_VSMCLB_ADDR1 + WPAD_VSMCLB_LEN) {
        return WPADReadExtReg(chan, data, len, WPAD_EXT_REG_EXTENSION, addr, cb);
    } else {
        return WPAD_ERR_BUSY;
    }
} // no copy in retail (dead-stripped)

// The Motion Plus mode of a channel (its device mode while a Motion Plus is active, else 0).
// 0x8037C2D0
u8 WPADiGetMplsStatus(s32 chan) {
    u8 status = 0;

    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    if (p_wpd->devType == WPAD_DEV_MOTION_PLUS || p_wpd->devType == WPAD_DEV_MPLS_PT_FS
        || p_wpd->devType == WPAD_DEV_MPLS_PT_CLASSIC || p_wpd->devType == WPAD_DEV_MPLS_PT_FUTURE)
    {
        status = p_wpd->devMode;
    }

    OSRestoreInterrupts(intrStatus);

    return status;
}

// Obsolete in this drop.
u8 WPADGetMplsStatus(s32 chan) {
    OSReport("WPADGetMplsStatus is obsolete.\n");

    return 0;
} // no copy in retail (dead-stripped)

// Result of queueing one step of the Motion Plus sequence.
#define MPLS_SEND_STATUS(x) (!(x) ? WPAD_CEBUSY : WPAD_CESUCCESS)

// Command callback of the Motion Plus mode change: one step of the state machine that reads the Motion Plus and
// extension mode registers, writes the requested mode and waits for the extension to reappear.
// 0x8037C340
static void __wpadMplsCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    s32 status = result;
    WPADCallback controlMplsCB;
    u32 addr;

    switch (p_wpd->mplsCBState) {
    case WPAD_STATE_MPLS_CB_1:
        if (result == WPAD_ERR_OK) {
            if (p_wpd->mplsCBReadBuf[1] != WPAD_DEV_MOTION_PLUS && p_wpd->mplsCBReadBuf[1] != WPAD_DEV_MPLS_PT_FS
                && p_wpd->mplsCBReadBuf[1] != WPAD_DEV_MPLS_PT_CLASSIC
                && p_wpd->mplsCBReadBuf[1] != WPAD_DEV_MPLS_PT_FUTURE)
            {
                --p_wpd->mplsCBCounter;
                if (!p_wpd->mplsCBCounter) {
                    status = WPAD_ERR_TRANSFER;
                } else {
                    if (p_wpd->mplsCBCounter > 1) {
                        p_wpd->mplsCBReadAddress = WM_REG_MPLS_DEV_MODE;
                    } else {
                        p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                    }

                    status = MPLS_SEND_STATUS(WPADiSendReadData(&p_wpd->stdCmdQueue, &p_wpd->mplsCBReadBuf, 2,
                                                                p_wpd->mplsCBReadAddress, __wpadMplsCallback));
                }
            } else {
                addr = (p_wpd->mplsCBReadAddress & ~0xFF) | 0xF0;
                if (addr == WM_REG_MPLS_F0) {
                    p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_WRITE_PENDING_MPLS_DEV_MODE;
                    status = MPLS_SEND_STATUS(
                        WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x55, addr, __wpadMplsCallback));
                } else if (p_wpd->mplsCBReadBuf[0] == p_wpd->pendingMplsCommand) {
                    p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_START;
                } else if (--p_wpd->mplsCBCounter) {
                    p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                    status = MPLS_SEND_STATUS(WPADiSendReadData(&p_wpd->stdCmdQueue, &p_wpd->mplsCBReadBuf, 2,
                                                                p_wpd->mplsCBReadAddress, __wpadMplsCallback));
                } else {
                    p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_GET_EXTENSION_ID;
                    status = MPLS_SEND_STATUS(WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x00,
                                                                    WM_REG_EXTENSION_DEV_MODE, __wpadMplsCallback));
                }
            }
        } else if (result == WPAD_ERR_TRANSFER) {
            if (p_wpd->mplsCBCounter) {
                if (--p_wpd->mplsCBCounter > 1) {
                    p_wpd->mplsCBReadAddress = WM_REG_MPLS_DEV_MODE;
                } else {
                    p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                }

                status = MPLS_SEND_STATUS(WPADiSendReadData(&p_wpd->stdCmdQueue, &p_wpd->mplsCBReadBuf, 2,
                                                            p_wpd->mplsCBReadAddress, __wpadMplsCallback));
            }
        }
        break;

    case WPAD_STATE_MPLS_CB_CLEAR_DEV_MODE:
        if (result == WPAD_ERR_OK) {
            if (p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MOTION_PLUS || p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MPLS_PT_FS
                || p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MPLS_PT_CLASSIC
                || p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MPLS_PT_FUTURE)
            {
                p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_DONE;

                status = MPLS_SEND_STATUS(WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x00, WM_REG_EXTENSION_DEV_MODE,
                                                                __wpadMplsCallback));
            } else {
                status = WPAD_ERR_TRANSFER;
            }
        }

        break;

    case WPAD_STATE_MPLS_CB_WRITE_PENDING_MPLS_DEV_MODE:
        if (result == WPAD_ERR_OK) {
            p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_INIT_MPLS_EXT;

            status = MPLS_SEND_STATUS(WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, p_wpd->pendingMplsCommand,
                                                            WM_REG_MPLS_DEV_MODE, __wpadMplsCallback));
        }

        break;

    case WPAD_STATE_MPLS_CB_INIT_MPLS_EXT:
        if (result == WPAD_ERR_OK) {
            p_wpd->isInitingMpls = TRUE;
            p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_START;
        }

        break;

    case WPAD_STATE_MPLS_CB_5:
        if (result == WPAD_ERR_OK) {
            if (p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MOTION_PLUS || p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MPLS_PT_FS
                || p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MPLS_PT_CLASSIC
                || p_wpd->mplsCBReadBuf[1] == WPAD_DEV_MPLS_PT_FUTURE)
            {
                p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_RESET;

                status = MPLS_SEND_STATUS(
                    WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x00, WM_REG_EXTENSION_F2, __wpadMplsCallback));
            } else {
                status = WPAD_ERR_TRANSFER;
            }
        }

        break;

    case WPAD_STATE_MPLS_CB_GET_EXTENSION_ID:
        if (result == WPAD_ERR_OK) {
            p_wpd->mplsCBCounter = 4;
            p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_1;

            status = MPLS_SEND_STATUS(WPADiSendReadData(&p_wpd->stdCmdQueue, &p_wpd->mplsCBReadBuf, 1,
                                                        WM_REG_MPLS_ID_BYTE, __wpadMplsCallback));
        }

        break;

    case WPAD_STATE_MPLS_CB_DONE:
        status = WPAD_ERR_OK;
        // fall through

    case WPAD_STATE_MPLS_CB_RESET:
        p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_START;
        break;
    }

    if (p_wpd->mplsCBState == WPAD_STATE_MPLS_CB_START || status != WPAD_ERR_OK) {
        controlMplsCB = p_wpd->controlMplsCB;
        p_wpd->controlMplsBusy = FALSE;
        p_wpd->controlMplsCB = NULL;

        if (controlMplsCB) {
            controlMplsCB(chan, status);
        }
    }
}

// Switches the Motion Plus on (alone or passing the Nunchuk or Classic Controller through) or off; refused while a
// change is in progress or after a failed certificate check.
// 0x8037D4B0
s32 WPADiControlMpls(s32 chan, u8 command, WPADCallback cb) {
    BOOL intrStatus;
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    intrStatus = OSDisableInterrupts();

    BOOL handshakeFinished;
    WPADDeviceType devType = p_wpd->devType;
    u8 devMode = p_wpd->devMode;
    s32 status = p_wpd->status;
    handshakeFinished = p_wpd->handshakeFinished;
    u8 controlMplsCBRegistered = p_wpd->controlMplsCB ? TRUE : p_wpd->controlMplsBusy;

    if (status == WPAD_ERR_NO_CONTROLLER) {
        goto end;
    }

    if (!handshakeFinished || controlMplsCBRegistered) {
        status = WPAD_ERR_BUSY;
        goto end;
    }

    if (p_wpd->certValidityStatus < 0) {
        status = WPAD_ERR_INVALID;
        goto end;
    }

    if (command == devMode) {
        status = WPAD_ERR_OK;
        goto end;
    }

    if (((devType == WPAD_DEV_MOTION_PLUS || devType == WPAD_DEV_MPLS_PT_FS || devType == WPAD_DEV_MPLS_PT_CLASSIC
          || devType == WPAD_DEV_MPLS_PT_FUTURE)
         && (command == WPAD_MPLS_DISABLE || command == WPAD_MPLS_CMD_80))
        || ((devType != WPAD_DEV_MOTION_PLUS && devType != WPAD_DEV_MPLS_PT_FS && devType != WPAD_DEV_MPLS_PT_CLASSIC
             && devType != WPAD_DEV_MPLS_PT_FUTURE)
            && (command == WPAD_MPLS_MAIN || command == WPAD_MPLS_FS || command == WPAD_MPLS_CLASSIC)))
    {
        if (command == WPAD_MPLS_CMD_80 && p_wpd->mplsUptimeMs < 200) {
            status = WPAD_ERR_BUSY;
            goto end;
        }

        p_wpd->pendingMplsCommand = command;
        p_wpd->mplsCBCounter = 4;
        status = WPAD_ERR_OK;

        switch (command) {
        case WPAD_MPLS_DISABLE:
            p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_CLEAR_DEV_MODE;
            p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
            break;

        case WPAD_MPLS_CMD_80:
            p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_5;
            p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
            break;

        default:
            p_wpd->mplsCBState = WPAD_STATE_MPLS_CB_1;
            p_wpd->mplsCBReadAddress = WM_REG_MPLS_DEV_MODE;
            break;
        }

        if (!WPADiSendReadData(&p_wpd->stdCmdQueue, &p_wpd->mplsCBReadBuf, sizeof p_wpd->mplsCBReadBuf,
                               p_wpd->mplsCBReadAddress, __wpadMplsCallback))
        {
            status = WPAD_ERR_BUSY;
            goto end;
        }

        p_wpd->controlMplsBusy = TRUE;
        p_wpd->controlMplsCB = cb;

        OSRestoreInterrupts(intrStatus);

        return WPAD_ERR_OK;
    } else {
        status = WPAD_ERR_INVALID;
    }

end:
    OSRestoreInterrupts(intrStatus);

    if (cb) {
        cb(chan, status);
    }

    return status;
}

// Obsolete in this drop: always refuses.
s32 WPADControlMpls(s32 chan, u8 status, WPADCallback cb) {
    OSReport("WPADControlMpls is obsolete.\n");

    if (cb) {
        cb(chan, WPAD_ERR_INVALID);
    }

    return WPAD_ERR_INVALID;
} // no copy in retail (dead-stripped)

// Copies the Motion Plus calibration of both ranges.
// 0x8037D820
void WPADiGetMplsCalibration(s32 chan, WPADMplsCalibration* high, WPADMplsCalibration* low) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(high != NULL && low != NULL, 5516);

    BOOL intrStatus = OSDisableInterrupts();

    if (high != NULL && low != NULL) {
        *high = p_wpd->extConf.mpls.high;
        *low = p_wpd->extConf.mpls.low;
    }

    OSRestoreInterrupts(intrStatus);
}

// Obsolete in this drop.
void WPADGetMplsCalibration(s32 chan, WPADMplsCalibration* high, WPADMplsCalibration* low) {
    OSReport("WPADGetMplsCalibration is obsolete.\n");
} // no copy in retail (dead-stripped)

// Takes a sample at rest as the new low-range zero point and moves the high-range zero point by the same amount,
// scaled between the ranges.
void WPADiSetMplsCalibration(s32 chan, WPADMPStatus* status) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    ASSERTLINE(status != NULL, 5550);

    BOOL intrStatus = OSDisableInterrupts();

    WPADMplsCalibration calib;
    f32 scale;
    if (status != NULL) {
        calib = p_wpd->extConf.mpls.low;

        p_wpd->extConf.mpls.low.pitchZero = status->pitch;
        p_wpd->extConf.mpls.low.yawZero = status->yaw;
        p_wpd->extConf.mpls.low.rollZero = status->roll;

        calib.pitchZero -= p_wpd->extConf.mpls.low.pitchZero;
        calib.yawZero -= p_wpd->extConf.mpls.low.yawZero;
        calib.rollZero -= p_wpd->extConf.mpls.low.rollZero;

        scale = (f32)p_wpd->extConf.mpls.low.degrees / (f32)p_wpd->extConf.mpls.high.degrees;

        p_wpd->extConf.mpls.high.pitchZero +=
            calib.pitchZero * p_wpd->extConf.mpls.high.pitchScale * scale / p_wpd->extConf.mpls.low.pitchScale;
        p_wpd->extConf.mpls.high.yawZero +=
            calib.yawZero * p_wpd->extConf.mpls.high.yawScale * scale / p_wpd->extConf.mpls.low.yawScale;
        p_wpd->extConf.mpls.high.rollZero +=
            calib.rollZero * p_wpd->extConf.mpls.high.rollScale * scale / p_wpd->extConf.mpls.low.rollScale;
    }

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (dead-stripped)

// Obsolete in this drop.
void WPADSetMplsCalibration(s32 chan, WPADStatus* status) {
    OSReport("WPADSetMplsCalibration is obsolete.\n");
} // no copy in retail (dead-stripped)

// The command builders: each fills one output report and queues it.

// Queues a rumble report with the rumble bit clear (the send path sets the bit from the motor state).
BOOL WPADiSendSetVibrator(WPADCmdQueue* cmdQueue) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_SET_RUMBLE;
    cmdBlk.length = RPT10_SIZE;
    cmdBlk.data[RPT10_RUMBLE] = 0;
    cmdBlk.callback = NULL;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped)

// Queues the player LED report (`port`: one bit per LED).
BOOL WPADiSendSetPort(WPADCmdQueue* cmdQueue, u8 port, WPADCallback cb) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_SET_PORT;
    cmdBlk.length = RPT11_SIZE;
    cmdBlk.data[RPT11_LED] = port << 4;
    cmdBlk.callback = cb;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped or inlined)

// Queues the data reporting mode report: the input report id of the data format, sent continuously unless the
// channel saves power.
// 0x8037D900
BOOL WPADiSendSetReportType(WPADCmdQueue* cmdQueue, s32 format, BOOL savePower, WPADCallback cb) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_SET_DATA_REPORT_MODE;
    cmdBlk.length = RPT12_SIZE;
    cmdBlk.data[RPT12_CONT_REPORT] = savePower ? 0 : 4;
    cmdBlk.callback = cb;

    switch (format) {
    case WPAD_FMT_CORE_BTN:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN;
        break;

    case WPAD_FMT_CORE_BTN_ACC:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC;
        break;

    case WPAD_FMT_CORE_BTN_ACC_DPD:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD12;
        break;

    case WPAD_FMT_FS_BTN:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_EXT8;
        break;

    case WPAD_FMT_FS_BTN_ACC:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_EXT16;
        break;

    case WPAD_FMT_FS_BTN_ACC_DPD:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;

    case WPAD_FMT_CLASSIC_BTN:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_EXT8;
        break;

    case WPAD_FMT_CLASSIC_BTN_ACC:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_EXT16;
        break;

    case WPAD_FMT_CLASSIC_BTN_ACC_DPD:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;

    case WPAD_FMT_BTN_ACC_DPD_EXTENDED:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD18_1;
        break;

    case WPAD_FMT_TRAIN:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_EXT8;
        break;

    case WPAD_FMT_GUITAR:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;

    case WPAD_FMT_DRUM:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;

    case WPAD_FMT_TURNTABLE:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;

    case WPAD_FMT_BULK:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_EXT16;
        break;

    case WPAD_FMT_BALANCE_CHECKER:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_EXT19;
        break;

    case WPAD_FMT_VSM:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_EXT16;
        break;

    case WPAD_FMT_TAIKO:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;

    case WPAD_FMT_MOTION_PLUS:
        cmdBlk.data[RPT12_DATA_REPORT_MODE] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    }

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
}

// Queues the pointer sensor enable report.
BOOL WPADiSendEnableDPD(WPADCmdQueue* cmdQueue, BOOL enabled, WPADCallback cb) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_ENABLE_DPD;
    cmdBlk.length = RPT13_SIZE;
    cmdBlk.data[RPT13_DPD_ENABLE] = enabled ? 4 : 0;
    cmdBlk.callback = cb;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped or inlined)

// Queues the speaker enable report.
BOOL WPADiSendEnableSpeaker(WPADCmdQueue* cmdQueue, BOOL enabled, WPADCallback cb) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_ENABLE_SPEAKER;
    cmdBlk.length = RPT14_SIZE;
    cmdBlk.data[RPT14_SPEAKER_ENABLE] = enabled ? 4 : 0;
    cmdBlk.callback = cb;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped or inlined)

// Queues a status request; the status report is stored in `infoOut` when it is not NULL.
BOOL WPADiSendGetContStat(WPADCmdQueue* cmdQueue, WPADInfo* infoOut, WPADCallback cb) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_REQUEST_STATUS;
    cmdBlk.length = RPT15_SIZE;
    cmdBlk.data[0] = 0;
    cmdBlk.callback = cb;
    cmdBlk.info = infoOut;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped or inlined)

// Queues a write of one byte to controller memory or an extension register.
// 0x8037DB90
BOOL WPADiSendWriteDataCmd(WPADCmdQueue* cmdQueue, u8 cmd, u32 address, WPADCallback cb) {
    return WPADiSendWriteData(cmdQueue, &cmd, sizeof cmd, address, cb);
}

// Queues a write of up to 16 bytes to controller memory or an extension register.
// 0x8037DD50
BOOL WPADiSendWriteData(WPADCmdQueue* cmdQueue, const void* p_buf, u16 len, u32 address, WPADCallback cb) {
    BOOL success;
    u8 packedLen = len & 0x1F;

    ASSERTLINE(len > 0 && len <= 16, 5721);
    ASSERTLINE(p_buf != NULL, 5722);

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_WRITE_DATA;
    cmdBlk.length = RPT16_SIZE;
    cmdBlk.callback = cb;
    memcpy(&cmdBlk.data[RPT16_DATA_DST_ADDRESS], &address, sizeof address);
    memcpy(&cmdBlk.data[RPT16_DATA_LENGTH], &packedLen, sizeof packedLen);
    memcpy(&cmdBlk.data[RPT16_DATA], p_buf, len);

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
}

// Queues a read of `len` bytes from controller memory or an extension register into `p_buf`.
// 0x8037DF10
BOOL WPADiSendReadData(WPADCmdQueue* cmdQueue, void* p_buf, u16 len, u32 address, WPADCallback cb) {
    BOOL success;

    ASSERTLINE(p_buf != NULL, 5740);

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_READ_DATA;
    cmdBlk.length = RPT17_SIZE;
    cmdBlk.callback = cb;
    memcpy(&cmdBlk.data[RPT17_DATA_SRC_ADDRESS], &address, sizeof address);
    memcpy(&cmdBlk.data[RPT17_DATA_LENGTH], &len, sizeof len);
    cmdBlk.readBuf = p_buf;
    cmdBlk.readLength = len;
    cmdBlk.readAddress = address;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
}

// Queues one audio report.
BOOL WPADiSendStreamData(WPADCmdQueue* cmdQueue, const void* p_buf, u16 len) {
    BOOL success;
    u8 packedLen = len << 3;

    ASSERTLINE(len > 0 && len <= 20, 5764);

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_SEND_SPEAKER_DATA;
    cmdBlk.length = RPT18_SIZE;
    cmdBlk.data[RPT18_DATA_LENGTH] = packedLen;
    cmdBlk.callback = NULL;
    memcpy(&cmdBlk.data[RPT18_DATA], p_buf, len);

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped or inlined)

// Queues the speaker mute report.
BOOL WPADiSendMuteSpeaker(WPADCmdQueue* cmdQueue, BOOL muted, WPADCallback cb) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_MUTE_SPEAKER;
    cmdBlk.length = RPT19_SIZE;
    cmdBlk.data[RPT19_SPEAKER_MUTE] = muted ? 4 : 0;
    cmdBlk.callback = cb;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped or inlined)

// Queues the pointer sensor clock (CSB) report.
BOOL WPADiSendDPDCSB(WPADCmdQueue* cmdQueue, BOOL enabled, WPADCallback cb) {
    BOOL success;

    WPADCommand cmdBlk;
    cmdBlk.reportId = RPTID_SEND_DPD_CSB;
    cmdBlk.length = RPT1A_SIZE;
    cmdBlk.data[RPT1A_DPD_CSB] = enabled ? 4 : 0;
    cmdBlk.callback = cb;

    success = __wpadPushCommand(cmdQueue, cmdBlk);
    return success;
} // no copy in retail (dead-stripped or inlined)

// Whether `num` more commands fit into the queue (one slot always stays free).
// 0x8037E0C0
BOOL WPADiIsAvailableCmdQueue(WPADCmdQueue* cmdQueue, s8 num) {
    s8 queueSize = __wpadGetQueueSize(cmdQueue);

    if ((u32)(queueSize + num) <= cmdQueue->capacity - 1) {
        return TRUE;
    } else {
        return FALSE;
    }
}

// Number of commands waiting in a queue.
static s8 __wpadGetQueueSize(WPADCmdQueue* cmdQueue) {
    BOOL intrStatus = OSDisableInterrupts();

    s8 queueRemaining = cmdQueue->tail - cmdQueue->head;

    if (queueRemaining < 0) {
        queueRemaining += cmdQueue->capacity;
    }

    OSRestoreInterrupts(intrStatus);

    return queueRemaining;
} // no copy in retail (inlined)

// Empties a queue.
// 0x8037E150
void WPADiClearQueue(WPADCmdQueue* cmdQueue) {
    BOOL intrStatus = OSDisableInterrupts();

    cmdQueue->head = 0;
    cmdQueue->tail = 0;
    memset(cmdQueue->commands, 0, sizeof *cmdQueue->commands * cmdQueue->capacity);

    OSRestoreInterrupts(intrStatus);
}

// Appends a command to a queue; FALSE when the queue is full.
static BOOL __wpadPushCommand(WPADCmdQueue* cmdQueue, WPADCommand cmdBlk) {
    BOOL intrStatus = OSDisableInterrupts();

    if (cmdQueue->capacity - 1 == (u32)__wpadGetQueueSize(cmdQueue)) {
        OSRestoreInterrupts(intrStatus);

        return FALSE;
    }

    // The slot is cleared before the command is copied over it.
    memset(&cmdQueue->commands[cmdQueue->tail], 0, sizeof cmdQueue->commands[cmdQueue->tail]);

    memcpy(&cmdQueue->commands[cmdQueue->tail], &cmdBlk, sizeof cmdQueue->commands[cmdQueue->tail]);

    cmdQueue->tail = (u32)cmdQueue->tail == cmdQueue->capacity - 1 ? 0 : cmdQueue->tail + 1;

    OSRestoreInterrupts(intrStatus);

    return TRUE;
} // no copy in retail (inlined)

// Copies the oldest command of a queue; FALSE when the queue is empty.
static BOOL __wpadGetCommand(WPADCmdQueue* cmdQueue, WPADCommand* cmdBlkOut) {
    if (__wpadGetQueueSize(cmdQueue) == 0) {
        return FALSE;
    }

    BOOL intrStatus = OSDisableInterrupts();

    memcpy(cmdBlkOut, &cmdQueue->commands[cmdQueue->head], sizeof *cmdBlkOut);

    OSRestoreInterrupts(intrStatus);

    return TRUE;
} // no copy in retail (inlined)

// Drops the oldest command of a queue.
static BOOL __wpadPopCommand(WPADCmdQueue* cmdQueue) {
    BOOL intrStatus = OSDisableInterrupts();

    if (__wpadGetQueueSize(cmdQueue) == 0) {
        OSRestoreInterrupts(intrStatus);
        return FALSE;
    }

    memset(&cmdQueue->commands[cmdQueue->head], 0, sizeof cmdQueue->commands[cmdQueue->head]);

    cmdQueue->head = (u32)cmdQueue->head == cmdQueue->capacity - 1 ? 0 : cmdQueue->head + 1;

    OSRestoreInterrupts(intrStatus);

    return TRUE;
} // no copy in retail (inlined)

// Switches the sensor bar's power through the Hollywood GPIO output register; returns the previous state.
static BOOL __wpadSetSensorBarPower(BOOL enabled) {
    u32 reg;
    BOOL intrStatus = OSDisableInterrupts();

    reg = __ACRRestrictedRegs[ACR_GPIO_OUT];

    u32 newStatus;
    if (enabled) {
        newStatus = reg | ACR_GPIO_SENSOR_BAR;
    } else {
        newStatus = reg & ~ACR_GPIO_SENSOR_BAR;
    }

    __ACRRestrictedRegs[ACR_GPIO_OUT] = newStatus;
    BOOL oldStatus = reg & ACR_GPIO_SENSOR_BAR ? TRUE : FALSE;

    OSRestoreInterrupts(intrStatus);

    return oldStatus;
} // no copy in retail (inlined)

// Keeps the screen saver from starting while the controllers are in use.
static void __wpadSetScreenSaverFlag(BOOL disabled) {
    if (disabled) {
        __VIResetRFIdle();
    }
} // no copy in retail (inlined)

// The pointer sensor sensitivity setting, clamped to 1..5.
static u8 __wpadGetDpdSensitivity(void) {
    u8 dpdSens = SCGetBtDpdSensibility();

    if (dpdSens < WPAD_MIN_DPD_SENS) {
        dpdSens = WPAD_MIN_DPD_SENS;
    }

    if (dpdSens > WPAD_MAX_DPD_SENS) {
        dpdSens = WPAD_MAX_DPD_SENS;
    }

    return dpdSens;
} // no copy in retail (inlined)

// The sensor bar position setting.
static u8 __wpadGetSensorBarPosition(void) {
    return SCGetWpadSensorBarPosition() == SC_SENSOR_BAR_TOP ? SC_SENSOR_BAR_TOP : SC_SENSOR_BAR_BOTTOM;
} // no copy in retail (inlined)

// The rumble setting: TRUE when rumble is on.
static u32 __wpadGetMotorMode(void) {
    return !!(SCGetWpadMotorMode() == 1);
} // no copy in retail (inlined)

// Clamps a speaker volume to 0..127.
static u8 __wpadClampSpeakerVolume(u8 volume) {
    u8 clampedVol = volume;

    if (volume <= 0) {
        clampedVol = 0;
    }

    if (volume >= WPAD_MAX_SPEAKER_VOLUME) {
        clampedVol = WPAD_MAX_SPEAKER_VOLUME;
    }

    return clampedVol;
} // no copy in retail (inlined)

// The speaker volume setting, clamped.
static u8 __wpadGetSpeakerVolume(void) {
    u8 volume = SCGetWpadSpeakerVolume();
    volume = __wpadClampSpeakerVolume(volume);
    return volume;
} // no copy in retail (inlined)

// Bytes queued in the Bluetooth stack for the channel's device.
static u16 __wpadGetBTEBufferStatus(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    s32 status = p_wpd->status;
    s8 dev_handle = p_wpd->devHandle;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return 0;
    }

    return _WUDGetQueuedSize(dev_handle);
} // no copy in retail (inlined)

// Packets sent to the channel's device and not yet acknowledged.
static u16 __wpadGetBTMBufferStatus(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    s32 status = p_wpd->status;
    s8 dev_handle = p_wpd->devHandle;

    OSRestoreInterrupts(intrStatus);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return 0;
    }

    return _WUDGetNotAckedSize(dev_handle);
} // no copy in retail (inlined)

// Asks for a new calibration: the parser recalibrates the extension's rest positions from the next sample.
void WPADRecalibrate(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    p_wpd->calibrated = FALSE;
    p_wpd->recalibrateCount = 0;

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (dead-stripped or inlined)

// Dummy extensions exist only in the debug library; the release library refuses them.
BOOL WPADAttachDummyExtension(s32 chan, WPADDeviceType devType) {
    return FALSE;
} // no copy in retail (dead-stripped)

BOOL WPADDetachDummyExtension(s32 chan) {
    return FALSE;
} // no copy in retail (dead-stripped)

BOOL WPADiIsDummyExtension(s32 chan) {
    return FALSE;
} // no copy in retail (dead-stripped)

// Whether a Balance Board is registered with WUD.
BOOL WPADIsRegisteredBLC(void) {
    ASSERTLINE(WUDIsLinkedWBC(), 6316);

    return WUDIsRegisteredWbc();
} // no copy in retail (dead-stripped)

// Switches a channel between continuous reports and reports on change only.
void WPADSetPowerSaveMode(s32 chan, BOOL enabled) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    BOOL old = p_wpd->savePower;
    p_wpd->savePower = enabled;

    if (old != enabled) {
        WPADiSendSetReportType(&p_wpd->stdCmdQueue, p_wpd->dataFormat, p_wpd->savePower, NULL);
    }

    OSRestoreInterrupts(intrStatus);
} // no copy in retail (dead-stripped)

BOOL WPADGetPowerSaveMode(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    BOOL intrStatus = OSDisableInterrupts();

    BOOL savePower = p_wpd->savePower;

    OSRestoreInterrupts(intrStatus);

    return savePower;
} // no copy in retail (dead-stripped)

// Whether KPAD installed the sampling and connect callbacks.
// 0x8037E1B0
BOOL WPADIsUsedCallbackByKPAD(void) {
    return _wpadUsedCallback;
}

// 0x8037E1C0
void WPADSetCallbackByKPAD(BOOL isKPAD) {
    _wpadUsedCallback = isKPAD;
}

// The application type and game code, for the extension libraries.
u8 WPADiGetGameType(void) {
    return _wpadGameType;
} // no copy in retail (dead-stripped)

const char* WPADiGetGameCode(void) {
    return _wpadGameCode;
} // no copy in retail (dead-stripped)

// Ends the certificate check of a channel as failed: the extension is reported as not supported.
// 0x8037E1D0
static void __wpadCertFailed(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    switch (p_wpd->certState) {
    case WPAD_STATE_CERT_PROBE_X:
    case WPAD_STATE_CERT_GET_X:
    case WPAD_STATE_CERT_VERIFY_X:
    case WPAD_STATE_CERT_CHALLENGE:
    case WPAD_STATE_CERT_PROBE_Y:
    case WPAD_STATE_CERT_GET_Y:
    case WPAD_STATE_CERT_VERIFY_Y:
    case WPAD_STATE_CERT_CHECK:
    case WPAD_STATE_CERT_ERROR_TIMEOUT:
    default:
        p_wpd->certValidityStatus = WPAD_CERT_INVALID;
        p_wpd->certWorkBusy = FALSE;
        p_wpd->certChallengeRandomBit = -1;
        p_wpd->certState = WPAD_STATE_CERT_INVALID_STATE;
        p_wpd->certStateWorkMs = 0;
        p_wpd->certWorkCounter = 0;
        p_wpd->certWorkMs = 0;

        memset(p_wpd->certLintX, 0, sizeof p_wpd->certLintX);
        memset(p_wpd->certLintY, 0, sizeof p_wpd->certLintY);
        memset(p_wpd->certLintBig, 0, sizeof p_wpd->certLintBig);

        LINTGetSize(p_wpd->certLintX) = LINTGetSize(p_wpd->certLintY) = LINTGetSize(p_wpd->certLintBig) = 1;

        p_wpd->wmParamOffset = 0;
        p_wpd->certMayVerifyByCalibBlock = -1;
        p_wpd->devType = WPAD_DEV_NOT_SUPPORTED;

        break;
    }

    if (p_wpd->extensionCallback) {
        p_wpd->extensionCallback(chan, WPAD_DEV_NOT_SUPPORTED);
    }
}

// X times the public value v (or X itself, by the challenge bit), into the work number.
static void __wpadCertCalcMulX(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (p_wpd->certChallengeRandomBit != 0) {
        LINTMul(p_wpd->certLintBig, p_wpd->certLintX, (u32*)certv);
    } else {
        memcpy(p_wpd->certLintBig, p_wpd->certLintX, sizeof p_wpd->certLintX);
    }

    p_wpd->certWorkBusy = FALSE;
    p_wpd->certStateWorkMs = 0;
    p_wpd->certState = WPAD_STATE_CERT_CALC_MOD_X;
} // no copy in retail (inlined)

// Reduces the work number modulo n, 80 microseconds per manager tick; the result becomes the new X.
// 0x8037E2B0
static void __wpadCertCalcModX(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    OSTime start = OSGetTime();

    u32 lint[WPAD_CERT_LINT_BUFSIZE];

    int certnMsb = LINTMsb((u32*)certn);
    int lintMsb;
    do {
        lintMsb = LINTMsb(p_wpd->certLintBig);

        if (lintMsb > certnMsb) {
            LINTLshift(lint, (u32*)certn, lintMsb - certnMsb - 1);

            if (LINTCmp(p_wpd->certLintBig, lint) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, lint);
            }
        } else {
            if (LINTCmp(p_wpd->certLintBig, (u32*)certn) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, (u32*)certn);
            }

            memcpy(p_wpd->certLintX, p_wpd->certLintBig, sizeof p_wpd->certLintX);

            p_wpd->certState = WPAD_STATE_CERT_CALC_MUL_Y;
        }
    } while (OSTicksToMicroseconds(OSDiffTick(OSGetTime(), start)) < 80);

    p_wpd->certWorkBusy = FALSE;
    p_wpd->certStateWorkMs = 0;
}

// Y squared, into the work number.
static void __wpadCertCalcMulY(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    LINTMul(p_wpd->certLintBig, p_wpd->certLintY, p_wpd->certLintY);

    p_wpd->certWorkBusy = FALSE;
    p_wpd->certStateWorkMs = 0;
    p_wpd->certState = WPAD_STATE_CERT_CALC_MOD_Y;
} // no copy in retail (inlined)

// Reduces the work number modulo n, 80 microseconds per manager tick; the result becomes the new Y.
// 0x8037E3D0
static void __wpadCertCalcModY(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    OSTime start = OSGetTime();

    u32 lint[WPAD_CERT_LINT_BUFSIZE];

    int certnMsb = LINTMsb((u32*)certn);
    int msbLint;
    do {
        msbLint = LINTMsb(p_wpd->certLintBig);

        if (msbLint > certnMsb) {
            LINTLshift(lint, (u32*)certn, msbLint - certnMsb - 1);

            if (LINTCmp(p_wpd->certLintBig, lint) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, lint);
            }
        } else {
            if (LINTCmp(p_wpd->certLintBig, (u32*)certn) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, (u32*)certn);
            }

            memcpy(p_wpd->certLintY, p_wpd->certLintBig, sizeof p_wpd->certLintY);

            p_wpd->certState = WPAD_STATE_CERT_CHECK;
        }
    } while (OSTicksToMicroseconds(OSDiffTick(OSGetTime(), start)) < 80);

    p_wpd->certWorkBusy = FALSE;
    p_wpd->certStateWorkMs = 0;
}

// The check passes when X * v^b mod n equals Y^2 mod n.
static void __wpadCertCheckResult(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    int result = LINTCmp(p_wpd->certLintX, p_wpd->certLintY);

    p_wpd->certWorkBusy = FALSE;
    p_wpd->certStateWorkMs = 0;
    p_wpd->certState = WPAD_STATE_CERT_SUCCESS;

    if (result == 0) {
        p_wpd->certValidityStatus = WPAD_CERT_VALID;
        p_wpd->certMayVerifyByCalibBlock = TRUE;
    } else {
        __wpadCertFailed(chan);
    }
} // no copy in retail (inlined)

// Command callback of the challenge write: waits for the extension to compute Y (longer for challenge bit 1).
// 0x8037E4F0
static void __wpadCertChallengeCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    p_wpd->certWorkBusy = FALSE;

    if (result == WPAD_ERR_OK) {
        p_wpd->certStateWorkMs = p_wpd->certChallengeRandomBit == 0 ? 1000 : 9000;
        p_wpd->certState = WPAD_STATE_CERT_PROBE_Y;
    } else if (p_wpd->certWorkCounter++) {
        p_wpd->certStateWorkMs = 0;
        __wpadCertFailed(chan);
    }
}

// Writes the challenge bit to the extension.
static void __wpadCertChallenge(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    WPADiSendWriteDataCmd(&p_wpd->extCmdQueue, p_wpd->certChallengeRandomBit, WM_REG_EXTENSION_CERT_CHALLENGE,
                          __wpadCertChallengeCallback);
} // no copy in retail (inlined)

// Command callback of the probe read: the probe byte says when the extension's X (14) or Y (26) is ready.
// 0x8037E560
static void __wpadCertProbeReadyCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    p_wpd->certWorkBusy = FALSE;

    if (result == WPAD_ERR_OK) {
        p_wpd->certStateWorkMs = 0;
        ++p_wpd->certWorkCounter;

        if (p_wpd->certState == WPAD_STATE_CERT_PROBE_X) {
            // The first test is redundant: the second one covers it.
            if (p_wpd->certProbeByte <= 4) {
                p_wpd->certWorkCounter = 0;
            }

            if (p_wpd->certProbeByte <= 12) {
                p_wpd->certStateWorkMs = 5500;
                p_wpd->certWorkCounter = 0;
            }

            if (p_wpd->certProbeByte == 14) {
                p_wpd->certState = WPAD_STATE_CERT_GET_X;
                p_wpd->certWorkCounter = 0;
            }
        }

        if (p_wpd->certState == WPAD_STATE_CERT_PROBE_Y) {
            if (p_wpd->certProbeByte == 26) {
                p_wpd->certState = WPAD_STATE_CERT_GET_Y;
                p_wpd->certWorkCounter = 0;
            }
        }
    } else {
        p_wpd->certStateWorkMs = 1000;
        p_wpd->certWorkCounter += 4;
    }

    if (p_wpd->certWorkCounter > 100) {
        __wpadCertFailed(chan);
    }
}

// Reads the extension's probe byte.
static void __wpadCertProbeReady(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    WPADiSendReadData(&p_wpd->extCmdQueue, &p_wpd->certProbeByte, sizeof p_wpd->certProbeByte,
                      WM_REG_EXTENSION_CERT_PROBE, __wpadCertProbeReadyCallback);
} // no copy in retail (inlined)

// Command callback of a parameter read: stores the little-endian words read into the lint number and, once all 64
// bytes are in, sets its digit count.
// 0x8037E640
static void __wpadCertGetParamCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    p_wpd->certWorkBusy = FALSE;

    u32 i;
    if (result == WPAD_ERR_OK) {
        for (i = 0; i < p_wpd->wmReadLength / (int)sizeof(u32); ++i) {
            u32 wbr = p_wpd->wmReadDataBuf[i * 4] | p_wpd->wmReadDataBuf[i * 4 + 1] << 8
                    | p_wpd->wmReadDataBuf[i * 4 + 2] << 16 | p_wpd->wmReadDataBuf[i * 4 + 3] << 24;

            *LINTNextElement(p_wpd->certParamPtr, i + p_wpd->wmParamOffset / (int)sizeof(u32)) = wbr;
        }

        p_wpd->certWorkCounter = 0;

        p_wpd->wmParamOffset += p_wpd->wmReadLength;
        if (p_wpd->wmParamOffset < WM_EXTENSION_CERT_PARAM_SIZE) {
            p_wpd->certStateWorkMs = 0;
        } else {
            for (i = 0; i < WM_EXTENSION_CERT_PARAM_SIZE / (int)sizeof(u32); ++i) {
                if (*LINTNextElement(p_wpd->certParamPtr, i)) {
                    *p_wpd->certParamPtr = i + 1;
                }
            }
        }
    } else {
        if (p_wpd->certWorkCounter++ < 1) {
            p_wpd->certStateWorkMs = 0;
        } else {
            __wpadCertFailed(chan);
        }
    }
}

// Reads the next part of a certificate parameter into `certParamOut`; TRUE once the whole parameter is in.
static u8 __wpadCertGetParam(s32 chan, u32* certParamOut) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (p_wpd->wmParamOffset < WM_EXTENSION_CERT_PARAM_SIZE) {
        p_wpd->certParamPtr = certParamOut;
        WPADiSendReadData(&p_wpd->extCmdQueue, p_wpd->wmReadDataBuf, sizeof p_wpd->wmReadDataBuf,
                          WM_REG_EXTENSION_CERT_PARAM + p_wpd->wmParamOffset, __wpadCertGetParamCallback);

        return FALSE;
    } else {
        p_wpd->certWorkBusy = FALSE;
        p_wpd->wmParamOffset = 0;

        return TRUE;
    }
} // no copy in retail (inlined)

// Reads X; it must be above 1 and below n.
static void __wpadCertGetParamX(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (!__wpadCertGetParam(chan, p_wpd->certLintX)) {
        return;
    }

    if (*p_wpd->certLintX <= 1 && p_wpd->certLintX[1] <= 1) {
        goto fail;
    }

    if (LINTCmp(p_wpd->certLintX, (u32*)certn) != -1) {
        goto fail;
    }

    p_wpd->certState = WPAD_STATE_CERT_VERIFY_X;
    p_wpd->certStateWorkMs = 500;

    return;

fail:
    __wpadCertFailed(chan);
} // no copy in retail (inlined)

// Reads X a second time; it must not have changed. Then picks the challenge bit.
static void __wpadCertVerifyParamX(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (!__wpadCertGetParam(chan, p_wpd->certLintBig)) {
        return;
    }

    if (*p_wpd->certLintBig <= 1 && p_wpd->certLintBig[1] <= 1) {
        goto fail;
    }

    if (LINTCmp(p_wpd->certLintBig, (u32*)certn) != -1) {
        goto fail;
    }

    if (LINTCmp(p_wpd->certLintBig, p_wpd->certLintX) != 0) {
        goto fail;
    }

    memset(p_wpd->certLintBig, 0, sizeof p_wpd->certLintBig);
    *p_wpd->certLintBig = 1;

    p_wpd->certChallengeRandomBit = OSGetTick() % 2;
    p_wpd->certState = WPAD_STATE_CERT_CHALLENGE;
    p_wpd->certStateWorkMs = 0;

    return;

fail:
    __wpadCertFailed(chan);
} // no copy in retail (inlined)

// Reads Y; it must be above 1 and below n (below n - 1 for challenge bit 0).
static inline void __wpadCertGetParamY(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (!__wpadCertGetParam(chan, p_wpd->certLintY)) {
        return;
    }

    {
        u32 localCert[1 + 16 + 1];
        __memcpy(localCert, certn, sizeof localCert);

        --localCert[1];

        if (*p_wpd->certLintY <= 1 && p_wpd->certLintY[1] <= 1) {
            goto fail;
        }

        if ((!p_wpd->certChallengeRandomBit || LINTCmp(p_wpd->certLintY, (u32*)certn) != -1)
            && (p_wpd->certChallengeRandomBit || LINTCmp(p_wpd->certLintY, localCert) != -1))
        {
            goto fail;
        }

        p_wpd->certStateWorkMs = 500;
        p_wpd->certState = WPAD_STATE_CERT_VERIFY_Y;
    }

    return;

fail:
    __wpadCertFailed(chan);
} // no copy in retail (inlined)

// Reads Y a second time; it must not have changed.
// 0x8037E7B0
static void __wpadCertVerifyParamY(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (!__wpadCertGetParam(chan, p_wpd->certLintBig)) {
        return;
    }

    {
        u32 localCert[1 + 16 + 1];
        __memcpy(localCert, certn, sizeof localCert);

        --localCert[1];

        if (*p_wpd->certLintBig <= 1 && p_wpd->certLintBig[1] <= 1) {
            goto fail;
        }

        if ((!p_wpd->certChallengeRandomBit || LINTCmp(p_wpd->certLintBig, (u32*)certn) != -1)
            && (p_wpd->certChallengeRandomBit || LINTCmp(p_wpd->certLintBig, localCert) != -1))
        {
            goto fail;
        }

        if (LINTCmp(p_wpd->certLintBig, p_wpd->certLintY) != 0) {
            goto fail;
        }

        memset(p_wpd->certLintBig, 0, sizeof p_wpd->certLintBig);
        *p_wpd->certLintBig = 1;

        p_wpd->certState = WPAD_STATE_CERT_CALC_MUL_X;
        p_wpd->certStateWorkMs = 0;
    }

    return;

fail:
    __wpadCertFailed(chan);
}

// One step of the Motion Plus certificate check per due manager tick (a zero-knowledge check: the extension proves
// it knows the square root of X modulo n); a check still running after a minute fails.
// 0x8037EAA0
static void __wpadCertWork(s32 chan) {
    WPADControlBlock* p_wpd = __rvl_p_wpadcb[chan];

    if (p_wpd->certValidityStatus != WPAD_CERT_UNCHECKED) {
        return;
    }

    if (p_wpd->certState < 0) {
        return;
    }

    if (!p_wpd->info.attach) {
        return;
    }

    if (!p_wpd->certWorkBusy && p_wpd->certStateWorkMs-- < 0) {
        p_wpd->certWorkBusy = TRUE;

        switch (p_wpd->certState) {
        case WPAD_STATE_CERT_PROBE_X:
            __wpadCertProbeReady(chan);
            break;

        case WPAD_STATE_CERT_GET_X:
            __wpadCertGetParamX(chan);
            break;

        case WPAD_STATE_CERT_VERIFY_X:
            __wpadCertVerifyParamX(chan);
            break;

        case WPAD_STATE_CERT_CHALLENGE:
            __wpadCertChallenge(chan);
            break;

        case WPAD_STATE_CERT_PROBE_Y:
            __wpadCertProbeReady(chan);
            break;

        case WPAD_STATE_CERT_GET_Y:
            __wpadCertGetParamY(chan);
            break;

        case WPAD_STATE_CERT_VERIFY_Y:
            __wpadCertVerifyParamY(chan);
            break;

        case WPAD_STATE_CERT_CALC_MUL_X:
            __wpadCertCalcMulX(chan);
            break;

        case WPAD_STATE_CERT_CALC_MOD_X:
            __wpadCertCalcModX(chan);
            break;

        case WPAD_STATE_CERT_CALC_MUL_Y:
            __wpadCertCalcMulY(chan);
            break;

        case WPAD_STATE_CERT_CALC_MOD_Y:
            __wpadCertCalcModY(chan);
            break;

        case WPAD_STATE_CERT_CHECK:
            __wpadCertCheckResult(chan);
            break;
        }
    }

    if (p_wpd->certWorkMs++ > 60000) {
        p_wpd->certState = WPAD_STATE_CERT_ERROR_TIMEOUT;
        __wpadCertFailed(chan);
    }
}
