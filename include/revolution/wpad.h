// Reference: SHSM include/revolution/wpad.h
#ifndef REVOLUTION_WPAD_H
#define REVOLUTION_WPAD_H

// Reference: yannicksuter/mscharged-decomp libs/RVL_SDK/include/revolution/wpad/WPAD.h
// Reference: ThePlayerRolo/sdk_2009-12-11 include/revolution/wpad.h

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Wii Remote library. Only what the KPAD library uses is declared so far: the sampled controller status types,
 * the device and data-format codes and the controller-state calls. */

#define WPAD_BUTTON_LEFT        (1 <<  0)
#define WPAD_BUTTON_RIGHT       (1 <<  1)
#define WPAD_BUTTON_DOWN        (1 <<  2)
#define WPAD_BUTTON_UP          (1 <<  3)
#define WPAD_BUTTON_PLUS        (1 <<  4)
#define WPAD_BUTTON_2           (1 <<  8)
#define WPAD_BUTTON_1           (1 <<  9)
#define WPAD_BUTTON_B           (1 << 10)
#define WPAD_BUTTON_A           (1 << 11)
#define WPAD_BUTTON_MINUS       (1 << 12)
#define WPAD_BUTTON_Z           (1 << 13)
#define WPAD_BUTTON_C           (1 << 14)
#define WPAD_BUTTON_HOME        (1 << 15)

/* Buttons of the Wii Remote itself, of the Nunchuk (Z and C, bits 13 and 14) and of the Classic Controller. */
#define WPAD_BUTTON_ALL         0x9F1F
#define WPAD_BUTTON_FS_ALL      0x6000
#define WPAD_BUTTON_CL_ALL      0xFEFF

#define WPAD_CL_BUTTON_UP       (1 <<  0)
#define WPAD_CL_BUTTON_LEFT     (1 <<  1)
#define WPAD_CL_TRIGGER_ZR      (1 <<  2)
#define WPAD_CL_BUTTON_X        (1 <<  3)
#define WPAD_CL_BUTTON_A        (1 <<  4)
#define WPAD_CL_BUTTON_Y        (1 <<  5)
#define WPAD_CL_BUTTON_B        (1 <<  6)
#define WPAD_CL_TRIGGER_ZL      (1 <<  7)
#define WPAD_CL_RESERVED        (1 <<  8)
#define WPAD_CL_TRIGGER_R       (1 <<  9)
#define WPAD_CL_BUTTON_PLUS     (1 << 10)
#define WPAD_CL_BUTTON_HOME     (1 << 11)
#define WPAD_CL_BUTTON_MINUS    (1 << 12)
#define WPAD_CL_TRIGGER_L       (1 << 13)
#define WPAD_CL_BUTTON_DOWN     (1 << 14)
#define WPAD_CL_BUTTON_RIGHT    (1 << 15)

#define WPAD_DEV_CORE               0
#define WPAD_DEV_FS                 1
#define WPAD_DEV_CLASSIC            2
#define WPAD_DEV_BALANCE_CHECKER    3
#define WPAD_DEV_VSM                4
#define WPAD_DEV_MOTION_PLUS        5
#define WPAD_DEV_MPLS_PT_FS         6
#define WPAD_DEV_MPLS_PT_CLASSIC    7
#define WPAD_DEV_TRAIN              16
#define WPAD_DEV_GUITAR             17
#define WPAD_DEV_DRUM               18
#define WPAD_DEV_TAIKO              19
#define WPAD_DEV_TURNTABLE          20
#define WPAD_DEV_BULK_1             21
#define WPAD_DEV_BULK_2             22
#define WPAD_DEV_BULK_3             23
#define WPAD_DEV_BULK_4             24
#define WPAD_DEV_BULK_5             25
#define WPAD_DEV_BULK_6             26
#define WPAD_DEV_BULK_7             27
#define WPAD_DEV_BULK_8             28

