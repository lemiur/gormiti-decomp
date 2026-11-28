// Reference: SHSM include/revolution/wpad/__wpad.h
#ifndef REVOLUTION_WPAD_PRIVATE_H
#define REVOLUTION_WPAD_PRIVATE_H

// Internal declarations of the Wii Remote library (WPAD). The public interface is <revolution/wpad.h>.
// Reference: zeldaret/tp libs/revolution/src/wpad/__wpad.h (the retail 2009 SDK differs; extended as units are rebuilt).

#include <revolution/types.h>
#include <revolution/os.h>
#include <revolution/wpad.h>

#ifdef __cplusplus
extern "C" {
#endif


// Wiimote extension register addresses: the I2C device select in bits 16..23 and bit 26 for "register" access.
#define WPAD_EXT_REG_SPEAKER      0xA2
#define WPAD_EXT_REG_EXTENSION    0xA4
#define WPAD_EXT_REG_MOTION_PLUS  0xA6
#define WPAD_EXT_REG_DPD          0xB0

#define WM_EXT_REG_ADDR(type_, addr_)     (((addr_) & 0xFFFF) | ((WPAD_EXT_REG_##type_) << 16) | (1 << 26))
// Same layout with the device select (a WPAD_EXT_REG_* value) known only at run time (WPADWriteExtReg).
#define WM_EXT_REG_ADDR_DYN(type_, addr_) (((addr_) & 0xFFFF) | ((type_) << 16) | (1 << 26))

// Controller memory addresses (the 16-bit address of a read/write data report).
#define WM_MEM_ADDR(addr_)               ((addr_) & 0xFFFF)
#define WM_ADDR_MEM_DEV_CONFIG_0         WM_MEM_ADDR(0x0000)
#define WM_ADDR_MEM_GAME_INFO_0          WM_MEM_ADDR(0x002A)
#define WM_ADDR_MEM_GAME_INFO_1          WM_MEM_ADDR(0x0062)
#define WM_ADDR_MEM_176C                 WM_MEM_ADDR(0x176C)
#define WM_ADDR_MEM_1770                 WM_MEM_ADDR(0x1770)

// Extension register addresses.
#define WM_REG_SPEAKER_01        WM_EXT_REG_ADDR(SPEAKER, 0x01)
#define WM_REG_SPEAKER_08        WM_EXT_REG_ADDR(SPEAKER, 0x08)
#define WM_REG_SPEAKER_09        WM_EXT_REG_ADDR(SPEAKER, 0x09)
#define WM_REG_DPD_CONFIG_BLOCK_1  WM_EXT_REG_ADDR(DPD, 0x00)
#define WM_REG_DPD_CONFIG_BLOCK_2  WM_EXT_REG_ADDR(DPD, 0x1A)
#define WM_REG_DPD_30            WM_EXT_REG_ADDR(DPD, 0x30)
#define WM_REG_DPD_DATA_FORMAT   WM_EXT_REG_ADDR(DPD, 0x33)
#define WM_REG_EXTENSION_CONFIG          WM_EXT_REG_ADDR(EXTENSION, 0x20)
#define WM_REG_EXTENSION_40              WM_EXT_REG_ADDR(EXTENSION, 0x40)
#define WM_REG_EXTENSION_46              WM_EXT_REG_ADDR(EXTENSION, 0x46)
#define WM_REG_EXTENSION_4C              WM_EXT_REG_ADDR(EXTENSION, 0x4C)
#define WM_REG_EXTENSION_F0              WM_EXT_REG_ADDR(EXTENSION, 0xF0)
#define WM_REG_EXTENSION_CERT_CHALLENGE  WM_EXT_REG_ADDR(EXTENSION, 0xF1)
#define WM_REG_EXTENSION_FA              WM_EXT_REG_ADDR(EXTENSION, 0xFA)
#define WM_REG_EXTENSION_FB              WM_EXT_REG_ADDR(EXTENSION, 0xFB)

// HID output report ids and the flag bits of the first data byte of an output report.
#define RPTID_SET_RUMBLE        0x10
#define RPTID_SET_PORT          0x11
#define RPTID_SET_DATA_REPORT_MODE 0x12
#define RPTID_ENABLE_DPD        0x13
#define RPTID_ENABLE_SPEAKER    0x14
#define RPTID_REQUEST_STATUS    0x15
#define RPTID_WRITE_DATA        0x16
#define RPTID_READ_DATA         0x17
#define RPTID_SEND_SPEAKER_DATA 0x18
#define RPTID_MUTE_SPEAKER      0x19
#define RPTID_SEND_DPD_CSB      0x1A

// Input report ids that carry the data of a data format (the id the controller is asked to send).
#define RPTID_DATA_BTN                 0x30
#define RPTID_DATA_BTN_ACC             0x31
#define RPTID_DATA_BTN_EXT8            0x32
#define RPTID_DATA_BTN_ACC_DPD12       0x33
#define RPTID_DATA_BTN_EXT19           0x34
#define RPTID_DATA_BTN_ACC_EXT16       0x35
#define RPTID_DATA_BTN_ACC_DPD10_EXT9  0x37
#define RPTID_DATA_EXT21               0x3D
#define RPTID_DATA_BTN_ACC_DPD18_1     0x3E

// Payload sizes and field offsets of the output reports the library builds (payload = bytes after the report id).
// Size of the speaker configuration block written to the speaker registers.
#define SPK_CONFIG_SIZE         7

// Sizes of the two pointer sensor sensitivity blocks.
#define DPD_CONFIG1_SIZE        9
#define DPD_CONFIG2_SIZE        2

#define RPT_MAX_SIZE            21
#define RPT11_SIZE              1
#define RPT12_SIZE              2
#define RPT13_SIZE              1
#define RPT14_SIZE              1
#define RPT15_SIZE              1
#define RPT16_SIZE              RPT_MAX_SIZE
#define RPT17_SIZE              6
#define RPT18_SIZE              RPT_MAX_SIZE
#define RPT19_SIZE              1
#define RPT1A_SIZE              1
#define RPT16_DATA_DST_ADDRESS  0
#define RPT16_DATA_LENGTH       4
#define RPT16_DATA              5
#define RPT18_DATA_LENGTH       0
#define RPT18_DATA             1
#define RPT17_DATA_SRC_ADDRESS  0
#define RPT17_DATA_LENGTH       4

#define RPT_OUT_FLAGS             1
#define RPT_OUT_FLAG_REQUEST_ACK_RPT 1
#define RPT_OUT_FLAG_RUMBLE       0

// Range of the pointer sensor sensitivity setting.
#define WPAD_MIN_DPD_SENS 1
#define WPAD_MAX_DPD_SENS 5

// Physical address of the byte where the system software publishes the WiFi channel in use.
#define OS_PHYS_WIFI_AFH_CHANNEL 0x000031A2

// Report and queue sizes of the 2009 control block: 24 standard and 12 extension queue slots (the extension list
// ends at 0x838, where the WPADInfo of the block starts).
#define WPAD_COMMAND_CMD_MAX_LEN 24
#define WPAD_COMMAND_EXT_MAX_LEN 12

// Digits of the certificate check's product buffer (tp's LINT_NUM_MAX_BUFSIZ: a count word, 64 digits and one
// spare).
#define WPAD_CERT_LINT_BUFSIZE (1 + 64 + 1)

// Size in bytes of one receive buffer slot (WPADRxStatus).
#define WPAD_RX_DATASIZE 96

// Progress of the extension initialisation (WPADControlBlock::extState).
enum WPADExtensionState_et {
    WPAD_STATE_EXT_UNINITIALIZED,
    WPAD_STATE_EXT_INITIALIZED,
    WPAD_STATE_EXT_ENCRYPTED,
    WPAD_STATE_EXT_ENCRYPTED_3RD
};

// Result of the Motion Plus certificate check (WPADControlBlock::certValidityStatus).
enum WPADCertValidityStatus_et {
    WPAD_CERT_INVALID = -1,
    WPAD_CERT_UNCHECKED = 0,
    WPAD_CERT_VALID = 1
};

// Step of the Motion Plus certificate check (WPADControlBlock::certState).
enum WPADCertState_et {
    WPAD_STATE_CERT_PROBE_X,
    WPAD_STATE_CERT_GET_X,
    WPAD_STATE_CERT_VERIFY_X,
    WPAD_STATE_CERT_CHALLENGE,
    WPAD_STATE_CERT_PROBE_Y,
    WPAD_STATE_CERT_GET_Y,
    WPAD_STATE_CERT_VERIFY_Y,
    WPAD_STATE_CERT_CALC_MUL_X,
    WPAD_STATE_CERT_CALC_MOD_X,
    WPAD_STATE_CERT_CALC_MUL_Y,
    WPAD_STATE_CERT_CALC_MOD_Y,
    WPAD_STATE_CERT_CHECK,
    WPAD_STATE_CERT_SUCCESS,
    WPAD_STATE_CERT_ERROR_TIMEOUT = 120,
    WPAD_STATE_CERT_INVALID_STATE = -1
};

// Bits of WPADControlBlock::interleaveFlags: which half of an interleaved extended report (0x3E, 0x3F) has arrived.
enum WPADInterleaveBufferFlags {
    WPAD_ILBUF_NONE = 0,
    WPAD_ILBUF_BUF3E = 1 << 0,
    WPAD_ILBUF_BUF3F = 1 << 1,
    WPAD_ILBUF_ALL = WPAD_ILBUF_BUF3E | WPAD_ILBUF_BUF3F
};

// Digit count of a lint number (element 0), see lint.c.
#define LINTGetSize(x_) ((x_)[0])

// Extension register addresses used while the extension is identified and configured.
#define WM_REG_EXTENSION_F3          WM_EXT_REG_ADDR(EXTENSION, 0xF3)
#define WM_REG_EXTENSION_EXT_TYPE_2  WM_EXT_REG_ADDR(EXTENSION, 0xF6)
#define WM_EXTENSION_CONFIG_SIZE     0x20

// WPAD.c: the lint digit `index_` (after the count word).
#define LINTNextElement(x_, index_) ((x_) + (index_) + 1)

// WPAD.c: payload fields of the output reports the command builders fill (index into WPADCommand::data).
#define RPT10_SIZE              1
#define RPT10_RUMBLE            0
#define RPT11_LED               0
#define RPT12_CONT_REPORT       0
#define RPT12_DATA_REPORT_MODE  1
#define RPT13_DPD_ENABLE        0
#define RPT14_SPEAKER_ENABLE    0
#define RPT19_SPEAKER_MUTE      0
#define RPT1A_DPD_CSB           0

// WPAD.c: extension and Motion Plus registers of the certificate check and the Motion Plus mode change.
#define WM_REG_EXTENSION_CERT_PARAM   WM_EXT_REG_ADDR(EXTENSION, 0x50)
#define WM_REG_EXTENSION_F2           WM_EXT_REG_ADDR(EXTENSION, 0xF2)
#define WM_REG_EXTENSION_CERT_PROBE   WM_EXT_REG_ADDR(EXTENSION, 0xF7)
#define WM_REG_EXTENSION_DEV_MODE     WM_EXT_REG_ADDR(EXTENSION, 0xFE)
#define WM_REG_MPLS_F0                WM_EXT_REG_ADDR(MOTION_PLUS, 0xF0)
#define WM_REG_MPLS_DEV_MODE          WM_EXT_REG_ADDR(MOTION_PLUS, 0xFE)
#define WM_REG_MPLS_ID_BYTE           WM_EXT_REG_ADDR(MOTION_PLUS, 0xFF)
// Size of a certificate parameter (X or Y) in the extension's registers 0x50..0x8F.
#define WM_EXTENSION_CERT_PARAM_SIZE  0x40

// WPAD.c: step of the Motion Plus mode change (WPADControlBlock::mplsCBState); the reference's names, which do not
// know steps 1 and 5.
enum WPADMplsCBState_et {
    WPAD_STATE_MPLS_CB_START,
    WPAD_STATE_MPLS_CB_1,
    WPAD_STATE_MPLS_CB_CLEAR_DEV_MODE,
    WPAD_STATE_MPLS_CB_WRITE_PENDING_MPLS_DEV_MODE,
    WPAD_STATE_MPLS_CB_INIT_MPLS_EXT,
    WPAD_STATE_MPLS_CB_5,
    WPAD_STATE_MPLS_CB_GET_EXTENSION_ID,
    WPAD_STATE_MPLS_CB_DONE,
    WPAD_STATE_MPLS_CB_RESET
};

// Noise filters of the change detector: one pair of counters (differing / equal samples in a row) each.
typedef enum WPADNZFilter {
    WPAD_NZFILTER_ACC,
    WPAD_NZFILTER_DPD,
    WPAD_NZFILTER_EXT,
    WPAD_NZFILTER_MPLS,
    WPAD_MAX_NZFILTERS
} WPADNZFilter;

typedef struct WPADInfo {
    /* 0x00 */ BOOL dpd;
    /* 0x04 */ BOOL speaker;
    /* 0x08 */ BOOL attach;
    /* 0x0C */ BOOL lowBat;
    /* 0x10 */ BOOL nearempty;
    /* 0x14 */ u8 battery;
    /* 0x15 */ u8 led;
    /* 0x16 */ u8 protocol;
    /* 0x17 */ u8 firmware;
} WPADInfo;

// One queued HID output report.
typedef struct WPADCommand {
    /* 0x00 */ u32 reportId;
    /* 0x04 */ u8 data[22];
    /* 0x1A */ u16 length;
    /* 0x1C */ void* readBuf;
    /* 0x20 */ u16 readLength;
    /* 0x24 */ u32 readAddress;
    /* 0x28 */ WPADInfo* info;
    /* 0x2C */ WPADCallback callback;
} WPADCommand;

// Ring buffer of WPADCommand; head and tail are slot indices.
typedef struct WPADCmdQueue {
    /* 0x00 */ s8 head;
    /* 0x01 */ s8 tail;
    /* 0x04 */ WPADCommand* commands;
    /* 0x08 */ u32 capacity;
} WPADCmdQueue;

// Game information read back from the controller's memory.
typedef struct WPADMEMGameInfo {
    /* 0x00 */ OSTime calendarTimeTick;
    /* 0x08 */ u16 gameTitle[17];
    /* 0x2A */ char gameId[4];
    /* 0x2E */ u8 gameType;
    /* 0x2F */ u8 checkSum;
    /* 0x30 */ u8 reserved[8];
} WPADMEMGameInfo;

// A sample slot of the receive buffers: the largest status type (0x60 bytes).
typedef struct WPADRxStatus {
    /* 0x00 */ WPADStatus base;
    /* 0x2A */ u8 field_0x2A[0x60 - 0x2A];
} WPADRxStatus;

typedef struct WPADDevConfig {
    /* 0x00 */ DPDObject obj[WPAD_DPD_MAX_OBJECTS];
    /* 0x20 */ WPADAccGravityUnit acc0g;
    /* 0x26 */ WPADAccGravityUnit acc1g;
    /* 0x2C */ u8 motor;
    /* 0x2D */ u8 volume;
    /* 0x2E */ u8 field_0x2E[0x30 - 0x2E];
} WPADDevConfig;

typedef struct WPADStick {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 xMin;
    /* 0x04 */ s16 xMax;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 yMin;
    /* 0x0A */ s16 yMax;
} WPADStick;

typedef struct WPADFsConfig {
    /* 0x00 */ WPADStick stick;
    /* 0x0C */ WPADAccGravityUnit acc0g;
    /* 0x12 */ WPADAccGravityUnit acc1g;
} WPADFsConfig;

typedef struct WPADClConfig {
    /* 0x00 */ WPADStick lstk;
    /* 0x0C */ WPADStick rstk;
    /* 0x18 */ u8 triggerL;
    /* 0x19 */ u8 triggerR;
} WPADClConfig;

// Motion Plus calibration of one range (tp's WPADMplsCalibration).
typedef struct WPADMplsCalibration {
    /* 0x00 */ f32 pitchZero;
    /* 0x04 */ f32 pitchScale;
    /* 0x08 */ f32 yawZero;
    /* 0x0C */ f32 yawScale;
    /* 0x10 */ f32 rollZero;
    /* 0x14 */ f32 rollScale;
    /* 0x18 */ s32 degrees;
} WPADMplsCalibration;

// Motion Plus configuration read from the extension: the high- and low-speed calibrations and the block's check
// values (nested inside WPADExtConfig as in tp's SDK_AUG2010 layout, so memset(&p_wpd->extConf, 0, sizeof ...)
// clears the full 0x5C bytes).
typedef struct WPADMplsConfig {
    /* 0x00 */ WPADMplsCalibration high;
    /* 0x1C */ WPADMplsCalibration low;
    /* 0x38 */ u32 calibCRC;
    /* 0x3C */ u16 calibID;
} WPADMplsConfig;

typedef struct WPADExtConfig {
    /* 0x00 */ union {
        WPADFsConfig fs;
        WPADClConfig cl;
        u8 bytes[0x1C];
    };
    /* 0x1C */ WPADMplsConfig mpls;
} WPADExtConfig;

// Pending memory/register access of a channel (tp's WPADMEMControlBlock, kept inside the control block here).
typedef struct WPADMemBlock {
    /* 0x00 */ BOOL used;
    /* 0x04 */ u8* buf;
    /* 0x08 */ u16 length;
    /* 0x0C */ u32 address;
    /* 0x10 */ WPADCallback callback;
} WPADMemBlock;

// Control block of one channel, 0xBE0 bytes: the layout of tp's SDK_AUG2010 variant (key at 0xB0C, ft 0xB1C, sb
// 0xB24, extState 0xB85, memBlock 0xB8C in WPADEncrypt and WPADMem; __rvl_wpadcb is 4 * 0xBE0 bytes). Names follow
// SHSM's header, then tp's for the members this drop added (Motion Plus and the extension certificate check); tp's
// "maybe" names are tp's guesses. Members named field_0x... are not established yet.
typedef struct WPADControlBlock {
    /* 0x000 */ WPADMEMGameInfo gameInfo;
    /* 0x038 */ s32 gameInfoErr[2];
    /* 0x040 */ WPADRxStatus prBuf[1];
    /* 0x0A0 */ WPADRxStatus rxBufs[2];
    /* 0x160 */ WPADCmdQueue stdCmdQueue;
    /* 0x16C */ WPADCommand stdCmdQueueList[WPAD_COMMAND_CMD_MAX_LEN];
    /* 0x5EC */ WPADCmdQueue extCmdQueue;
    /* 0x5F8 */ WPADCommand extCmdQueueList[WPAD_COMMAND_EXT_MAX_LEN];
    /* 0x838 */ WPADInfo info;
    /* 0x850 */ WPADInfo* infoOut;
    /* 0x854 */ WPADDevConfig devConf;
    /* 0x884 */ WPADExtConfig extConf;
    /* 0x8E0 */ WPADCallback cmdBlkCallback;
    /* 0x8E4 */ WPADExtensionCallback extensionCallback;
    /* 0x8E8 */ WPADConnectCallback connectCallback;
    /* 0x8EC */ WPADSamplingCallback samplingCallback;
    /* 0x8F0 */ void* samplingBuf;
    /* 0x8F4 */ u32 samplingBufIndex;
    /* 0x8F8 */ u32 samplingBufLength;
    /* 0x8FC */ u32 dataFormat;
    /* 0x900 */ s32 status;
    /* 0x904 */ u8 statusReqBusy;
    /* 0x905 */ u8 devType;
    /* 0x906 */ u8 devMode;
    /* 0x907 */ s8 devHandle;
    /* 0x908 */ s32 field_0x908;
    /* 0x90C */ u8 rxBufIndex;
    /* 0x90D */ u8 field_0x90D;
    /* 0x90E */ u8 defaultDpdSize;
    /* 0x90F */ u8 currentDpdCommand;
    /* 0x910 */ u8 pendingDpdCommand;
    /* 0x911 */ u8 radioQuality;
    /* 0x912 */ u8 radioQualityOkMs;
    /* 0x913 */ u8 audioFrames;
    /* 0x914 */ BOOL motorBusy;
    /* 0x918 */ BOOL motorRunning;
    /* 0x91C */ BOOL used;
    /* 0x920 */ BOOL handshakeFinished;
    /* 0x924 */ BOOL oldFw;
    /* 0x928 */ OSThreadQueue threadQueue;
    /* 0x930 */ WPADCallback vsmCallback;
    /* 0x934 */ u8 controlMplsBusy;
    /* 0x935 */ u8 mplsCBReadBuf[2];
    /* 0x937 */ u8 mplsCBCounter;
    /* 0x938 */ u8 pendingMplsCommand;
    /* 0x939 */ u8 noParseMplsCount;
    /* 0x93A */ u8 isInitingMpls;
    /* 0x93B */ u8 hasReadExtType2;
    /* 0x93C */ u8 field_0x93C;
    /* 0x93D */ u8 parseMPState;
    /* 0x93E */ u8 wmParamOffset;
    /* 0x93F */ u8 certWorkCounter;
    /* 0x940 */ u16 certWorkMs;
    /* 0x942 */ s16 certStateWorkMs;
    /* 0x944 */ s8 certChallengeRandomBit;
    /* 0x945 */ u8 certWorkBusy;
    /* 0x946 */ s8 certValidityStatus;
    /* 0x947 */ s8 certState;
    /* 0x948 */ u32* certParamPtr;
    /* 0x94C */ u32 certLintX[1 + 16 + 1];
    /* 0x994 */ u32 certLintY[1 + 16 + 1];
    /* 0x9DC */ u32 certLintBig[WPAD_CERT_LINT_BUFSIZE];
    /* 0xAE4 */ s32 field_0xAE4;
    /* 0xAE8 */ OSTime lastUpdateTime;
    /* 0xAF0 */ u16 filterDiff[WPAD_MAX_NZFILTERS];
    /* 0xAF8 */ u16 filterSame[WPAD_MAX_NZFILTERS];
    /* 0xB00 */ OSTime lastReportSendTime;
    /* 0xB08 */ u8 cmdTimeoutAction;
    /* 0xB09 */ u8 calibrated;
    /* 0xB0A */ u16 recalibrateCount;
    /* 0xB0C */ u8 key[16];
    /* 0xB1C */ u8 ft[8];
    /* 0xB24 */ u8 sb[8];
    /* 0xB2C */ u8 wmReadDataBuf[64];
    /* 0xB6C */ u8* wmReadDataPtr;
    /* 0xB70 */ u32 wmReadAddr;
    /* 0xB74 */ s32 wmReadErr;
    /* 0xB78 */ u16 wmReadLength;
    /* 0xB7A */ u8 keyIdx;
    /* 0xB7B */ u8 radioSensitivity;
    /* 0xB7C */ u16 packetCnt;
    /* 0xB7E */ u8 disconnect;
    /* 0xB7F */ u8 lastReportId;
    /* 0xB80 */ WPADCallback getInfoCB;
    /* 0xB84 */ u8 getInfoBusy;
    /* 0xB85 */ u8 extState;
    /* 0xB86 */ u8 savePower;
    /* 0xB87 */ u8 blcBattery;
    /* 0xB88 */ u8 savedDevType;
    /* 0xB89 */ u8 extWasDisconnected;
    /* 0xB8A */ s16 reconnectExtMs;
    /* 0xB8C */ WPADMemBlock memBlock;
    /* 0xBA0 */ WPADCallback controlMplsCB;
    /* 0xBA4 */ u8 parseMPBuf;
    /* 0xBA5 */ u8 certProbeByte;
    /* 0xBA6 */ u8 dpdBusy;
    /* 0xBA7 */ u8 interleaveFlags;
    /* 0xBA8 */ u32 mplsCBReadAddress;
    /* 0xBAC */ u8 mplsCBState;
    /* 0xBAD */ u8 mplsUptimeMs;
    /* 0xBAE */ s8 certMayVerifyByCalibBlock;
    /* 0xBAF */ u8 field_0xBAF[0xBB1 - 0xBAF];
    /* 0xBB1 */ u8 certProbeStartingValue;
    /* 0xBB2 */ u16 lastMplsCalibID;
    /* 0xBB4 */ u32 lastMplsCalibCRC;
    /* 0xBB8 */ u8 noParseExtCount;
    /* 0xBB9 */ s8 extErr;
    /* 0xBBA */ u8 extDataLength;
    /* 0xBBB */ u8 extDevType;
    /* 0xBBC */ u8 currPwmDuty;
    /* 0xBBD */ u8 pendingPwmDuty;
    /* 0xBBE */ u8 field_0xBBE[0xBC0 - 0xBBE];
    /* 0xBC0 */ u8 extDataBuf[32];
} __attribute__((aligned(32))) WPADControlBlock;

// The per-channel control blocks (WPAD.c): __rvl_p_wpadcb[chan] points at __rvl_wpadcb[chan].
extern WPADControlBlock __rvl_wpadcb[WPAD_MAX_CONTROLLERS];
extern WPADControlBlock* __rvl_p_wpadcb[WPAD_MAX_CONTROLLERS];

// WPAD.c: asks a controller for its status (battery, extension, LEDs) and stores it in `info`.
s32 WPADGetInfoAsync(s32 chan, WPADInfo* info, WPADCallback callback);
s32 WPADGetInfo(s32 chan, WPADInfo* info);
void WPADGetMplsCalibration(s32 chan, WPADMplsCalibration* high, WPADMplsCalibration* low);

// WPAD.c: queue a write of `len` bytes to a controller address.
BOOL WPADiSendWriteData(WPADCmdQueue* queue, const void* buf, u16 len, u32 addr, WPADCallback callback);

// WPAD.c: queue a write of one byte to a controller address, a read of `len` bytes from one, and the receive-side
// helpers WPADiHIDParser runs after every parsed report.
BOOL WPADiSendWriteDataCmd(WPADCmdQueue* queue, u8 cmd, u32 addr, WPADCallback callback);
BOOL WPADiSendReadData(WPADCmdQueue* queue, void* dst, u16 len, u32 addr, WPADCallback callback);
void WPADiExcludeButton(s32 chan);
void WPADiCopyOut(s32 chan);

// WPAD.c: the other command builders (rumble, LEDs, pointer sensor, speaker, status request, audio data).
BOOL WPADiSendSetVibrator(WPADCmdQueue* queue);
BOOL WPADiSendSetPort(WPADCmdQueue* queue, u8 port, WPADCallback callback);
BOOL WPADiSendEnableDPD(WPADCmdQueue* queue, BOOL enabled, WPADCallback callback);
BOOL WPADiSendEnableSpeaker(WPADCmdQueue* queue, BOOL enabled, WPADCallback callback);
BOOL WPADiSendGetContStat(WPADCmdQueue* queue, WPADInfo* info, WPADCallback callback);
BOOL WPADiSendStreamData(WPADCmdQueue* queue, const void* buf, u16 len);
BOOL WPADiSendMuteSpeaker(WPADCmdQueue* queue, BOOL muted, WPADCallback callback);
BOOL WPADiSendDPDCSB(WPADCmdQueue* queue, BOOL enabled, WPADCallback callback);

// WPAD.c: the Motion Plus mode (a WPAD_MPLS_* command) and calibration.
u8 WPADiGetMplsStatus(s32 chan);
s32 WPADiControlMpls(s32 chan, u8 command, WPADCallback callback);
void WPADiGetMplsCalibration(s32 chan, WPADMplsCalibration* high, WPADMplsCalibration* low);
void WPADiSetMplsCalibration(s32 chan, WPADMPStatus* status);

// WPAD.c: dummy extensions (debug library only), the application's type and game code, the debug message switches
// and the reconnect from the system menu.
BOOL WPADiIsDummyExtension(s32 chan);
u8 WPADiGetGameType(void);
const char* WPADiGetGameCode(void);
void _WPADEnableDebugMsgs(void);
void _WPADDisableDebugMsgs(void);
void __WPADReconnect(BOOL saveSimpleDevs);

// WPAD.c: extension families the application enabled (sbss flags set by the WPADEnable... calls).
BOOL WPADIsEnabledVSM(void);
BOOL WPADIsEnabledTRN(void);
BOOL WPADIsEnabledGTR(void);
BOOL WPADIsEnabledDRM(void);
BOOL WPADIsEnabledTKO(void);
BOOL WPADIsEnabledTBL(void);
BOOL WPADIsEnabledBLK(void);

// WPAD.c: whether `num` more commands fit into the queue.
BOOL WPADiIsAvailableCmdQueue(WPADCmdQueue* queue, s8 num);

// WPADHIDParser.c: the HID input report dispatcher.
s32 WPADiHIDParser(u8 chan, u8* report);
void WPADiRecvCallback(u8 devHandle, u8* report, u16 length);
void WPADiClearQueue(WPADCmdQueue* queue);
BOOL WPADiSendSetReportType(WPADCmdQueue* queue, s32 format, BOOL savePower, WPADCallback callback);

// WPADEncrypt.c: extension key generation (first- and third-party) and decoding of encrypted extension data.
void WPADiCreateKey(s32 chan);
void WPADiCreateKeyFor3rd(s32 chan);
void WPADiDecode(s32 chan, void* buf, u16 len, u16 offset);

// WPADMem.c
void WPADiClearMemBlock(s32 chan);
s32 WPADWriteExtReg(s32 chan, void* buf, u16 len, u8 type, u16 addr, WPADCallback callback);
s32 WPADReadExtReg(s32 chan, void* buf, u16 len, u8 type, u16 addr, WPADCallback callback);

// lint.c: long-integer arithmetic for the extension certificate check. A number is a u32 array: element 0 the
// digit count, then the 32-bit digits, least significant first. Parameter names are invented. The operands are
// not const-qualified: MWCC lets loads through a const pointer move past stores, and LINTLshift's schedule shows
// they did not.
int LINTCmp(u32* a, u32* b);
void LINTLshift(u32* dst, u32* src, u32 shift);
int LINTMsb(u32* a);
void LINTSub(u32* dst, u32* a, u32* b);
void LINTMul(u32* dst, u32* a, u32* b);

#ifdef __cplusplus
}
#endif

#endif