#define WPAD_DEV_MPLS_PT_FUTURE     250
#define WPAD_DEV_FUTURE             251
#define WPAD_DEV_NOT_SUPPORTED      252
#define WPAD_DEV_NONE               253
#define WPAD_DEV_INITIALIZING       255

enum WPADResult_et {
    WPAD_ERR_OK = 0,

    WPAD_ERR_NO_CONTROLLER  = -1,
    WPAD_ERR_BUSY           = -2,
    WPAD_ERR_TRANSFER       = -3,
    WPAD_ERR_INVALID        = -4,
    WPAD_ERR_NOPERM         = -5,
    WPAD_ERR_BROKEN         = -6,
    WPAD_ERR_CORRUPTED      = -7,
};

/* The older names of the result codes, as the SDK's own wpad.h spells them for its callers. */
#define WPAD_ESUCCESS   WPAD_ERR_OK
#define WPAD_ENODEV     WPAD_ERR_NO_CONTROLLER
#define WPAD_EBUSY      WPAD_ERR_BUSY
#define WPAD_ETRANSFER  WPAD_ERR_TRANSFER
#define WPAD_EINVAL     WPAD_ERR_INVALID
#define WPAD_EBADE      WPAD_ERR_CORRUPTED

/* Result codes of the command callbacks, spelled "(code + 0)" as in the SDK's own wpad.h. */
#define WPAD_CESUCCESS  (WPAD_ERR_OK + 0)
#define WPAD_CENODEV    (WPAD_ERR_NO_CONTROLLER + 0)
#define WPAD_CETRANSFER (WPAD_ERR_TRANSFER + 0)
#define WPAD_CEBUSY     (WPAD_ERR_BUSY + 0)
#define WPAD_CEINVAL    (WPAD_ERR_INVALID + 0)

#define WPAD_DPD_MAX_OBJECTS 4
#define WPAD_DPD_IMG_RESO_WX 1024
#define WPAD_DPD_IMG_RESO_WY 768

#define WPAD_STATE_DISABLED     0
#define WPAD_STATE_ENABLING     1
#define WPAD_STATE_ENABLED      2
#define WPAD_STATE_SETUP        3
#define WPAD_STATE_DISABLING    4

#define WPAD_CHAN0          0
#define WPAD_CHAN1          1
#define WPAD_CHAN2          2
#define WPAD_CHAN3          3
#define WPAD_CHAN_INVALID   -1

#define WPAD_MAX_CONTROLLERS 4

#define WPAD_FMT_CORE_BTN              0
#define WPAD_FMT_CORE_BTN_ACC          1
#define WPAD_FMT_CORE_BTN_ACC_DPD      2
#define WPAD_FMT_FS_BTN                3
#define WPAD_FMT_FS_BTN_ACC            4
#define WPAD_FMT_FS_BTN_ACC_DPD        5
#define WPAD_FMT_CLASSIC_BTN           6
#define WPAD_FMT_CLASSIC_BTN_ACC       7
#define WPAD_FMT_CLASSIC_BTN_ACC_DPD   8
#define WPAD_FMT_BTN_ACC_DPD_EXTENDED  9
#define WPAD_FMT_TRAIN                 10
#define WPAD_FMT_GUITAR                11
#define WPAD_FMT_BALANCE_CHECKER       12
#define WPAD_FMT_VSM                   13
#define WPAD_FMT_UNK_14                14 /* sized like VSM in the retail format table; no source names it */
#define WPAD_FMT_DRUM                  15
#define WPAD_FMT_MOTION_PLUS           16
#define WPAD_FMT_TAIKO                 17
#define WPAD_FMT_TURNTABLE             18
#define WPAD_FMT_BULK                  19

#define WPAD_VSM_STATUS_SIZE 0x4A

#define WPAD_DPD_DISABLE   0
#define WPAD_DPD_BASIC     1
#define WPAD_DPD_STANDARD  3
#define WPAD_DPD_EXTENDED  5

#define WPAD_BATTERY_LEVEL_CRITICAL 0
#define WPAD_BATTERY_LEVEL_LOW      1
#define WPAD_BATTERY_LEVEL_MEDIUM   2
#define WPAD_BATTERY_LEVEL_HIGH     3
#define WPAD_BATTERY_LEVEL_MAX      4

#define WPAD_MAX_DPD_X (WPAD_DPD_IMG_RESO_WX - 1)
#define WPAD_MAX_DPD_Y (WPAD_DPD_IMG_RESO_WY - 1)

/* Operating mode of an extension, as read from register 0xFE (the Classic Controller's report layout). */
#define WPAD_DEV_MODE_NORMAL            0
#define WPAD_DEV_MODE_CLASSIC_REDUCED   1
#define WPAD_DEV_MODE_CLASSIC_EXTENDED  2
#define WPAD_DEV_MODE_CLASSIC_STANDARD  3
/* Motion Plus passthrough modes: the extension (none, Nunchuk, Classic Controller) the Motion Plus forwards. */
#define WPAD_DEV_MODE_MPLS_PT_MAIN      4
#define WPAD_DEV_MODE_MPLS_PT_FS        5
#define WPAD_DEV_MODE_MPLS_PT_CLASSIC   7

/* WPADMPStatus::stat */
#define WPAD_MPLS_STATUS_DATA_VALID             (1 << 7)
#define WPAD_MPLS_STATUS_EXTENSION_DATA_VALID   (1 << 6)
#define WPAD_MPLS_STATUS_YAW_SLOW_MODE          (1 << 3)
#define WPAD_MPLS_STATUS_PITCH_SLOW_MODE        (1 << 2)
#define WPAD_MPLS_STATUS_ROLL_SLOW_MODE         (1 << 1)
#define WPAD_MPLS_STATUS_EXTENSION_CONNECTED    (1 << 0)

#define WPAD_ACC_GRAVITY_UNIT_CORE 0
#define WPAD_ACC_GRAVITY_UNIT_FS   1

/* Value of WPADGetSensorBarPosition. */
#define WPAD_SENSOR_BAR_BOTTOM 0
#define WPAD_SENSOR_BAR_TOP    1

/* Commands of WPADControlSpeaker. */
#define WPAD_SPEAKER_OFF    0
#define WPAD_SPEAKER_ON     1
#define WPAD_SPEAKER_MUTE   2
#define WPAD_SPEAKER_UNMUTE 3
#define WPAD_SPEAKER_PLAY   4
#define WPAD_SPEAKER_5      5 /* switches the speaker on like WPAD_SPEAKER_ON; no source names it */

#define WPAD_MAX_SPEAKER_VOLUME 127

#define WPAD_RADIO_QUALITY_GOOD 0
#define WPAD_RADIO_QUALITY_BAD  1

#define WPAD_MOTOR_STOP    0
#define WPAD_MOTOR_RUMBLE  1

/* Commands of WPADControlBLC (the Balance Board). */
#define WPAD_BLC_DISABLE   0x00
#define WPAD_BLC_CMD_55    0x55 /* no source names it */
#define WPAD_BLC_ENABLE    0xAA

/* Commands of WPADiControlMpls: off, or on with the extension passed through (the device modes 4, 5 and 7). */
#define WPAD_MPLS_DISABLE  0x00
#define WPAD_MPLS_MAIN     WPAD_DEV_MODE_MPLS_PT_MAIN
#define WPAD_MPLS_FS       WPAD_DEV_MODE_MPLS_PT_FS
#define WPAD_MPLS_CLASSIC  WPAD_DEV_MODE_MPLS_PT_CLASSIC
#define WPAD_MPLS_CMD_80   0x80 /* no source names it */

/* Initialiser of an extension library (the weak _wpad...Init hooks of WPAD.c). */
typedef void (*WPADInitFunc)(void);
typedef void (*WPADClearDeviceCallback)(s32 result);

typedef void (*WPADCallback)(s32 chan, s32 result);
typedef void (*WPADExtensionCallback)(s32 chan, s32 devType);
typedef void (*WPADConnectCallback)(s32 chan, s32 result);
typedef void (*WPADSamplingCallback)(s32 chan);

typedef void* (*WPADAlloc)(u32 size);
typedef BOOL (*WPADFree)(void* ptr);
typedef void (*WPADSyncDeviceCallback)(s32 result, s32 num);

typedef void (*WPADSaveCallback)(u32 result);

typedef s32 WPADChannel;
typedef s32 WPADResult;    /* a WPAD_ERR_* code, as the command callbacks receive it */
typedef u32 WPADDeviceType; /* a WPAD_DEV_* code (see the enum in the SDK's wpad.h) */

typedef struct WPADAcc {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
} WPADAcc;

typedef struct DPDObject {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ u16 size;
    /* 0x06 */ u8 traceId;
} DPDObject;

typedef struct WPADStatus {
    /* 0x00 */ u16 button;
    /* 0x02 */ s16 accX;
    /* 0x04 */ s16 accY;
    /* 0x06 */ s16 accZ;
    /* 0x08 */ DPDObject obj[WPAD_DPD_MAX_OBJECTS];
    /* 0x28 */ u8 dev;
    /* 0x29 */ s8 err;
} WPADStatus;

/* Pointer sensor object in the extended format: bounding box, pixel count and radius. */
typedef struct DPDObjEx {
    /* 0x00 */ s16 range_x1;
    /* 0x02 */ s16 range_y1;
    /* 0x04 */ s16 range_x2;
    /* 0x06 */ s16 range_y2;
    /* 0x08 */ u16 pixel;
    /* 0x0A */ s8 radius;
} DPDObjEx;

typedef struct WPADStatusEx {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ DPDObjEx exp[WPAD_DPD_MAX_OBJECTS];
} WPADStatusEx;

typedef struct WPADFSStatus {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ s16 fsAccX;
    /* 0x2C */ s16 fsAccY;
    /* 0x2E */ s16 fsAccZ;
    /* 0x30 */ s8 fsStickX;
    /* 0x31 */ s8 fsStickY;
} WPADFSStatus;

typedef struct WPADCLStatus {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ u16 clButton;
    /* 0x2C */ s16 clLStickX;
    /* 0x2E */ s16 clLStickY;
    /* 0x30 */ s16 clRStickX;
    /* 0x32 */ s16 clRStickY;
    /* 0x34 */ u8 clTriggerL;
    /* 0x35 */ u8 clTriggerR;
} WPADCLStatus;

/* Train controller sample: the brake and master-controller (mascon) levers and the inverted button word. */
typedef struct WPADTRStatus {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ u16 trButton;
    /* 0x2C */ u8 brake;
    /* 0x2D */ u8 mascon;
} WPADTRStatus;

/* Balance Board sample: the four load-cell readings and the board's temperature and battery bytes. Name invented
 * (the sample layout is read from KPAD's balance-board handling). */
typedef struct WPADBLStatus {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ u16 press[4];
    /* 0x32 */ s8 temp;
    /* 0x33 */ u8 battery;
} WPADBLStatus;

/* Sample of the Vitality Sensor (VSM): raw 10-bit and 8-bit channels; the member names follow the reference SDK,
 * which does not know their purpose. */
typedef struct WPADVSStatus {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ u16 unknown2A[5];
    /* 0x34 */ u8 unknown34;
    /* 0x36 */ u16 unknown36[5];
    /* 0x40 */ u8 unknown40;
    /* 0x42 */ u16 unknown42;
    /* 0x44 */ u8 unknown44;
} WPADVSStatus;

/* Motion Plus sample: the gyro rates, the status flags and the extension the Motion Plus passes through. */
typedef struct WPADMPStatus {
    /* 0x00 */ WPADStatus base;
    union {
        struct {
            /* 0x2A */ s16 fsAccX;
            /* 0x2C */ s16 fsAccY;
            /* 0x2E */ s16 fsAccZ;
            /* 0x30 */ s8 fsStickX;
            /* 0x31 */ s8 fsStickY;
        } fs;
        struct {
            /* 0x2A */ u16 clButton;
            /* 0x2C */ s16 clLStickX;
            /* 0x2E */ s16 clLStickY;
            /* 0x30 */ s16 clRStickX;
            /* 0x32 */ s16 clRStickY;
            /* 0x34 */ u8 clTriggerL;
            /* 0x35 */ u8 clTriggerR;
        } cl;
    } ext;
    /* 0x36 */ u8 stat;
    /* 0x37 */ u8 reserved;
    /* 0x38 */ s16 pitch;
    /* 0x3A */ s16 yaw;
    /* 0x3C */ s16 roll;
} WPADMPStatus;

/* Sample of a bulk extension: the extension's 21 data bytes unparsed. */
typedef struct WPADBKStatus {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ u8 bulk[21];
    /* 0x3F */ u8 field_0x3F;
} WPADBKStatus;

typedef struct WPADAccGravityUnit {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
} WPADAccGravityUnit;

s32 WPADProbe(s32 chan, WPADDeviceType* devType);
void WPADRead(s32 chan, WPADStatus* status);
BOOL WPADIsDpdEnabled(s32 chan);
u32 WPADGetDataFormat(s32 chan);
s32 WPADSetDataFormat(s32 chan, u32 format);
void WPADGetAccGravityUnit(s32 chan, u32 type, WPADAccGravityUnit* acc);
u8 WPADGetSensorBarPosition(void);
void WPADSetAutoSleepTime(u8 minute);
u8 WPADGetSpeakerVolume(void);
void WPADSetSpeakerVolume(u8 volume);
void WPADEnableMotor(BOOL enable);
BOOL WPADCanSendStreamData(s32 chan);
BOOL WPADSaveConfig(WPADSaveCallback callback);
u8 WPADGetRadioSensitivity(s32 chan);
BOOL WPADIsSpeakerEnabled(s32 chan);
WPADExtensionCallback WPADSetExtensionCallback(s32 chan, WPADExtensionCallback callback);
BOOL WPADIsMotorEnabled(void);
BOOL WPADStartSimpleSync(void);
BOOL WPADStartFastSimpleSync(void);
BOOL WPADStopSimpleSync(void);
WPADSyncDeviceCallback WPADSetSimpleSyncCallback(WPADSyncDeviceCallback callback);
void WPADRegisterAllocator(WPADAlloc alloc, WPADFree free);
s32 WPADControlDpd(s32 chan, u32 command, WPADCallback cb);
void WPADControlMotor(s32 chan, u32 command);
s32 WPADGetStatus(void);
void WPADInit(void);
u8 WPADGetDpdSensitivity(void);
void WPADSetCallbackByKPAD(BOOL isKPAD);
WPADConnectCallback WPADSetConnectCallback(s32 chan, WPADConnectCallback cb);
WPADSamplingCallback WPADSetSamplingCallback(s32 chan, WPADSamplingCallback cb);

u8 WPADGetDpdFormat(s32 chan);
void WPADDisconnect(s32 chan);
s32 WPADControlLed(s32 chan, u8 flags, WPADCallback cb);
void WPADSetAutoSamplingBuf(s32 chan, void* buf, u32 len);
s32 WPADControlSpeaker(s32 chan, u32 command, WPADCallback cb);
s32 WPADSendStreamData(s32 chan, void* data, u16 len);
s32 WPADControlBLC(s32 chan, u8 command, WPADCallback cb);

/* Bluetooth address of a controller. */
typedef u8 WPADAddress[6];

BOOL WPADIsEnabledWBC(void);
void WPADSetDisableChannelImm(u8 afhChannel);
void WPADShutdown(void);
void WPADReconnect(void);
void WPADClearPortMapTable(void);
BOOL WPADSetDisableChannel(void);
BOOL WPADStartSyncDevice(void);
BOOL WPADStartFastSyncDevice(void);
BOOL WPADCancelSyncDevice(void);
BOOL WPADStartClearDevice(void);
int WPADGetRegisteredDevNum(void);
int WPADGetTemporaryDevNum(void);
WPADSyncDeviceCallback WPADSetSyncDeviceCallback(WPADSyncDeviceCallback callback);
WPADClearDeviceCallback WPADSetClearDeviceCallback(WPADClearDeviceCallback callback);
u32 WPADGetWorkMemorySize(void);
void WPADGetAddress(s32 chan, WPADAddress addr);
void WPADGetCalibratedDPDObject(DPDObject* dst, const DPDObject* src);
BOOL WPADSetAcceptConnection(BOOL accept);
BOOL WPADGetAcceptConnection(void);
void WPADGetCLTriggerThreshold(s32 chan, u8* left, u8* right);
void WPADResetAutoSleepTimeCount(s32 chan);
u32 WPADGetAutoSleepTimeCount(s32 chan);
s32 WPADGetSyncType(s32 chan, u8* type);
int WPADGetLatestIndexInBuf(s32 chan);
void WPADSetDpdSensitivity(u8 sensitivity);
BOOL WPADSaveDpdSensitivity(WPADSaveCallback callback);
BOOL WPADSetSensorBarPower(BOOL enabled);
void WPADGetDpdCornerPoints(s32 chan, DPDObject* points);
s32 WPADControlExtGimmick(s32 chan, s32 value, WPADCallback cb);
s32 WPADSetBLReg(s32 chan, u8 data, u16 addr, WPADCallback cb);
s32 WPADGetBLReg(s32 chan, u8* data, u16 addr, WPADCallback cb);
s32 WPADGetBLCalibration(s32 chan, void* data, u16 addr, u16 len, WPADCallback cb);
void WPADRegisterBLCWorkarea(void* workArea);
s32 WPADSetVSMLEDDrivePWMDuty(s32 chan, u8 duty, WPADCallback cb);
s32 WPADGetVSMLEDDrivePWMDuty(s32 chan, u8* duty, WPADCallback cb);
s32 WPADSetVSMPOT1State(s32 chan, u8 state, WPADCallback cb);
s32 WPADGetVSMPOT1State(s32 chan, u8* state, WPADCallback cb);
s32 WPADSetVSMPOT2State(s32 chan, u8 state, WPADCallback cb);
s32 WPADGetVSMPOT2State(s32 chan, u8* state, WPADCallback cb);
s32 WPADSetVSMInputSource(s32 chan, u8 source, WPADCallback cb);
s32 WPADGetVSMInputSource(s32 chan, u8* source, WPADCallback cb);
s32 WPADGetVSMCalibration(s32 chan, void* data, u16 addr, u16 len, WPADCallback cb);
u8 WPADGetMplsStatus(s32 chan);
s32 WPADControlMpls(s32 chan, u8 status, WPADCallback cb);
void WPADSetMplsCalibration(s32 chan, WPADStatus* status);
void WPADRecalibrate(s32 chan);
BOOL WPADAttachDummyExtension(s32 chan, WPADDeviceType devType);
BOOL WPADDetachDummyExtension(s32 chan);
BOOL WPADIsRegisteredBLC(void);
void WPADSetPowerSaveMode(s32 chan, BOOL enabled);
BOOL WPADGetPowerSaveMode(s32 chan);
BOOL WPADIsUsedCallbackByKPAD(void);

/* Balance Board library hooks (weak in WPAD.c). */
s32 WBCSetupCalibration(void);
s32 WBCGetCalibrationStatus(void);
s32 WBCGetBatteryLevel(u8 battery);
s32 WBCRead(WPADBLStatus* status, f64* weight, s32 size);
s32 WBCSetZEROPoint(f64* zero, s32 size);
s32 WBCGetTGCWeight(f64 weight, f64* tgcWeight, WPADBLStatus* status);

#ifdef __cplusplus
}
#endif

#endif
