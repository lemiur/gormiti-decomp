// Reference: robojumper/sdk_2009-12-11 source/wpad/WPADHIDParser.c
//
// Parser for the HID input reports of a Wii Remote channel (report IDs 0x20-0x3F): the status, read-data and
// acknowledge reports drive the extension handshake and the memory/register reads queued by WPAD.c; the data
// reports are decoded into the receive buffer samples (buttons, accelerometer, pointer, extension data).
//
// Unit parked: __parse_dpd_data is complete but differs from retail in register allocation only (98.07%; retail
// keeps the final loop's object address in a callee-saved register across the sin/cos calls and uses one more
// callee-saved register).
#include <revolution/wpad/__wpad.h>
#include <revolution/wud.h>
#include <revolution/os/OSCrc.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

/*******************************************************************************
 * constants
 */

#define CONST_FLOAT_PI 3.141592f

// HID input report layout: byte offsets into the report and the report ids of this file.
#define RPT_REPORT_ID 0
#define RPT_BTN0 1
#define RPT_BTN1 2
#define RPT_ACC_OFFSET 1

#define RPTID_IN_LO 0x20
#define RPTID_IN_HI 0x3F

#define RPT20_FLAGS 3
#define RPT20_PROTO_FW 5
#define RPT20_BATTERY 6

#define RPT21_SIZE_ERR 3
#define RPT21_ADDR0 4
#define RPT21_ADDR1 5
#define RPT21_DATA 6

#define RPT22_ACKED_RPT_ID 3
#define RPT22_ERR_CODE 4

#define RPT32_EXT_OFFSET 3
#define RPT32_EXT_LENGTH 8
#define RPT33_DPD_OFFSET 6
#define RPT33_DPD_LENGTH 12
#define RPT34_EXT_OFFSET 3
#define RPT34_EXT_LENGTH 19
#define RPT35_EXT_OFFSET 6
#define RPT35_EXT_LENGTH 16
#define RPT36_DPD_OFFSET 3
#define RPT36_DPD_LENGTH 10
#define RPT36_EXT_OFFSET 13
#define RPT36_EXT_LENGTH 9
#define RPT37_DPD_OFFSET 6
#define RPT37_DPD_LENGTH 10
#define RPT37_EXT_OFFSET 16
#define RPT37_EXT_LENGTH 6
#define RPT3D_EXT_OFFSET 1
#define RPT3D_EXT_LENGTH 21

// Interleaved extended pointer reports: each carries two of the four objects.
#define RPT3E_DPD0 0
#define RPT3E_DPD0_OFFSET 4
#define RPT3E_DPD1 1
#define RPT3E_DPD1_OFFSET 13
#define RPT3F_DPD2 2
#define RPT3F_DPD2_OFFSET 4
#define RPT3F_DPD3 3
#define RPT3F_DPD3_OFFSET 13

#define RPTID_DATA_BTN_DPD10_EXT9 0x36
#define RPTID_DATA_BTN_ACC_DPD18_2 0x3F

// Calibration blocks in the controller memory: two copies, each protected by a checksum byte.
#define WPAD_CONFIG_BLOCK_CHECKSUM_BIAS 0x55
#define WPAD_MAX_CONFIG_BLOCKS 2
#define WPAD_DPD_CONFIG_BLOCK_CHECKSUM 10
#define WPAD_DPD_CONFIG_BLOCK_SIZE 11
#define WPAD_DEV_CONFIG_BLOCK_CHECKSUM 9
#define WPAD_DEV_CONFIG_BLOCK_SIZE 10

// Corners of WPADDevConfig::obj
#define DPD_CFG_OBJ_BL 0
#define DPD_CFG_OBJ_BR 1
#define DPD_CFG_OBJ_TR 2
#define DPD_CFG_OBJ_TL 3

/*******************************************************************************
 * macros
 */

// RETRIEVE_BUTTON_STATE cannot be wrapped in a do-while block: it declares a local that the code after the macro
// shares the frame with.
#define RETRIEVE_BUTTON_STATE(chan_, status_, dataPtr_, rptPtr_)                                                      \
    memcpy(dataPtr_, __wpadGetLastRxBuffer(chan_), WPAD_RX_DATASIZE);                                                 \
                                                                                                                      \
    (status_) = (dataPtr_);                                                                                           \
    u16 unusedBits_ = (status_)->button & 0x6000;                                                                     \
                                                                                                                      \
    (status_)->button = MAKE_BUTTON((rptPtr_)[RPT_BTN1], (rptPtr_)[RPT_BTN0]);                                        \
    (status_)->button |= unusedBits_;                                                                                 \
                                                                                                                      \
    if ((status_)->dev != cb->devType) {                                                                              \
        (status_)->dev = cb->devType;                                                                                 \
        (status_)->err = WPAD_EINVAL;                                                                                 \
    }                                                                                                                 \
                                                                                                                      \
    do {                                                                                                              \
    } while (0)

// Calibration (referred to as configuration)

// Accelerometer
#define MAKE_DEV_CONFIG_ACC_X(high_, low_) ((u16)(((u16)(high_) << 2) & 0xfffc) | (u16)(((u16)(low_) >> 4) & 0x0003))
#define MAKE_DEV_CONFIG_ACC_Y(high_, low_) ((u16)(((u16)(high_) << 2) & 0xfffc) | (u16)(((u16)(low_) >> 2) & 0x0003))
#define MAKE_DEV_CONFIG_ACC_Z(high_, low_) ((u16)(((u16)(high_) << 2) & 0xfffc) | (u16)((u16)(low_) & 0x0003))

// Assorted
#define MAKE_DEV_CONFIG_VOLUME(val_) ((val_) & (u8)0x7f)
#define MAKE_DEV_CONFIG_MOTOR(val_) ((val_) & (u8) ~0x7f)

// Motion Plus extension
#define MAKE_MP_CONFIG_ZERO_VALUE(high_, low_)                                                                        \
    (((u16)(((u16)(high_) << 8) & 0xff00) | (u16)((u16)(low_) & 0x00ff)) / 10.0f + 5000.0f)
#define MAKE_MP_CONFIG_SCALE_VALUE(high_, low_)                                                                       \
    (((s16)(((u16)(high_) << 8) & 0xff00) | (s16)((u16)(low_) & 0x00ff)) / 10.0f)

#define RECALC_MP_CONFIG_SCALE_VALUE(val_) (val_) = (val_) < 0.0f ? (val_)-4000.0f : (val_) + 4000.0f

#define MAKE_MPLS_CONFIG_ID(high_, low_) ((u16)((u16)((u16)(high_) << 8) & 0xff00) | (u16)((u16)(low_) & 0x00ff))

// Data reports

// Buttons
#define MAKE_BUTTON(high_, low_)                                                                                      \
    ((u16)((u16)((u16)((u16)(low_) & 0x00ff)) | (u16)((u16)((high_) << 8) & 0xff00)) & WPAD_BUTTON_ALL)

// Standard accelerometer report
#define MAKE_ACC_STANDARD_X(cb_, high_, low_)                                                                         \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)(u16)((low_) >> 5) & 0x03)) -                         \
     (s16)((cb_)->devConf.acc0g.x))
#define MAKE_ACC_STANDARD_Y(cb_, high_, low_)                                                                         \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)(u16)((low_) >> 4) & 0x02)) -                         \
     (s16)((cb_)->devConf.acc0g.y))
#define MAKE_ACC_STANDARD_Z(cb_, high_, low_)                                                                         \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)(u16)((low_) >> 5) & 0x02)) -                         \
     (s16)((cb_)->devConf.acc0g.z))

// Interleaved accelerometer reports
#define MAKE_ACC_INTERLEAVED0_X(cb_, high_, low_)                                                                     \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)(u16)((low_) >> 6) & 0x02)) -                         \
     (s16)((cb_)->devConf.acc0g.x))
#define CALC_ACC_INTERLEAVED0_Z(val_, high_, low_)                                                                    \
    (val_) |= (s16)((s16)((s16)((s16)(high_) << 3) & ~0xff) | (s16)((s16)(u16)((low_) << 1) & 0xc0))

#define MAKE_ACC_INTERLEAVED1_Y(cb_, high_, low_)                                                                     \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)(u16)((low_) >> 6) & 0x02)) -                         \
     (s16)((cb_)->devConf.acc0g.y))
#define CALC_ACC_INTERLEAVED1_Z(val_, high_, low_)                                                                    \
    (val_) |= (s16)((s16)((s16)((s16)(high_) >> 1) & 0x30) | (s16)((s16)(u16)((low_) >> 3) & 0x0c))

// Basic IR camera report
#define GET_DPD_BASIC_REPORT_X_LOW_BYTE(data_, i_) ((data_) + (i_)*3 - (i_) / 2)[0]
#define GET_DPD_BASIC_REPORT_Y_LOW_BYTE(data_, i_) ((data_) + (i_)*3 - (i_) / 2)[1]
#define GET_DPD_BASIC_REPORT_XY_HIGH_BITS(data_, i_) ((data_) + 5 * ((i_) / 2))[2]

#define MAKE_DPD_BASIC_X1(high_, low_) ((s16)((low_)&0xff) | (u16)((u16)((u16)(high_)&0x30) << 4))
#define MAKE_DPD_BASIC_Y1(high_, low_) (WPAD_MAX_DPD_Y - (s16)((s16)((low_)&0xff) | (u16)((u16)((u16)(high_)&0xc0) << 2)))
#define MAKE_DPD_BASIC_X2(high_, low_) ((s16)((low_)&0xff) | (u16)((u16)((u16)(high_)&0x03) << 8))
#define MAKE_DPD_BASIC_Y2(high_, low_) (WPAD_MAX_DPD_Y - (s16)((s16)((low_)&0xff) | (u16)((u16)((u16)(high_)&0x0c) << 6)))

// Standard IR camera report
#define MAKE_DPD_STANDARD_X(high_, low_) ((s16)((low_)&0xff) | (u16)(((u16)(high_)&0x30) << 4))
#define MAKE_DPD_STANDARD_Y(high_, low_) (WPAD_MAX_DPD_Y - (s16)((s16)((low_)&0xff) | (u16)(((u16)(high_)&0xc0) << 2)))
#define MAKE_DPD_STANDARD_SIZE(byte_) ((u8)((byte_)&0x0f) & 0xffff)

#define RECALC_DPD_STANDARD_SIZE(size_) (size_) = (u8)((f32)(size_) * (f32)(size_)*CONST_FLOAT_PI)

// Extended IR camera report
#define MAKE_DPD_EXTENDED_X(high_, low_) ((s16)((low_)&0xff) | (u16)((u16)((high_)&0x30) << 4))
#define MAKE_DPD_EXTENDED_Y(high_, low_) (WPAD_MAX_DPD_Y - (s16)((s16)((low_)&0xff) | (u16)((u16)((high_)&0xc0) << 2)))
#define MAKE_DPD_EXTENDED_PIXEL(high_, low_) (u16)((s16)((s16)(((u16)(high_) << 8) & 0xff00) | (u16)((low_)&0xff)) << 6)
#define MAKE_DPD_EXTENDED_RADIUS(data_) ((data_)&0x0f)

#define CALC_DPD_EXTENDED_X(x_) (x_) = (x_) << 3
#define CALC_DPD_EXTENDED_Y(y_) (y_) = (WPAD_MAX_DPD_Y - (s16)((y_) << 3))
#define MAKE_DPD_EXTENDED_SIZE(radius_) ((f32)(radius_) * (f32)(radius_)*CONST_FLOAT_PI)

// Nunchuk extension report
#define MAKE_FS_ACC_X(cb_, high_, low_)                                                                               \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)((low_) >> 2) & 0x03)) -                              \
     (s16)((cb_)->extConf.fs.acc0g.x))
#define MAKE_FS_ACC_Y(cb_, high_, low_)                                                                               \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)((low_) >> 4) & 0x03)) -                              \
     (s16)((cb_)->extConf.fs.acc0g.y))
#define MAKE_FS_ACC_Z(cb_, high_, low_)                                                                               \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)((low_) >> 6) & 0x03)) -                              \
     (s16)((cb_)->extConf.fs.acc0g.z))

#define CALC_FS_BUTTON(button_, data_) (button_) |= (u16)((((u16)~(data_)) << 13) & 0x6000)

#define CLAMP_FS_STICK_X(cb_, x_) (x_) = __clamp((u8)(x_) - (u8)(cb_)->extConf.fs.stick.x, -128, 127)
#define CLAMP_FS_STICK_Y(cb_, y_) (y_) = __clamp((u8)(y_) - (u8)(cb_)->extConf.fs.stick.y, -128, 127)

// Classic Controller extension reports
#define CLAMP_CL_STICK_LX(cb_, lx_, low_, high_) (lx_) = __clamp((lx_) - (cb_)->extConf.cl.lstk.x, (low_), (high_))
#define CLAMP_CL_STICK_LY(cb_, ly_, low_, high_) (ly_) = __clamp((ly_) - (cb_)->extConf.cl.lstk.y, (low_), (high_))
#define CLAMP_CL_STICK_RX(cb_, rx_, low_, high_) (rx_) = __clamp((rx_) - (cb_)->extConf.cl.rstk.x, (low_), (high_))
#define CLAMP_CL_STICK_RY(cb_, ry_, low_, high_) (ry_) = __clamp((ry_) - (cb_)->extConf.cl.rstk.y, (low_), (high_))

#define MAKE_CL_BUTTON(high_, low_) ((u16)((u16)(((u16)((u16)(high_) << 8) & 0xff00) | (u8)(low_)) ^ 0xffff))

// Reduced Classic Controller extension report
#define MAKE_CL_REDUCED_STICK_LX(byte_) ((s16)((byte_)&0x3f) << 4)
#define MAKE_CL_REDUCED_STICK_LY(byte_) ((s16)((byte_)&0x3f) << 4)
#define MAKE_CL_REDUCED_STICK_RX(high_, mid_, low_)                                                                   \
    ((s16)((s16)((s16)((s16)((s16)(high_) >> 3) & 0x18) | (s16)((s16)((s16)(mid_) >> 5) & 0x06) |                     \
                   (s16)((s16)((s16)(low_) >> 7) & 0x01))                                                             \
           << 5))
#define MAKE_CL_REDUCED_STICK_RY(byte_) ((s16)((byte_)&0x1f) << 5)

#define MAKE_CL_REDUCED_TRIGGER_L(high_, low_)                                                                        \
    ((u8)((u8)((u8)((u8)((high_) >> 2) & 0x18) | (u8)((u8)((low_) >> 5) & 0x07)) << 3))
#define MAKE_CL_REDUCED_TRIGGER_R(byte_) ((u8)((u8)(byte_)&0x1f) << 3)

// Standard Classic Controller extension report
#define MAKE_CL_STANDARD_STICK_AXIS(byte_) ((s16)((byte_)&0xff) << 2)

#define MAKE_CL_STANDARD_STICK_LX MAKE_CL_STANDARD_STICK_AXIS
#define MAKE_CL_STANDARD_STICK_LY MAKE_CL_STANDARD_STICK_AXIS
#define MAKE_CL_STANDARD_STICK_RX MAKE_CL_STANDARD_STICK_AXIS
#define MAKE_CL_STANDARD_STICK_RY MAKE_CL_STANDARD_STICK_AXIS

// Extended Classic Controller extension report
#define MAKE_CL_EXTENDED_STICK_LX(high_, low_)                                                                        \
    ((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)(low_)&0x03))
#define MAKE_CL_EXTENDED_STICK_LY(high_, low_)                                                                        \
    ((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)((s16)(low_) >> 4) & 0x03))
#define MAKE_CL_EXTENDED_STICK_RX(high_, low_)                                                                        \
    ((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)((s16)(low_) >> 2) & 0x03))
#define MAKE_CL_EXTENDED_STICK_RY(high_, low_)                                                                        \
    ((s16)((s16)((s16)(high_) << 2) & ~0x03) | (s16)((s16)((s16)(low_) >> 6) & 0x03))

// Shinkansen train controller extension report
#define MAKE_TR_BUTTON MAKE_CL_BUTTON

// Balance Board extension report
#define MAKE_BL_WEIGHT(high_, low_) ((u16)((u16)((high_) << 8) & 0xff00) | (u16)((low_)&0x00ff))

#define MAKE_BL_WEIGHT_UL MAKE_BL_WEIGHT
#define MAKE_BL_WEIGHT_UR MAKE_BL_WEIGHT
#define MAKE_BL_WEIGHT_DL MAKE_BL_WEIGHT
#define MAKE_BL_WEIGHT_DR MAKE_BL_WEIGHT

// Vitality Sensor (VSM) extension report
#define MAKE_VS_SET_0(high_, low_) ((u16)((u16)((u16)(high_) << 2) & 0xfffc) | (u16)((u16)((low_) >> 6) & 0x0003))
#define MAKE_VS_SET_1(high_, low_) ((u16)((u16)((u16)(high_) << 2) & 0xfffc) | (u16)((u16)((low_) >> 4) & 0x0003))
#define MAKE_VS_SET_2(high_, low_) ((u16)((u16)((u16)(high_) << 2) & 0xfffc) | (u16)((u16)((low_) >> 2) & 0x0003))
#define MAKE_VS_SET_3(high_, low_) ((u16)((u16)((u16)(high_) << 2) & 0xfffc) | (u16)((u16)((low_) >> 0) & 0x0003))
#define MAKE_VS_SET_4(high_, low_) ((u16)((u16)((u16)(high_) << 2) & 0xfffc) | (u16)((u16)((low_) >> 6) & 0x0003))

#define MAKE_VS_42(high_, low_) ((u16)((u16)((u16)((u16)(high_) << 4) & 0xf3f0)) | (u16)((u16)((low_) >> 2) & 0x000f))

#define MAKE_VS_44(byte_) ((u8)((u8)(byte_)&0x03))

// Motion Plus extension reports

// Motion Plus non-passthrough acc/gyro report
#define MAKE_MP_MAIN_STAT(high_, low_)                                                                                \
    ((u8)((u8)((u8)((high_) << 2) & 0x0c) | (u8)((u8)(low_)&0x03)) | WPAD_MPLS_STATUS_DATA_VALID)
#define MAKE_MP_MAIN_PITCH(high_, low_) (s16)((low_)&0x00ff) | (s16)((s16)((high_) << 6) & 0x3f00)
#define MAKE_MP_MAIN_YAW(high_, low_) (s16)((low_)&0x00ff) | (s16)((s16)((high_) << 6) & 0x3f00)
#define MAKE_MP_MAIN_ROLL(high_, low_) (s16)((low_)&0x00ff) | (s16)((s16)((high_) << 6) & 0x3f00)

// Motion Plus passthrough main acc/gyro report
#define CALC_MP_PT_MAIN_BUTTON(button_, cbBox_) (button_) |= (u16)((cbBox_)->base.button & 0x6000)
#define MAKE_MP_PT_MAIN_STAT(high_, low_)                                                                             \
    ((u8)((u8)((u8)((high_) << 2) & 0x0c) | (u8)((u8)(low_)&3)) | WPAD_MPLS_STATUS_DATA_VALID)
#define MAKE_MP_PT_MAIN_PITCH MAKE_MP_MAIN_PITCH
#define MAKE_MP_PT_MAIN_YAW MAKE_MP_MAIN_YAW
#define MAKE_MP_PT_MAIN_ROLL MAKE_MP_MAIN_ROLL

#define RECALC_MP_PT_MAIN_STAT(stat_, cbBox_) (stat_) |= (u8)((cbBox_)->stat & WPAD_MPLS_STATUS_EXTENSION_DATA_VALID)

// Motion Plus passthrough extension report
#define CALC_MP_PT_EXT_STAT(stat_, val_) (stat_) |= (u8)((u8)((val_)&0x01) | WPAD_MPLS_STATUS_EXTENSION_DATA_VALID)

// Motion Plus Nunchuk passthrough report
#define MAKE_MP_FS_ACC_X(cb_, high_, low_)                                                                            \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | ((s16)((s16)((low_) >> 3) & 0x02))) -                            \
     (s16)(cb_)->extConf.fs.acc0g.x)
#define MAKE_MP_FS_ACC_Y(cb_, high_, low_)                                                                            \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x03) | ((s16)((s16)((low_) >> 4) & 0x02))) -                            \
     (s16)(cb_)->extConf.fs.acc0g.y)
#define MAKE_MP_FS_ACC_Z(cb_, high_, low_)                                                                            \
    ((s16)((s16)((s16)((s16)(high_) << 2) & ~0x07) | ((s16)((s16)((low_) >> 5) & 0x06))) -                            \
     (s16)(cb_)->extConf.fs.acc0g.z)

#define CALC_MP_FS_BUTTON(button_, data_) (button_) |= (u16)((((u16)~(data_)) << 11) & WPAD_BUTTON_FS_ALL)

// Motion Plus Classic Controller passthrough report
#define MAKE_MP_CL_STICK_LX(val_) ((s16)((val_)&0x3e) << 4)
#define MAKE_MP_CL_STICK_LY(val_) ((s16)((val_)&0x3e) << 4)
#define MAKE_MP_CL_STICK_RX(high_, mid_, low_)                                                                        \
    ((s16)((s16)((s16)((s16)(high_) >> 3) & 0x18) | (s16)((s16)((s16)(mid_) >> 5) & 0x06) |                           \
           (s16)((s16)((s16)(low_) >> 7) & 0x01))                                                                     \
     << 5)
#define MAKE_MP_CL_STICK_RY(val_) ((s16)((val_)&0x1f) << 5)
#define MAKE_MP_CL_TRIGGER_L(high_, low_)                                                                             \
    ((u8)((u8)((u8)((high_) >> 2) & 0x18) | (u8)((u8)((low_) >> 5) & 0x07)) << 3)
#define MAKE_MP_CL_TRIGGER_R(val_) ((u8)((u8)(val_)&0x1f) << 3)
#define MAKE_MP_CL_BUTTON(high_, low_, up_, left_)                                                                    \
    ((u16)(((u16)((u16)(high_) << 8) & 0xfe00) | ((low_)&0xfc) | (((u16)(left_) << 1) & 0x02) | ((up_)&0x01)) ^      \
     WPAD_BUTTON_CL_ALL)

// Button report: the data reports have no extension or nearempty source of their own.
#define __parse_btn_data(cb_, status_, btnFormat_, data_, length_)                                                    \
    do {                                                                                                              \
        (status_)->button = MAKE_BUTTON((data_)[RPT_BTN1], (data_)[RPT_BTN0]);                                        \
                                                                                                                      \
        if ((btnFormat_) == BTN_FORMAT_STANDARD)                                                                      \
            (cb_)->info.nearempty = (u8)(((data_)[RPT_BTN0] & 0x80) >> 7);                                            \
        else if ((btnFormat_) == BTN_FORMAT_INTERLEAVED)                                                              \
            (cb_)->info.nearempty = FALSE;                                                                            \
    } while (0)

/*******************************************************************************
 * types
 */

typedef u8 ChecksumType;
enum ChecksumType_et {
    CHECKSUM_SIMPLE_SUM,
    CHECKSUM_CRC32,
};

typedef u8 MplsConfigDataType;
enum MplsConfigDataType_et {
    MPLS_CALIB_TYPE_HIGH,
    MPLS_CALIB_TYPE_LOW,
};

enum {
    // Dummy button formats (for use in the __parse_btn_data macro)
    BTN_FORMAT_STANDARD = 0,
    BTN_FORMAT_INTERLEAVED = 1,

    // Accelerometer data format
    ACC_FORMAT_STANDARD = 0,
    ACC_FORMAT_INTERLEAVED0 = 1,
    ACC_FORMAT_INTERLEAVED1 = 2,
};

typedef void InputReportParseFunction(u8 chan, u8* hidReport, void* rxBuffer);

/*******************************************************************************
 * local function declarations
 */

static void __wpadAbortInitExtension(WPADChannel chan, WPADResult result);
static void __wpadGetDevConfig(WPADChannel chan, WPADResult result);
static BOOL __wpadCheckCalibration(u8* data, u8 checksumOffset, ChecksumType checksumType);
static void __wpadGetFsConfig(WPADChannel chan, u8* config);
static void __wpadGetClConfig(WPADChannel chan, u8* config);
static void __wpadGetMpConfig(WPADChannel chan, u8* config, MplsConfigDataType type);
static void __wpadGetExtConfig(WPADChannel chan, WPADResult result);
static void __wpadGetExtConfig2(WPADChannel chan, WPADResult result);
static BOOL __wpadIsExtEncryptMain(u8 type);
static void __wpadGetExtType(WPADChannel chan, WPADResult result);
static void __wpadGetExtType2(WPADChannel chan, WPADResult result);
static void __wpadGetGameInfo(WPADChannel chan, WPADResult result, u8 index);
static void __wpadInitExtension(WPADChannel chan);
static void __wpadInvertRxBuffer(u8 chan);
static void* __wpadGetWorkRxBuffer(u8 chan);
static void* __wpadGetLastRxBuffer(u8 chan);
static void __wpadCheckDataFormat(u8 chan, u8 rep_id, void* data);

static void __a1_20_status_report(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_21_user_data(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_22_ack(u8 chan, u8* hidReport, void* rxBuffer);
static void __parse_dpd_data(WPADChannel chan, WPADStatus** status, u8 dpdCommand, u8* data, u8 length);
static void __parse_dpdex_data(WPADChannel chan, WPADStatusEx** statusEx, u8 objIndex, u8* data, u8 length);
static void __parse_acc_data(WPADChannel chan, WPADStatus** status, u8 accFormat, u8* data, u8 length);
static s16 __clamp(s16 x, s16 low, s16 high);
static void __parse_fs_data(WPADChannel chan, WPADFSStatus** fsStatus, u8 fsFormat, u8* data, u8 length);
static void __parse_cl_data(WPADChannel chan, WPADCLStatus** clStatus, u8 clFormat, u8* data, u8 length);
static void __parse_bk_data(WPADChannel chan, WPADBKStatus** bkStatus, u8 bkFormat, u8* data, u8 length);
static void __parse_tr_data(WPADChannel chan, WPADTRStatus** trStatus, u8 trFormat, u8* data, u8 length);
static void __parse_bl_data(WPADChannel chan, WPADBLStatus** blStatus, u8 blFormat, u8* data, u8 length);
static void __parse_vs_data(WPADChannel chan, WPADVSStatus** vsStatus, u8 vsFormat, u8* data, u8 length);
static void __parse_mp_data(WPADChannel chan, WPADMPStatus** mpStatus, u8 mpFormat, u8* data, u8 length);
static void __parse_ext_data(WPADChannel chan, void* parseBuf, u8 dataFormat, u8* data, u8 length);
static void __a1_30_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_31_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_32_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_33_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_34_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_35_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_36_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_37_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_3d_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_3e_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_3f_data_type(u8 chan, u8* hidReport, void* rxBuffer);
static void __a1_unused_report(u8 chan, u8* hidReport, void* rxBuffer);
static void __wpadCertReset(WPADChannel chan);

/*******************************************************************************
 * variables
 */

// .rodata

// Extension bytes of a report that has no extension behind it (all 0xFF, or all 0x00).
static const u8 _cExtInvalidData[RPT_MAX_SIZE] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
};

static const u8 _cExtInvalidData2[RPT_MAX_SIZE] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// .data

// Parser of each input report id from 0x20 on; the ids without a parser point at the empty function.
static InputReportParseFunction* __a1_input_reports_array[] = {
    &__a1_20_status_report,
    &__a1_21_user_data,
    &__a1_22_ack,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_30_data_type,
    &__a1_31_data_type,
    &__a1_32_data_type,
    &__a1_33_data_type,
    &__a1_34_data_type,
    &__a1_35_data_type,
    &__a1_36_data_type,
    &__a1_37_data_type,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_unused_report,
    &__a1_3d_data_type,
    &__a1_3e_data_type,
    &__a1_3f_data_type,
};

// .bss: pointer calibration derived from the stored sensor bar reference points (__wpadGetDevConfig)
static f32 _wpadCalibrationX[WPAD_MAX_CONTROLLERS];
static f32 _wpadCalibrationY[WPAD_MAX_CONTROLLERS];
static f32 _wpadCenterX[WPAD_MAX_CONTROLLERS];
static f32 _wpadCenterY[WPAD_MAX_CONTROLLERS];
static f32 _wpadRolag[WPAD_MAX_CONTROLLERS];

// .sbss: per channel, the extension type and mode read during initialisation, the second (Motion Plus
// passthrough) type, whether the Classic Controller is a compatible device without right stick and triggers, and
// the number of initialisation retries.
static u8 _wpadDevType[WPAD_MAX_CONTROLLERS];
static u8 _wpadDevMode[WPAD_MAX_CONTROLLERS];
static u8 _wpadDevType2[WPAD_MAX_CONTROLLERS];
static u8 _wpadDevType2Sub[WPAD_MAX_CONTROLLERS];
static u8 _wpadCLCompt[WPAD_MAX_CONTROLLERS];
static u8 _wpadExtInitRetryCnt[WPAD_MAX_CONTROLLERS];

/*******************************************************************************
 * functions
 */

// Command callback of the extension initialisation: on failure drops the queued commands and retries or reports an
// unusable extension.
// 0x8037F7B0
static void __wpadAbortInitExtension(WPADChannel chan, WPADResult result) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    if (result == WPAD_ESUCCESS)
        return;

    WPADiClearQueue(&cb->extCmdQueue);
    cb->extState = WPAD_STATE_EXT_UNINITIALIZED;

    s32 devType;
    if (result == WPAD_ENODEV) {
        devType = WPAD_DEV_NONE;
    } else if (cb->info.attach) {
        if (_wpadExtInitRetryCnt[chan]++ < 32) {
            __wpadInitExtension(chan);
            return;
        } else {
            devType = WPAD_DEV_NOT_SUPPORTED;
        }
    } else {
        WPADiSendSetReportType(&cb->extCmdQueue, cb->dataFormat, cb->savePower, NULL);
        return;
    }

    cb->devType = devType;
    cb->savedDevType = cb->devType;
    cb->extWasDisconnected = FALSE;

    if (cb->extensionCallback)
        (*cb->extensionCallback)(chan, devType);
}

// Read-data callback of the controller's calibration memory: sets the defaults, then reads the pointer sensor and
// accelerometer calibration blocks and derives the pointer calibration (offset, centre, roll) from them.
// 0x8037F950
static void __wpadGetDevConfig(WPADChannel chan, WPADResult result) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];
    u8* data = cb->wmReadDataPtr;

    u8 checksum;
    u8 i;
    int j;
    int index;

    f32 x, y;
    f32 x_atan, y_atan;

    DPDObject obj[WPAD_DPD_MAX_OBJECTS];
    f32 a[WPAD_DPD_MAX_OBJECTS];
    f32 b[WPAD_DPD_MAX_OBJECTS];
    f32 c[WPAD_DPD_MAX_OBJECTS];
    f32 d[WPAD_DPD_MAX_OBJECTS];
    s16 defaultDpdX[WPAD_DPD_MAX_OBJECTS] = {127, 896, 896, 127};
    s16 defaultDpdY[WPAD_DPD_MAX_OBJECTS] = {93, 93, 674, 674};

    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
        cb->devConf.obj[i].x = (s16)defaultDpdX[i];
        cb->devConf.obj[i].y = (s16)defaultDpdY[i];
        cb->devConf.obj[i].size = cb->defaultDpdSize;
        cb->devConf.obj[i].traceId = i;
    }

    cb->devConf.acc0g.x = 530;
    cb->devConf.acc0g.y = 530;
    cb->devConf.acc0g.z = 530;

    cb->devConf.acc1g.x = 636;
    cb->devConf.acc1g.y = 636;
    cb->devConf.acc1g.z = 636;

    cb->devConf.volume = 0;
    cb->devConf.motor = 0;

    if (result != WPAD_ESUCCESS)
        return;

    if (cb->oldFw == 0) {
        for (i = 0; i < WPAD_MAX_CONFIG_BLOCKS; ++i) {
            checksum = 0;
            index = i * WPAD_DPD_CONFIG_BLOCK_SIZE;

            for (j = index; j < index + WPAD_DPD_CONFIG_BLOCK_CHECKSUM; ++j)
                checksum += data[j];

            checksum += WPAD_CONFIG_BLOCK_CHECKSUM_BIAS;
            if (checksum != data[index + WPAD_DPD_CONFIG_BLOCK_CHECKSUM])
                continue;

            obj[0].x = MAKE_DPD_BASIC_X1(data[index + 2], data[index + 0]);
            obj[0].y = MAKE_DPD_BASIC_Y1(data[index + 2], data[index + 1]);
            obj[0].size = cb->defaultDpdSize;
            obj[0].traceId = 0;

            obj[1].x = MAKE_DPD_BASIC_X2(data[index + 2], data[index + 3]);
            obj[1].y = MAKE_DPD_BASIC_Y2(data[index + 2], data[index + 4]);
            obj[1].size = cb->defaultDpdSize;
            obj[1].traceId = 1;

            obj[2].x = MAKE_DPD_BASIC_X1(data[index + 7], data[index + 5]);
            obj[2].y = MAKE_DPD_BASIC_Y1(data[index + 7], data[index + 6]);
            obj[2].size = cb->defaultDpdSize;
            obj[2].traceId = 2;

            obj[3].x = MAKE_DPD_BASIC_X2(data[index + 7], data[index + 8]);
            obj[3].y = MAKE_DPD_BASIC_Y2(data[index + 7], data[index + 9]);
            obj[3].size = cb->defaultDpdSize;
            obj[3].traceId = 3;

            for (j = 0; j < WPAD_DPD_MAX_OBJECTS; ++j) {
                if (obj[j].x < 0x200 && obj[j].y < 0x180) {
                    cb->devConf.obj[DPD_CFG_OBJ_BL].x = obj[j].x;
                    cb->devConf.obj[DPD_CFG_OBJ_BL].y = obj[j].y;
                    cb->devConf.obj[DPD_CFG_OBJ_BL].size = obj[j].size;
                    cb->devConf.obj[DPD_CFG_OBJ_BL].traceId = obj[j].traceId;
                }

                if (obj[j].x > 0x200 && obj[j].y < 0x180) {
                    cb->devConf.obj[DPD_CFG_OBJ_BR].x = obj[j].x;
                    cb->devConf.obj[DPD_CFG_OBJ_BR].y = obj[j].y;
                    cb->devConf.obj[DPD_CFG_OBJ_BR].size = obj[j].size;
                    cb->devConf.obj[DPD_CFG_OBJ_BR].traceId = obj[j].traceId;
                }

                if (obj[j].x > 0x200 && obj[j].y > 0x180) {
                    cb->devConf.obj[DPD_CFG_OBJ_TR].x = obj[j].x;
                    cb->devConf.obj[DPD_CFG_OBJ_TR].y = obj[j].y;
                    cb->devConf.obj[DPD_CFG_OBJ_TR].size = obj[j].size;
                    cb->devConf.obj[DPD_CFG_OBJ_TR].traceId = obj[j].traceId;
                }

                if (obj[j].x < 0x200 && obj[j].y > 0x180) {
                    cb->devConf.obj[DPD_CFG_OBJ_TL].x = obj[j].x;
                    cb->devConf.obj[DPD_CFG_OBJ_TL].y = obj[j].y;
                    cb->devConf.obj[DPD_CFG_OBJ_TL].size = obj[j].size;
                    cb->devConf.obj[DPD_CFG_OBJ_TL].traceId = obj[j].traceId;
                }
            }

            break;
        }
    }

    x = y = 0.0f;
    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
        a[i] = cb->devConf.obj[i].x;
        b[i] = cb->devConf.obj[i].y;
        x += cb->devConf.obj[i].x - defaultDpdX[i];
        y += cb->devConf.obj[i].y - defaultDpdY[i];
    }

    x = x / 4.0f;
    y = y / 4.0f;

    // The constants are the sensor's field of view: the nominal centre offsets in sensor pixels and the focal
    // lengths; their derivation is not known.
    x_atan = (f32)atan((x + 126.5f) / 1332.5f) - (f32)atan(0.09493433684110641);
    y_atan = (f32)atan((y + 93.0f) / 1337.4f) - (f32)atan(0.06953790783882141);

    _wpadCalibrationX[chan] = (f32)tan(x_atan) * -1.0f * 1332.5f;
    _wpadCalibrationY[chan] = (f32)tan(y_atan) * -1.0f * 1337.4f;
    _wpadCenterX[chan] = _wpadCenterY[chan] = 0.0f;

    for (i = 0; i < WPAD_MAX_CONTROLLERS; ++i) {
        a[i] += _wpadCalibrationX[chan];
        b[i] += _wpadCalibrationY[chan];

        _wpadCenterX[chan] += a[i];
        _wpadCenterY[chan] += b[i];
    }

    _wpadCenterX[chan] = _wpadCenterX[chan] / 4.0f;
    _wpadCenterY[chan] = _wpadCenterY[chan] / 4.0f;

    _wpadRolag[chan] = 0;

    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
        c[i] = atan((b[i] - _wpadCenterY[chan]) / (a[i] - _wpadCenterX[chan]));
        d[i] = atan((defaultDpdY[i] - 383.5f) / (defaultDpdX[i] - 511.5f));

        _wpadRolag[chan] += c[i] - d[i];
    }

    _wpadRolag[chan] = _wpadRolag[chan] / 4.0f;

    for (i = 0; i < WPAD_MAX_CONFIG_BLOCKS; ++i) {
        checksum = 0;
        index = i * WPAD_DEV_CONFIG_BLOCK_SIZE;
        if (cb->oldFw == 0)
            index += WPAD_DPD_CONFIG_BLOCK_SIZE * WPAD_MAX_CONFIG_BLOCKS;

        for (j = index; j < index + WPAD_DEV_CONFIG_BLOCK_CHECKSUM; ++j)
            checksum += data[j];

        checksum += WPAD_CONFIG_BLOCK_CHECKSUM_BIAS;

        if (checksum != data[index + WPAD_DEV_CONFIG_BLOCK_CHECKSUM])
            continue;

        cb->devConf.acc0g.x = MAKE_DEV_CONFIG_ACC_X(data[index + 0], data[index + 3]);
        cb->devConf.acc0g.y = MAKE_DEV_CONFIG_ACC_Y(data[index + 1], data[index + 3]);
        cb->devConf.acc0g.z = MAKE_DEV_CONFIG_ACC_Z(data[index + 2], data[index + 3]);

        cb->devConf.acc1g.x = MAKE_DEV_CONFIG_ACC_X(data[index + 4], data[index + 7]);
        cb->devConf.acc1g.y = MAKE_DEV_CONFIG_ACC_Y(data[index + 5], data[index + 7]);
        cb->devConf.acc1g.z = MAKE_DEV_CONFIG_ACC_Z(data[index + 6], data[index + 7]);

        cb->devConf.volume = MAKE_DEV_CONFIG_VOLUME(data[index + 8]);
        cb->devConf.motor = MAKE_DEV_CONFIG_MOTOR(data[index + 8]);

        break;
    }
}

// Verifies a calibration block: either the byte sum (with the two complementary check bytes) or a CRC32.
// 0x803803B0
static BOOL __wpadCheckCalibration(u8* data, u8 checksumOffset, ChecksumType checksumType) {
    BOOL success = FALSE;
    u32 crc = 0;

    u8 i;
    if (checksumType == CHECKSUM_SIMPLE_SUM) {
        for (i = 0; i < checksumOffset; ++i)
            crc += data[i];

        if ((u8)(crc + 0x55) == data[checksumOffset] && (u8)(crc + 0xaa) == data[checksumOffset + 1]) {
            success = TRUE;
        }
    } else {
        crc = OSCalcCRC32(data, checksumOffset);

        if (crc == *(u32*)&data[checksumOffset])
            success = TRUE;
    }

    return success;
}

// Stores the Nunchuk calibration block (accelerometer 0g/1g, stick limits and, if not yet calibrated, centre).
static void __wpadGetFsConfig(WPADChannel chan, u8* config) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    cb->extConf.fs.acc0g.x = MAKE_DEV_CONFIG_ACC_X(config[0], config[3]);
    cb->extConf.fs.acc0g.y = MAKE_DEV_CONFIG_ACC_Y(config[1], config[3]);
    cb->extConf.fs.acc0g.z = MAKE_DEV_CONFIG_ACC_Z(config[2], config[3]);

    cb->extConf.fs.acc1g.x = MAKE_DEV_CONFIG_ACC_X(config[4], config[7]);
    cb->extConf.fs.acc1g.y = MAKE_DEV_CONFIG_ACC_Y(config[5], config[7]);
    cb->extConf.fs.acc1g.z = MAKE_DEV_CONFIG_ACC_Z(config[6], config[7]);

    cb->extConf.fs.stick.xMax = (s8)config[8];
    cb->extConf.fs.stick.xMin = (s8)config[9];
    cb->extConf.fs.stick.yMax = (s8)config[11];
    cb->extConf.fs.stick.yMin = (s8)config[12];

    if (!cb->calibrated) {
        cb->extConf.fs.stick.x = (s8)config[10];
        cb->extConf.fs.stick.y = (s8)config[13];
    }
}

// Stores the Classic Controller calibration block (stick limits and, if not yet calibrated, centres and triggers).
// 0x803804F0
static void __wpadGetClConfig(WPADChannel chan, u8* config) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    cb->extConf.cl.lstk.xMax = (s8)config[0];
    cb->extConf.cl.lstk.xMin = (s8)config[1];
    cb->extConf.cl.lstk.yMax = (s8)config[3];
    cb->extConf.cl.lstk.yMin = (s8)config[4];
    cb->extConf.cl.rstk.xMax = (s8)config[6];
    cb->extConf.cl.rstk.xMin = (s8)config[7];
    cb->extConf.cl.rstk.yMax = (s8)config[9];
    cb->extConf.cl.rstk.yMin = (s8)config[10];

    if (!cb->calibrated) {
        cb->extConf.cl.lstk.x = (s8)config[2];
        cb->extConf.cl.lstk.y = (s8)config[5];
        cb->extConf.cl.rstk.x = (s8)config[8];
        cb->extConf.cl.rstk.y = (s8)config[11];

        cb->extConf.cl.triggerL = config[12];
        cb->extConf.cl.triggerR = config[13];
    }

    return;
}

// Stores one range (high or low speed) of the Motion Plus calibration block.
static void __wpadGetMpConfig(WPADChannel chan, u8* config, MplsConfigDataType type) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADMplsCalibration* calib = type == MPLS_CALIB_TYPE_HIGH ? &cb->extConf.mpls.high : &cb->extConf.mpls.low;

    calib->pitchZero = MAKE_MP_CONFIG_ZERO_VALUE(config[4], config[5]);
    calib->yawZero = MAKE_MP_CONFIG_ZERO_VALUE(config[0], config[1]);
    calib->rollZero = MAKE_MP_CONFIG_ZERO_VALUE(config[2], config[3]);

    calib->degrees = config[12] * 6;
    if (calib->degrees == 0)
        calib->degrees = 91;

    calib->pitchScale = MAKE_MP_CONFIG_SCALE_VALUE(config[10], config[11]);
    calib->yawScale = MAKE_MP_CONFIG_SCALE_VALUE(config[6], config[7]);
    calib->rollScale = MAKE_MP_CONFIG_SCALE_VALUE(config[8], config[9]);

    RECALC_MP_CONFIG_SCALE_VALUE(calib->pitchScale);
    RECALC_MP_CONFIG_SCALE_VALUE(calib->yawScale);
    RECALC_MP_CONFIG_SCALE_VALUE(calib->rollScale);
}

// Read-data callback of the extension calibration (register 0x20): applies the stored calibration of the
// identified extension and reports the extension to the application.
// 0x803805B0
static void __wpadGetExtConfig(WPADChannel chan, WPADResult result) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    u8* data = cb->wmReadDataPtr;

    if (!cb->info.attach) {
        cb->devType = _wpadDevType[chan] = WPAD_DEV_CORE;
        cb->devMode = _wpadDevMode[chan] = WPAD_DEV_MODE_NORMAL;

        return;
    }

    switch (result) {
    case WPAD_ENODEV:
        cb->devType = WPAD_DEV_NONE;
        cb->savedDevType = cb->devType;
        cb->extWasDisconnected = FALSE;
        break;

    case WPAD_ESUCCESS:
        cb->devType = _wpadDevType[chan];
        break;

    default:
        cb->devType = WPAD_DEV_NOT_SUPPORTED;
        cb->savedDevType = cb->devType;
        cb->extWasDisconnected = FALSE;
        break;
    }

    cb->devMode = _wpadDevMode[chan];

    if (cb->devType == WPAD_DEV_FS) {
        cb->extConf.fs.acc0g.x = cb->extConf.fs.acc0g.y = cb->extConf.fs.acc0g.z = 512;

        cb->extConf.fs.acc1g.x = cb->extConf.fs.acc1g.y = cb->extConf.fs.acc1g.z = 716;

        if (__wpadCheckCalibration(&data[0], 14, CHECKSUM_SIMPLE_SUM))
            __wpadGetFsConfig(chan, &data[0]);
        else if (__wpadCheckCalibration(&data[16], 14, CHECKSUM_SIMPLE_SUM))
            __wpadGetFsConfig(chan, &data[16]);
    } else if (cb->devType == WPAD_DEV_CLASSIC) {
        if (__wpadCheckCalibration(&data[0], 14, CHECKSUM_SIMPLE_SUM))
            __wpadGetClConfig(chan, &data[0]);
        else
            __wpadGetClConfig(chan, &data[16]);
    } else if (cb->devType == WPAD_DEV_MOTION_PLUS || cb->devType == WPAD_DEV_MPLS_PT_FS ||
               cb->devType == WPAD_DEV_MPLS_PT_CLASSIC || cb->devType == WPAD_DEV_MPLS_PT_FUTURE) {
        cb->noParseMplsCount = 5;

        cb->extConf.mpls.high.pitchZero = cb->extConf.mpls.high.yawZero = cb->extConf.mpls.high.rollZero = 8192.0f;
        cb->extConf.mpls.high.pitchScale = cb->extConf.mpls.high.yawScale = cb->extConf.mpls.high.rollScale = 5333.0f;
        cb->extConf.mpls.high.degrees = 1200;

        cb->extConf.mpls.low.pitchZero = cb->extConf.mpls.low.yawZero = cb->extConf.mpls.low.rollZero = 8192.0f;
        cb->extConf.mpls.low.pitchScale = cb->extConf.mpls.low.yawScale = cb->extConf.mpls.low.rollScale = 5400.0f;
        cb->extConf.mpls.low.degrees = 270;

        cb->extConf.mpls.calibID = -1;
        cb->extConf.mpls.calibCRC = -1;

        u8 saveCRC[sizeof(u16)];
        saveCRC[0] = data[14];
        saveCRC[1] = data[15];

        memcpy(&data[14], &data[16], 14);

        data[28] = saveCRC[0];
        data[29] = saveCRC[1];

        if (__wpadCheckCalibration(data, 28, CHECKSUM_CRC32)) {
            __wpadGetMpConfig(chan, &data[0], MPLS_CALIB_TYPE_HIGH);
            __wpadGetMpConfig(chan, &data[14], MPLS_CALIB_TYPE_LOW);

            cb->extConf.mpls.calibID = MAKE_MPLS_CONFIG_ID(data[13], data[27]);

            cb->extConf.mpls.calibCRC = OSCalcCRC32(data, 28);
        }

        cb->certState = WPAD_STATE_CERT_PROBE_X;

        if (cb->lastMplsCalibID == cb->extConf.mpls.calibID && cb->lastMplsCalibCRC == cb->extConf.mpls.calibCRC) {
            if (cb->certMayVerifyByCalibBlock == TRUE) {
                cb->certValidityStatus = WPAD_CERT_VALID;
                cb->certState = WPAD_STATE_CERT_SUCCESS;
            }
        } else {
            cb->certMayVerifyByCalibBlock = FALSE;
        }

        if (cb->certMayVerifyByCalibBlock != TRUE && cb->certProbeStartingValue >= 14) {
            cb->devType = _wpadDevType[chan] = WPAD_DEV_NOT_SUPPORTED;
        }

        cb->lastMplsCalibID = cb->extConf.mpls.calibID;
        cb->lastMplsCalibCRC = cb->extConf.mpls.calibCRC;
    } else if (cb->devType == WPAD_DEV_BALANCE_CHECKER) {
        if (cb->wmReadLength == 1)
            return;
    }

    if (cb->extensionCallback)
        (*cb->extensionCallback)(chan, cb->devType);

    cb->cmdBlkCallback = NULL;
}

// Read-data callback of the second extension read (register 0x40): the Nunchuk calibration behind a Motion Plus.
// 0x80380DE0
static void __wpadGetExtConfig2(WPADChannel chan, WPADResult result) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    u8* data = cb->wmReadDataPtr;

    if (!cb->hasReadExtType2)
        return;

    if (result == WPAD_ESUCCESS) {
        if (_wpadDevType2[chan] == 0) {
            cb->extConf.fs.acc0g.x = cb->extConf.fs.acc0g.y = cb->extConf.fs.acc0g.z = 512;

            cb->extConf.fs.acc1g.x = cb->extConf.fs.acc1g.y = cb->extConf.fs.acc1g.z = 716;

            if (__wpadCheckCalibration(data, 14, CHECKSUM_SIMPLE_SUM)) {
                __wpadGetFsConfig(chan, data);
                cb->parseMPState = 4;
            } else {
                if (cb->parseMPState == 3)
                    cb->parseMPState += 3;
                else
                    cb->parseMPState = 4;
            }
        } else {
            cb->parseMPState = 4;
        }
    } else if (result == WPAD_ETRANSFER) {
        cb->parseMPState = 2;
    }
}

// Whether the extension type uses the encrypted handshake of the first-party extensions.
// 0x80380FB0
static BOOL __wpadIsExtEncryptMain(u8 devType) {
    // WPAD_DEV_TAIKO is not in the list.
    if (devType == WPAD_DEV_FS || devType == WPAD_DEV_CLASSIC || devType == WPAD_DEV_BALANCE_CHECKER ||
        devType == WPAD_DEV_GUITAR || devType == WPAD_DEV_DRUM || devType == WPAD_DEV_TURNTABLE ||
        devType == WPAD_DEV_VSM || devType == WPAD_DEV_BULK_1 || devType == WPAD_DEV_BULK_2 ||
        devType == WPAD_DEV_BULK_3 || devType == WPAD_DEV_BULK_4 || devType == WPAD_DEV_BULK_5 ||
        devType == WPAD_DEV_BULK_6 || devType == WPAD_DEV_BULK_7 || devType == WPAD_DEV_BULK_8) {
        return TRUE;
    } else {
        return FALSE;
    }
}

// Read-data callback of the extension identification (registers 0xF0, 0xFA): decides the extension type and mode
// from the id bytes and either reports unsupported extensions or starts the encryption setup and the calibration
// read.
// 0x80381000
static void __wpadGetExtType(WPADChannel chan, WPADResult result) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADCmdQueue* queue = &cb->extCmdQueue;
    u8* data = cb->wmReadDataBuf;

    if (result == WPAD_ESUCCESS) {
        if (!cb->info.attach) {
            cb->devType = _wpadDevType[chan] = WPAD_DEV_CORE;
            cb->devMode = _wpadDevMode[chan] = WPAD_DEV_MODE_NORMAL;

            return;
        }

        if (memcmp(data, _cExtInvalidData, 16) == 0 || (data[12] == 0 && data[13] == 0)) {
            _wpadDevType[chan] = WPAD_DEV_NOT_SUPPORTED;
            _wpadDevMode[chan] = WPAD_DEV_MODE_NORMAL;
        } else {
            _wpadCLCompt[chan] = FALSE;
            _wpadDevMode[chan] = data[14];

            switch (data[15]) {
            case 0:
                _wpadDevType[chan] = WPAD_DEV_FS;
                break;

            case 1:
                _wpadDevType[chan] = WPAD_DEV_CLASSIC;
                break;

            case 2:
                _wpadDevType[chan] = WUDIsLinkedWBC() ? WPAD_DEV_BALANCE_CHECKER : WPAD_DEV_FUTURE;
                break;

            case 16:
                _wpadDevType[chan] = WPADIsEnabledTRN() ? WPAD_DEV_TRAIN : WPAD_DEV_FUTURE;
                break;

            case 17:
                _wpadDevType[chan] = WPADIsEnabledTKO() ? WPAD_DEV_TAIKO : WPAD_DEV_FUTURE;
                break;

            case 3:
                if (__OSInIPL) {
                    _wpadDevType[chan] = WPAD_DEV_CLASSIC;
                    _wpadDevMode[chan] = WPAD_DEV_MODE_CLASSIC_REDUCED;
                    _wpadCLCompt[chan] = TRUE;
                } else {
                    switch (data[10]) {
                    case 0:
                        _wpadDevType[chan] = WPADIsEnabledGTR() ? WPAD_DEV_GUITAR : WPAD_DEV_FUTURE;
                        break;

                    case 1:
                        _wpadDevType[chan] = WPADIsEnabledDRM() ? WPAD_DEV_DRUM : WPAD_DEV_FUTURE;
                        break;

                    case 3:
                        _wpadDevType[chan] = WPADIsEnabledTBL() ? WPAD_DEV_TURNTABLE : WPAD_DEV_FUTURE;
                        break;

                    case 4:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_1 : WPAD_DEV_FUTURE;
                        break;

                    case 5:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_2 : WPAD_DEV_FUTURE;
                        break;

                    case 6:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_3 : WPAD_DEV_FUTURE;
                        break;

                    case 7:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_4 : WPAD_DEV_FUTURE;
                        break;

                    case 8:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_5 : WPAD_DEV_FUTURE;
                        break;

                    case 9:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_6 : WPAD_DEV_FUTURE;
                        break;

                    case 10:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_7 : WPAD_DEV_FUTURE;
                        break;

                    case 11:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_8 : WPAD_DEV_FUTURE;
                        break;

                    default:
                        _wpadDevType[chan] = WPAD_DEV_FUTURE;
                        break;
                    }
                }

                break;

            case 4:
                if (WPADIsEnabledVSM()) {
                    _wpadDevType[chan] = WPAD_DEV_VSM;
                    cb->currPwmDuty = 0;
                } else {
                    _wpadDevType[chan] = WPAD_DEV_FUTURE;
                }

                break;

            case 5:
                switch (data[14]) {
                case 4:
                case 5:
                case 7:
                    _wpadDevType[chan] = WPAD_DEV_MOTION_PLUS;
                    break;

                default:
                    _wpadDevType[chan] = WPAD_DEV_FUTURE;
                    break;
                }

                cb->hasReadExtType2 = FALSE;
                cb->parseMPState = 0;
                cb->field_0x93C = WPAD_DEV_NONE;

                _wpadDevType2[chan] = data[9];
                _wpadDevType2Sub[chan] = data[8];

                cb->mplsUptimeMs = 0;

                break;

            default:
                _wpadDevType[chan] = WPAD_DEV_FUTURE;
                break;
            }
        }

        if (_wpadDevType[chan] == WPAD_DEV_CLASSIC &&
            (_wpadDevMode[chan] < WPAD_DEV_MODE_CLASSIC_REDUCED || _wpadDevMode[chan] > WPAD_DEV_MODE_CLASSIC_STANDARD)) {
            _wpadDevType[chan] = WPAD_DEV_NOT_SUPPORTED;
        }

        if (cb->extWasDisconnected && cb->savedDevType == _wpadDevType[chan]) {
            if (cb->calibrated)
                cb->calibrated = TRUE;
        } else {
            cb->calibrated = FALSE;
        }

        cb->savedDevType = _wpadDevType[chan];
        cb->extWasDisconnected = FALSE;

        if (_wpadDevType[chan] == WPAD_DEV_FUTURE || _wpadDevType[chan] == WPAD_DEV_NOT_SUPPORTED) {
            cb->devType = _wpadDevType[chan];
            cb->devMode = _wpadDevMode[chan];

            if (cb->extensionCallback)
                (*cb->extensionCallback)(chan, cb->devType);
        } else {
            if (_wpadDevType[chan] == WPAD_DEV_MOTION_PLUS || _wpadDevType[chan] == WPAD_DEV_MPLS_PT_FS ||
                _wpadDevType[chan] == WPAD_DEV_MPLS_PT_CLASSIC || _wpadDevType[chan] == WPAD_DEV_MPLS_PT_FUTURE) {
                __wpadCertReset(chan);
                cb->certProbeStartingValue = data[7];
            } else {
                if (__wpadIsExtEncryptMain(_wpadDevType[chan])) {
                    cb->extState = WPAD_STATE_EXT_ENCRYPTED;
                    WPADiCreateKey(chan);
                } else {
                    cb->extState = WPAD_STATE_EXT_ENCRYPTED_3RD;
                    WPADiCreateKeyFor3rd(chan);
                }

                // Encryption setup: initialise the extension, then write the key.
                WPADiSendWriteDataCmd(queue, 0xaa, WM_REG_EXTENSION_F0, &__wpadAbortInitExtension);
                WPADiSendWriteData(queue, &cb->key[0], 6, WM_REG_EXTENSION_40, &__wpadAbortInitExtension);
                WPADiSendWriteData(queue, &cb->key[6], 6, WM_REG_EXTENSION_40 + 6, &__wpadAbortInitExtension);
                WPADiSendWriteData(queue, &cb->key[12], 4, WM_REG_EXTENSION_40 + 12, &__wpadAbortInitExtension);

                if (_wpadDevType[chan] == WPAD_DEV_BALANCE_CHECKER) {
                    WPADiSendWriteDataCmd(queue, 0xaa, WM_REG_EXTENSION_CERT_CHALLENGE, &__wpadAbortInitExtension);
                    WPADiSendWriteDataCmd(queue, 0xaa, WM_REG_EXTENSION_CERT_CHALLENGE, &__wpadAbortInitExtension);
                    WPADiSendWriteDataCmd(queue, 0xaa, WM_REG_EXTENSION_CERT_CHALLENGE, &__wpadAbortInitExtension);
                }
            }

            WPADiSendReadData(queue, cb->wmReadDataBuf, WM_EXTENSION_CONFIG_SIZE, WM_REG_EXTENSION_CONFIG,
                              cb->extensionCallback);
        }
    } else {
        cb->devType = WPAD_DEV_NOT_SUPPORTED;
        cb->devMode = WPAD_DEV_MODE_NORMAL;
        cb->savedDevType = cb->devType;
        cb->extWasDisconnected = FALSE;
    }
}

// Read-data callback of the Motion Plus second extension type read (register 0xF6).
static void __wpadGetExtType2(WPADChannel chan, WPADResult result) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    u8* bufPtr = cb->wmReadDataPtr;

    if (!cb->hasReadExtType2)
        return;

    if (cb->parseMPState != 1)
        return;

    if (result != WPAD_ESUCCESS) {
        cb->parseMPState = 0;
        return;
    }

    cb->parseMPState = 2;
    cb->calibrated = FALSE;
    _wpadDevType2[chan] = bufPtr[3];
    _wpadDevType2Sub[chan] = bufPtr[2];
}

// Read-data callback of the controller's stored game information: keeps a block whose checksum is right and
// records for the block whether it was valid.
// 0x803816B0
static void __wpadGetGameInfo(WPADChannel chan, WPADResult result, u8 index) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    int i;

    u8* bufPtrRead = cb->wmReadDataPtr;
    u8* bufPtrCalc = cb->wmReadDataPtr;

    u8 crc = 0x00;

    if (result == WPAD_ESUCCESS) {
        for (i = 0; i < (int)offsetof(WPADMEMGameInfo, checkSum); ++i)
            crc += bufPtrCalc[i];

        crc += WPAD_CONFIG_BLOCK_CHECKSUM_BIAS;
        if (bufPtrRead[offsetof(WPADMEMGameInfo, checkSum)] == crc) {
            memcpy(&cb->gameInfo, bufPtrCalc, sizeof cb->gameInfo);
            cb->gameInfoErr[index] = WPAD_ESUCCESS;
        } else {
            cb->gameInfoErr[index] = WPAD_EINVAL;
        }
    } else {
        cb->gameInfoErr[index] = WPAD_EINVAL;
    }
}

// Starts the extension initialisation: queues the commands that make the extension report its type.
static void __wpadInitExtension(WPADChannel chan) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    u8 cmd = 0x00;

    WPADiClearQueue(&cb->extCmdQueue);

    WPADiSendSetReportType(&cb->extCmdQueue, cb->dataFormat, cb->savePower, &__wpadAbortInitExtension);

    cb->extState = WPAD_STATE_EXT_INITIALIZED;

    if (cb->isInitingMpls) {
        WPADiSendWriteDataCmd(&cb->extCmdQueue, cmd, WM_REG_EXTENSION_FB, &__wpadAbortInitExtension);
        WPADiSendReadData(&cb->extCmdQueue, cb->wmReadDataBuf, 16, WM_REG_EXTENSION_F0, &__wpadAbortInitExtension);
    } else {
        WPADiSendWriteDataCmd(&cb->extCmdQueue, 0x55, WM_REG_EXTENSION_F0, &__wpadAbortInitExtension);
        WPADiSendWriteDataCmd(&cb->extCmdQueue, cmd, WM_REG_EXTENSION_FB, &__wpadAbortInitExtension);
        WPADiSendReadData(&cb->extCmdQueue, &cb->wmReadDataBuf[10], 16 - 10, WM_REG_EXTENSION_F0 + 10,
                          &__wpadAbortInitExtension);
    }

    cb->isInitingMpls = FALSE;
}

// Switches the receive buffer that the next report is parsed into.
static void __wpadInvertRxBuffer(u8 chan) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    cb->rxBufIndex = cb->rxBufIndex != 0 ? 0 : 1;
}

// The receive buffer being filled by the current report.
static void* __wpadGetWorkRxBuffer(u8 chan) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    void* rxBuf = &cb->rxBufs[cb->rxBufIndex];

    return rxBuf;
}

// The receive buffer holding the previous report.
static void* __wpadGetLastRxBuffer(u8 chan) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    u32 lastIndex = cb->rxBufIndex != 0 ? 0 : 1;
    void* rxBuf = &cb->rxBufs[lastIndex];

    return rxBuf;
}

// Sets the error of the sample: the report id must be the one the channel's data format asks for.
// 0x80381860
static void __wpadCheckDataFormat(u8 chan, u8 rep_id, void* data) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = data;

    if ((rep_id == RPTID_DATA_BTN && cb->dataFormat == WPAD_FMT_CORE_BTN) ||
        (rep_id == RPTID_DATA_BTN_ACC && cb->dataFormat == WPAD_FMT_CORE_BTN_ACC) ||
        (rep_id == RPTID_DATA_BTN_EXT8 &&
         (cb->dataFormat == WPAD_FMT_FS_BTN || cb->dataFormat == WPAD_FMT_CLASSIC_BTN ||
          cb->dataFormat == WPAD_FMT_TRAIN)) ||
        (rep_id == RPTID_DATA_BTN_ACC_DPD12 && cb->dataFormat == WPAD_FMT_CORE_BTN_ACC_DPD) ||
        (rep_id == RPTID_DATA_BTN_EXT19 && cb->dataFormat == WPAD_FMT_BALANCE_CHECKER) ||
        (rep_id == RPTID_DATA_BTN_ACC_EXT16 &&
         (cb->dataFormat == WPAD_FMT_FS_BTN_ACC || cb->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC ||
          cb->dataFormat == WPAD_FMT_VSM || cb->dataFormat == WPAD_FMT_BULK)) ||
        (rep_id == RPTID_DATA_BTN_ACC_DPD10_EXT9 &&
         (cb->dataFormat == WPAD_FMT_FS_BTN_ACC_DPD || cb->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD ||
          cb->dataFormat == WPAD_FMT_GUITAR || cb->dataFormat == WPAD_FMT_DRUM ||
          cb->dataFormat == WPAD_FMT_TURNTABLE || cb->dataFormat == WPAD_FMT_TAIKO ||
          cb->dataFormat == WPAD_FMT_MOTION_PLUS)) ||
        (rep_id == RPTID_DATA_BTN_ACC_DPD18_1 && cb->dataFormat == WPAD_FMT_BTN_ACC_DPD_EXTENDED) ||
        (rep_id == RPTID_DATA_BTN_ACC_DPD18_2 && cb->dataFormat == WPAD_FMT_BTN_ACC_DPD_EXTENDED)) {
        status->err = WPAD_ESUCCESS;
    } else {
        status->err = WPAD_EINVAL;
    }
}

// Entry point of the receive path: parses one HID input report into the channel's work receive buffer and
// publishes the sample. Returns -1 for a report id outside the input range.
// 0x80381980
s32 WPADiHIDParser(u8 chan, u8* report) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    BOOL intrStatus;

    s32 ret = 0;
    u8* rxBuf;
    if (report[RPT_REPORT_ID] >= RPTID_IN_LO && report[RPT_REPORT_ID] <= RPTID_IN_HI) {
        intrStatus = OSDisableInterrupts();

        rxBuf = __wpadGetWorkRxBuffer(chan);

        if (report[RPT_REPORT_ID] != RPTID_DATA_BTN_ACC_DPD18_1 && report[RPT_REPORT_ID] != RPTID_DATA_BTN_ACC_DPD18_2) {
            memset(rxBuf, 0, WPAD_RX_DATASIZE);
        }

        __wpadCheckDataFormat(chan, report[RPT_REPORT_ID], rxBuf);

        (*__a1_input_reports_array[report[RPT_REPORT_ID] - RPTID_IN_LO])(chan, report, rxBuf);

        if (!cb->handshakeFinished)
            ((WPADStatus*)(rxBuf))->err = WPAD_EINVAL;

        ((WPADStatus*)(rxBuf))->dev = cb->devType;

        if (report[RPT_REPORT_ID] != RPTID_DATA_BTN_ACC_DPD18_1 && report[RPT_REPORT_ID] != RPTID_DATA_BTN_ACC_DPD18_2) {
            __wpadInvertRxBuffer(chan);
        }

        OSRestoreInterrupts(intrStatus);

        WPADiExcludeButton(chan);
        WPADiCopyOut(chan);
    } else {
        ret = -1;
    }

    return ret;
}

// Status report (0x20): updates the controller information (extension, LEDs, battery), starts or aborts the
// extension initialisation on an attach change and completes the pending status request.
// 0x80381AC0
static void __a1_20_status_report(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    BOOL intrStatus;
    BOOL currentlyHasExtension = cb->info.attach;

    intrStatus = OSDisableInterrupts();

    if (!cb->handshakeFinished) {
        OSRestoreInterrupts(intrStatus);
        return;
    }

    cb->info.attach = (hidReport[RPT20_FLAGS] & 0x02) >> 1;

    cb->info.lowBat = hidReport[RPT20_FLAGS] & 0x01;
    cb->info.led = (hidReport[RPT20_FLAGS] & 0xf0) >> 4;

    // Shipped bug: the mask and the shift of the next two statements are swapped. The protocol is always 0 and the
    // firmware keeps the upper nibble in place.
    cb->info.protocol = (hidReport[RPT20_PROTO_FW] & 0x0f) >> 4;
    cb->info.firmware = (hidReport[RPT20_PROTO_FW] & 0xf0) >> 0;

    cb->info.nearempty = (u8)((hidReport[RPT_BTN0] & 0x80) >> 7);
    cb->info.dpd = (hidReport[RPT20_FLAGS] & 0x08) >> 3;
    cb->info.speaker = (hidReport[RPT20_FLAGS] & 0x04) >> 2;

    if (cb->devType == WPAD_DEV_BALANCE_CHECKER) {
        cb->info.battery = cb->blcBattery;
    } else {
        if ((u8)hidReport[RPT20_BATTERY] >= 0x55)
            cb->info.battery = 4;
        else if ((u8)hidReport[RPT20_BATTERY] >= 0x44)
            cb->info.battery = 3;
        else if ((u8)hidReport[RPT20_BATTERY] >= 0x33)
            cb->info.battery = 2;
        else if ((u8)hidReport[RPT20_BATTERY] >= 0x03)
            cb->info.battery = 1;
        else
            cb->info.battery = 0;
    }

    WPADExtensionCallback extCB;
    if (cb->info.attach) {
        if (!currentlyHasExtension) {
            _wpadExtInitRetryCnt[chan] = 0;

            extCB = cb->extensionCallback;
            __wpadInitExtension(chan);

            cb->devType = WPAD_DEV_INITIALIZING;
            cb->devMode = WPAD_DEV_MODE_NORMAL;
            __wpadCertReset(chan);

            if (extCB)
                (*extCB)(chan, WPAD_DEV_INITIALIZING);
        }
    } else {
        cb->devType = WPAD_DEV_CORE;
        cb->devMode = WPAD_DEV_MODE_NORMAL;

        WPADiClearQueue(&cb->extCmdQueue);
        WPADiSendSetReportType(&cb->extCmdQueue, cb->dataFormat, cb->savePower, NULL);

        if (currentlyHasExtension) {
            cb->extWasDisconnected = TRUE;
            cb->reconnectExtMs = 300;
            __wpadCertReset(chan);

            if (cb->extensionCallback)
                (*cb->extensionCallback)(chan, WPAD_DEV_CORE);
        }
    }

    if (cb->infoOut) {
        memcpy(cb->infoOut, &cb->info, sizeof *cb->infoOut);
        cb->infoOut = NULL;
    }

    RETRIEVE_BUTTON_STATE(chan, status, rxBuffer, hidReport);

    if (cb->cmdBlkCallback && cb->statusReqBusy) {
        (*cb->cmdBlkCallback)(chan, WPAD_ESUCCESS);
        cb->cmdBlkCallback = NULL;
    }

    cb->statusReqBusy = FALSE;

    OSRestoreInterrupts(intrStatus);
}

// Read-data report (0x21): collects the data of a memory or register read and, once complete, dispatches it to the
// handler of the address that was read.
// 0x80381F00
static void __a1_21_user_data(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;
    BOOL intrStatus = OSDisableInterrupts();

    u16 addrLow;
    u16 readAddrLow;
    u16 readAddrHigh;
    s16 addrDiff;

    u8 errCode = (u8)hidReport[RPT21_SIZE_ERR] & 0x0f;
    if (errCode != 0) {
        cb->wmReadErr = -1;

        if (cb->cmdBlkCallback) {
            if (!cb->extensionCallback || cb->extensionCallback != cb->cmdBlkCallback)
                (*cb->cmdBlkCallback)(chan, WPAD_ETRANSFER);

            cb->cmdBlkCallback = NULL;
        }

        cb->status = WPAD_ESUCCESS;
    }

    u8 size = ((u8)((u8)hidReport[RPT21_SIZE_ERR] >> 4) & 0x0f) + 1;
    addrLow = (u16)((u16)((u16)hidReport[RPT21_ADDR0] << 8) & 0xff00) | (u16)((u16)((u16)hidReport[RPT21_ADDR1]) & 0x00ff);

    readAddrLow = cb->wmReadAddr & 0x0000ffff;
    readAddrHigh = (cb->wmReadAddr & 0xffff0000) >> 16;
    addrDiff = addrLow - readAddrLow;

    WPADResult cbRet;
    if (addrLow >= readAddrLow && addrLow <= readAddrLow + cb->wmReadLength) {
        if (errCode == 0) {
            memcpy(cb->wmReadDataPtr + addrDiff, &hidReport[RPT21_DATA], size);
        }

        if (readAddrLow + cb->wmReadLength == addrLow + size) {
            cbRet = cb->wmReadErr < 0 ? WPAD_CETRANSFER : WPAD_CESUCCESS;

            if (readAddrHigh == 0x04a4 &&
                (cb->extState == WPAD_STATE_EXT_ENCRYPTED || cb->extState == WPAD_STATE_EXT_ENCRYPTED_3RD)) {
                WPADiDecode(chan, cb->wmReadDataPtr, cb->wmReadLength, readAddrLow);
            }

            if ((cb->wmReadAddr == WM_ADDR_MEM_DEV_CONFIG_0 && cb->oldFw == 0) ||
                (cb->wmReadAddr == WM_ADDR_MEM_176C && cb->oldFw == 1)) {
                __wpadGetDevConfig(chan, cbRet);
            }

            if (cb->wmReadAddr == WM_REG_EXTENSION_CONFIG)
                __wpadGetExtConfig(chan, cbRet);

            if (cb->wmReadAddr == WM_REG_EXTENSION_F0 || cb->wmReadAddr == WM_REG_EXTENSION_FA) {
                __wpadGetExtType(chan, cbRet);
            }

            if (cb->wmReadAddr == WM_REG_EXTENSION_EXT_TYPE_2)
                __wpadGetExtType2(chan, cbRet);

            if (cb->wmReadAddr == WM_REG_EXTENSION_40)
                __wpadGetExtConfig2(chan, cbRet);

            if (cb->wmReadAddr == WM_REG_EXTENSION_F3) {
                if (cb->parseMPBuf == 3)
                    cb->parseMPState = 9;
                else if (cb->parseMPBuf == 4)
                    cb->parseMPState = 6;
            }

            if (cb->wmReadAddr == WM_ADDR_MEM_GAME_INFO_0)
                __wpadGetGameInfo(chan, cbRet, 0);

            if (cb->wmReadAddr == WM_ADDR_MEM_GAME_INFO_1)
                __wpadGetGameInfo(chan, cbRet, 1);

            if (cb->cmdBlkCallback) {
                (*cb->cmdBlkCallback)(chan, cbRet);
                cb->cmdBlkCallback = NULL;
            }

            cb->status = WPAD_ESUCCESS;
        }
    }

    RETRIEVE_BUTTON_STATE(chan, status, rxBuffer, hidReport);

    OSRestoreInterrupts(intrStatus);
}

// Acknowledge report (0x22): completes the command callback of the output report that was acknowledged.
// 0x80382270
static void __a1_22_ack(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;
    BOOL intrStatus = OSDisableInterrupts();

    RETRIEVE_BUTTON_STATE(chan, status, rxBuffer, hidReport);

    u8 ackedID = (u8)hidReport[RPT22_ACKED_RPT_ID];
    u8 err = (u8)hidReport[RPT22_ERR_CODE];

    WPADResult cbRet = err == 0 ? WPAD_CESUCCESS : WPAD_CETRANSFER;

    if (cb->lastReportId == ackedID) {
        if (cb->cmdBlkCallback) {
            (*cb->cmdBlkCallback)(chan, cbRet);
            cb->cmdBlkCallback = NULL;
        }

        cb->status = WPAD_ESUCCESS;
    }

    OSRestoreInterrupts(intrStatus);
}

// Decodes the pointer sensor objects of a basic or standard report and applies the calibration (offset and roll).
// 0x80382380
static void __parse_dpd_data(WPADChannel chan, WPADStatus** status, u8 dpdFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    if (cb->dpdBusy) {
        status[0]->err = WPAD_EINVAL;
        return;
    }

    u8 i;
    u8 a, b, c;
    if (dpdFormat == WPAD_DPD_STANDARD) {
        for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
            if (i * 3 + 2 < length) {
                a = ((u8*)(data + i * 3))[0];
                b = ((u8*)(data + i * 3))[1];
                c = ((u8*)(data + i * 3))[2];

                status[0]->obj[i].x = MAKE_DPD_STANDARD_X(c, a);
                status[0]->obj[i].y = MAKE_DPD_STANDARD_Y(c, b);
                status[0]->obj[i].size = MAKE_DPD_STANDARD_SIZE(c);
                RECALC_DPD_STANDARD_SIZE(status[0]->obj[i].size);

                if (status[0]->obj[i].size == 0 || status[0]->obj[i].x == WPAD_MAX_DPD_X ||
                    status[0]->obj[i].y == WPAD_MAX_DPD_Y) {
                    status[0]->obj[i].x = 0;
                    status[0]->obj[i].y = WPAD_MAX_DPD_Y;
                    status[0]->obj[i].size = 0;
                }

                status[0]->obj[i].traceId = i;
            } else {
                status[0]->obj[i].x = 0;
                status[0]->obj[i].y = WPAD_MAX_DPD_Y;
                status[0]->obj[i].size = 0;
                status[0]->obj[i].traceId = i;
            }
        }
    } else if (dpdFormat == WPAD_DPD_BASIC) {
        for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
            a = GET_DPD_BASIC_REPORT_X_LOW_BYTE(data, i);
            b = GET_DPD_BASIC_REPORT_Y_LOW_BYTE(data, i);
            c = GET_DPD_BASIC_REPORT_XY_HIGH_BITS(data, i);

            if (i % 2 == 0) {
                // First object of the pair
                status[0]->obj[i].x = MAKE_DPD_BASIC_X1(c, a);
                status[0]->obj[i].y = MAKE_DPD_BASIC_Y1(c, b);
            } else {
                // Second object of the pair
                status[0]->obj[i].x = MAKE_DPD_BASIC_X2(c, a);
                status[0]->obj[i].y = MAKE_DPD_BASIC_Y2(c, b);
            }

            if (status[0]->obj[i].x == WPAD_MAX_DPD_X || status[0]->obj[i].y == WPAD_MAX_DPD_Y) {
                status[0]->obj[i].x = 0;
                status[0]->obj[i].y = WPAD_MAX_DPD_Y;
                status[0]->obj[i].size = 0;
            } else {
                status[0]->obj[i].size = 12;
            }

            status[0]->obj[i].traceId = i;
        }
    }

    f32 fx, fy;
    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
        if (status[0]->obj[i].x != 0 || status[0]->obj[i].y != WPAD_MAX_DPD_Y) {
            fx = (f32)status[0]->obj[i].x + _wpadCalibrationX[chan] - _wpadCenterX[chan];
            fy = (f32)status[0]->obj[i].y + _wpadCalibrationY[chan] - _wpadCenterY[chan];

            status[0]->obj[i].x =
                _wpadCenterX[chan] + (fx * (f32)cos(_wpadRolag[chan] * -1.0f) - fy * (f32)sin(_wpadRolag[chan] * -1.0f));

            status[0]->obj[i].y =
                _wpadCenterY[chan] + (fx * (f32)sin(_wpadRolag[chan] * -1.0f) + fy * (f32)cos(_wpadRolag[chan] * -1.0f));
        }
    }
}

// Decodes one pointer sensor object of an interleaved extended report (position, bounding box, pixel count, radius).
// 0x80382820
static void __parse_dpdex_data(WPADChannel chan, WPADStatusEx** statusEx, u8 objIndex, u8* data, u8 length) {
    statusEx[0]->base.obj[objIndex].x = MAKE_DPD_EXTENDED_X(data[2], data[0]);
    statusEx[0]->base.obj[objIndex].y = MAKE_DPD_EXTENDED_Y(data[2], data[1]);
    statusEx[0]->exp[objIndex].pixel = MAKE_DPD_EXTENDED_PIXEL(data[7], data[8]);
    statusEx[0]->exp[objIndex].radius = MAKE_DPD_EXTENDED_RADIUS(data[2]);

    statusEx[0]->exp[objIndex].range_x1 = (s8)data[3] == -1 ? 0 : data[3];
    statusEx[0]->exp[objIndex].range_y1 = (s8)data[4] == -1 ? 0 : data[4];
    statusEx[0]->exp[objIndex].range_x2 = (s8)data[5] == -1 ? 0 : data[5];
    statusEx[0]->exp[objIndex].range_y2 = (s8)data[6] == -1 ? 0 : data[6];

    CALC_DPD_EXTENDED_X(statusEx[0]->exp[objIndex].range_x1);
    CALC_DPD_EXTENDED_Y(statusEx[0]->exp[objIndex].range_y1);
    CALC_DPD_EXTENDED_X(statusEx[0]->exp[objIndex].range_x2);
    CALC_DPD_EXTENDED_Y(statusEx[0]->exp[objIndex].range_y2);
    statusEx[0]->base.obj[objIndex].size = MAKE_DPD_EXTENDED_SIZE(statusEx[0]->exp[objIndex].radius);

    if (statusEx[0]->base.obj[objIndex].size == 0 || statusEx[0]->base.obj[objIndex].x == WPAD_MAX_DPD_X ||
        statusEx[0]->base.obj[objIndex].y == WPAD_MAX_DPD_Y || statusEx[0]->exp[objIndex].radius == 15) {
        statusEx[0]->base.obj[objIndex].x = 0;
        statusEx[0]->base.obj[objIndex].y = WPAD_MAX_DPD_Y;
        statusEx[0]->base.obj[objIndex].size = 0;
        statusEx[0]->exp[objIndex].pixel = 0;
        statusEx[0]->exp[objIndex].radius = 0;
    }

    statusEx[0]->base.obj[objIndex].traceId = objIndex;
}

// Decodes the accelerometer bytes of a standard or interleaved report.
static void __parse_acc_data(WPADChannel chan, WPADStatus** status, u8 accFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    switch (accFormat) {
    case ACC_FORMAT_STANDARD:
        status[0]->accX = MAKE_ACC_STANDARD_X(cb, data[2], data[0]);
        status[0]->accY = MAKE_ACC_STANDARD_Y(cb, data[3], data[1]);
        status[0]->accZ = MAKE_ACC_STANDARD_Z(cb, data[4], data[1]);
        break;

    case ACC_FORMAT_INTERLEAVED0:
        status[0]->accX = MAKE_ACC_INTERLEAVED0_X(cb, data[2], data[0]);
        CALC_ACC_INTERLEAVED0_Z(status[0]->accZ, data[1], data[0]);
        break;

    case ACC_FORMAT_INTERLEAVED1:
        status[0]->accY = MAKE_ACC_INTERLEAVED1_Y(cb, data[2], data[0]);
        CALC_ACC_INTERLEAVED1_Z(status[0]->accZ, data[1], data[0]);
        break;
    }
}

// Limits x to [low, high].
static s16 __clamp(s16 x, s16 low, s16 high) {
    s16 result = x;

    if (x < low)
        result = low;

    if (x > high)
        result = high;

    return result;
}

// Decodes the Nunchuk extension bytes: stick, accelerometer and buttons; the first sample calibrates the stick.
static void __parse_fs_data(WPADChannel chan, WPADFSStatus** fsStatus, u8 fsFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    fsStatus[0]->fsStickX = data[0];
    fsStatus[0]->fsStickY = data[1];

    fsStatus[0]->fsAccX = MAKE_FS_ACC_X(cb, data[2], data[5]);
    fsStatus[0]->fsAccY = MAKE_FS_ACC_Y(cb, data[3], data[5]);
    fsStatus[0]->fsAccZ = MAKE_FS_ACC_Z(cb, data[4], data[5]);

    CALC_FS_BUTTON(fsStatus[0]->base.button, data[5]);

    if (!cb->calibrated) {
        cb->calibrated = TRUE;
        cb->extConf.fs.stick.x = fsStatus[0]->fsStickX;
        cb->extConf.fs.stick.y = fsStatus[0]->fsStickY;
    }

    CLAMP_FS_STICK_X(cb, fsStatus[0]->fsStickX);
    CLAMP_FS_STICK_Y(cb, fsStatus[0]->fsStickY);
}

// Decodes the Classic Controller extension bytes (reduced, standard or extended layout) and its derived controllers.
// 0x80382AA0
static void __parse_cl_data(WPADChannel chan, WPADCLStatus** clStatus, u8 clFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    switch (clFormat) {
    case WPAD_DEV_MODE_CLASSIC_EXTENDED:
        clStatus[0]->clLStickX = MAKE_CL_EXTENDED_STICK_LX(data[0], data[4]);
        clStatus[0]->clRStickX = MAKE_CL_EXTENDED_STICK_RX(data[1], data[4]);
        clStatus[0]->clLStickY = MAKE_CL_EXTENDED_STICK_LY(data[2], data[4]);
        clStatus[0]->clRStickY = MAKE_CL_EXTENDED_STICK_RY(data[3], data[4]);

        clStatus[0]->clTriggerL = (u8)data[5];
        clStatus[0]->clTriggerR = length < 9 ? 0 : (u8)data[6];
        clStatus[0]->clButton = length < 9 ? 0 : MAKE_CL_BUTTON(data[7], data[8]);
        break;

    case WPAD_DEV_MODE_CLASSIC_STANDARD:
        clStatus[0]->clLStickX = MAKE_CL_STANDARD_STICK_LX(data[0]);
        clStatus[0]->clRStickX = MAKE_CL_STANDARD_STICK_RX(data[1]);
        clStatus[0]->clLStickY = MAKE_CL_STANDARD_STICK_LY(data[2]);
        clStatus[0]->clRStickY = MAKE_CL_STANDARD_STICK_RY(data[3]);

        clStatus[0]->clTriggerL = (u8)data[4];
        clStatus[0]->clTriggerR = (u8)data[5];
        clStatus[0]->clButton = length < 8 ? 0 : MAKE_CL_BUTTON(data[6], data[7]);
        break;

    default:
    case WPAD_DEV_MODE_CLASSIC_REDUCED:
        clStatus[0]->clLStickX = MAKE_CL_REDUCED_STICK_LX(data[0]);
        clStatus[0]->clLStickY = MAKE_CL_REDUCED_STICK_LY(data[1]);
        clStatus[0]->clRStickX = MAKE_CL_REDUCED_STICK_RX(data[0], data[1], data[2]);
        clStatus[0]->clRStickY = MAKE_CL_REDUCED_STICK_RY(data[2]);

        clStatus[0]->clTriggerL = MAKE_CL_REDUCED_TRIGGER_L(data[2], data[3]);
        clStatus[0]->clTriggerR = MAKE_CL_REDUCED_TRIGGER_R(data[3]);
        clStatus[0]->clButton = MAKE_CL_BUTTON(data[4], data[5]);
        break;
    }

    if (cb->devType == WPAD_DEV_CLASSIC) {
        clStatus[0]->clLStickX -= (s16)512;
        clStatus[0]->clLStickY -= (s16)512;
        clStatus[0]->clRStickX -= (s16)512;
        clStatus[0]->clRStickY -= (s16)512;
    } else if (cb->devType != WPAD_DEV_TAIKO) {
        clStatus[0]->clLStickX -= (s16)512;
        clStatus[0]->clLStickY -= (s16)512;
    }

    if (!cb->calibrated) {
        cb->calibrated = TRUE;

        if (cb->devType != WPAD_DEV_TAIKO) {
            cb->extConf.cl.lstk.x = clStatus[0]->clLStickX;
            cb->extConf.cl.lstk.y = clStatus[0]->clLStickY;
        } else {
            cb->extConf.cl.lstk.x = 0;
            cb->extConf.cl.lstk.y = 0;
        }

        if (cb->devType == WPAD_DEV_CLASSIC) {
            cb->extConf.cl.rstk.x = clStatus[0]->clRStickX;
            cb->extConf.cl.rstk.y = clStatus[0]->clRStickY;
            cb->extConf.cl.triggerL = clStatus[0]->clTriggerL;
            cb->extConf.cl.triggerR = clStatus[0]->clTriggerR;
        } else {
            cb->extConf.cl.rstk.x = 0;
            cb->extConf.cl.rstk.y = 0;
            cb->extConf.cl.triggerL = 0;
            cb->extConf.cl.triggerR = 0;
        }
    }

    if (cb->devType != WPAD_DEV_TAIKO) {
        CLAMP_CL_STICK_LX(cb, clStatus[0]->clLStickX, -512, 511);
        CLAMP_CL_STICK_LY(cb, clStatus[0]->clLStickY, -512, 511);
    } else {
        CLAMP_CL_STICK_LX(cb, clStatus[0]->clLStickX, 0, 1024);
        CLAMP_CL_STICK_LY(cb, clStatus[0]->clLStickY, 0, 1024);
    }

    if (cb->devType == WPAD_DEV_CLASSIC) {
        CLAMP_CL_STICK_RX(cb, clStatus[0]->clRStickX, -512, 511);
        CLAMP_CL_STICK_RY(cb, clStatus[0]->clRStickY, -512, 511);

        if (clStatus[0]->clTriggerL > 72)
            clStatus[0]->clButton |= WPAD_CL_TRIGGER_L;

        if (clStatus[0]->clTriggerR > 72)
            clStatus[0]->clButton |= WPAD_CL_TRIGGER_R;

        clStatus[0]->clTriggerL = 0;
        clStatus[0]->clTriggerR = 0;
    }

    if (_wpadCLCompt[chan]) {
        clStatus[0]->clRStickX = 0;
        clStatus[0]->clRStickY = 0;
        clStatus[0]->clTriggerL = 0;
        clStatus[0]->clTriggerR = 0;
    }
}

// Copies the bytes of a bulk extension into the sample unparsed.
static void __parse_bk_data(WPADChannel chan, WPADBKStatus** bkStatus, u8 bkFormat, u8* data, u8 length) {
    u16 i;
    for (i = 0; i < length; ++i)
        bkStatus[0]->bulk[i] = data[i];
}

// Decodes the train controller bytes: brake, master controller and buttons.
static void __parse_tr_data(WPADChannel chan, WPADTRStatus** trStatus, u8 trFormat, u8* data, u8 length) {
    trStatus[0]->brake = data[2];
    trStatus[0]->mascon = data[3];
    trStatus[0]->trButton = MAKE_TR_BUTTON(data[6], data[7]);
}

// Decodes the Balance Board bytes: the four load cells, temperature and battery.
// 0x80382FF0
static void __parse_bl_data(WPADChannel chan, WPADBLStatus** blStatus, u8 blFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    blStatus[0]->press[0] = MAKE_BL_WEIGHT_UL(data[0], data[1]);
    blStatus[0]->press[1] = MAKE_BL_WEIGHT_UR(data[2], data[3]);
    blStatus[0]->press[2] = MAKE_BL_WEIGHT_DL(data[4], data[5]);
    blStatus[0]->press[3] = MAKE_BL_WEIGHT_DR(data[6], data[7]);

    blStatus[0]->temp = data[8];
    blStatus[0]->battery = (u8)data[10];

    int battery = blStatus[0]->battery << 1;

    if (battery >= 260)
        cb->blcBattery = 4;
    else if (battery < 260 && battery >= 250)
        cb->blcBattery = 3;
    else if (battery < 250 && battery >= 240)
        cb->blcBattery = 2;
    else if (battery < 240 && battery >= 212)
        cb->blcBattery = 1;
    else
        cb->blcBattery = 0;

    if (!cb->calibrated)
        cb->calibrated = TRUE;
}

// Decodes the bytes of the Vitality Sensor extension: two groups of five 10-bit and one 8-bit value, and two more
// values (the meaning of the channels is not known).
// 0x803830F0
static void __parse_vs_data(WPADChannel chan, WPADVSStatus** vsStatus, u8 vsFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    vsStatus[0]->unknown40 = data[0];
    vsStatus[0]->unknown36[0] = MAKE_VS_SET_0(data[1], data[6]);
    vsStatus[0]->unknown36[1] = MAKE_VS_SET_1(data[2], data[6]);
    vsStatus[0]->unknown36[2] = MAKE_VS_SET_2(data[3], data[6]);
    vsStatus[0]->unknown36[3] = MAKE_VS_SET_3(data[4], data[6]);
    vsStatus[0]->unknown36[4] = MAKE_VS_SET_4(data[5], data[7]);

    vsStatus[0]->unknown34 = data[8];
    vsStatus[0]->unknown2A[0] = MAKE_VS_SET_0(data[9], data[14]);
    vsStatus[0]->unknown2A[1] = MAKE_VS_SET_1(data[10], data[14]);
    vsStatus[0]->unknown2A[2] = MAKE_VS_SET_2(data[11], data[14]);
    vsStatus[0]->unknown2A[3] = MAKE_VS_SET_3(data[12], data[14]);
    vsStatus[0]->unknown2A[4] = MAKE_VS_SET_4(data[13], data[15]);

    vsStatus[0]->unknown42 = MAKE_VS_42(data[7], data[15]);

    // 255 marks a sample taken while the sensor's drive is still below its working duty.
    if (cb->currPwmDuty < 8)
        vsStatus[0]->unknown44 = 255;
    else
        vsStatus[0]->unknown44 = MAKE_VS_44(data[15]);
}

// Decodes the Motion Plus bytes (gyro rates and, in passthrough mode, the Nunchuk or Classic Controller data) and
// steps the Motion Plus extension identification.
// 0x80383270
static void __parse_mp_data(WPADChannel chan, WPADMPStatus** mpStatus, u8 mpFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    if (cb->noParseMplsCount) {
        --cb->noParseMplsCount;
        mpStatus[0]->base.err = WPAD_EINVAL;
    }

    if (mpStatus[0]->base.err != WPAD_ESUCCESS)
        return;

    if (mpFormat == WPAD_DEV_MODE_MPLS_PT_MAIN) {
        if ((data[5] & 0x03) == 0x02) {
            mpStatus[0]->stat = MAKE_MP_MAIN_STAT(data[3], data[4]);
            mpStatus[0]->pitch = MAKE_MP_MAIN_PITCH(data[5], data[2]);
            mpStatus[0]->yaw = MAKE_MP_MAIN_YAW(data[3], data[0]);
            mpStatus[0]->roll = MAKE_MP_MAIN_ROLL(data[4], data[1]);
        } else {
            mpStatus[0]->base.err = WPAD_EBADE;
        }
    } else if (mpFormat == WPAD_DEV_MODE_MPLS_PT_FS || mpFormat == WPAD_DEV_MODE_MPLS_PT_CLASSIC) {
        u8 bufIndex = cb->rxBufIndex != 0 ? 0 : 1;
        WPADMPStatus* rxBuf = (WPADMPStatus*)(&cb->rxBufs[bufIndex]);

        if (data[5] & 0x01) {
            mpStatus[0]->stat = 0;
            mpStatus[0]->base.err = WPAD_EBADE;
        } else if (!(data[5] & 0x02)) {
            mpStatus[0]->pitch = rxBuf->pitch;
            mpStatus[0]->yaw = rxBuf->yaw;
            mpStatus[0]->roll = rxBuf->roll;
            mpStatus[0]->stat = rxBuf->stat;

            if ((data[0] == 0xff && data[1] == 0xff) || cb->parseMPState != 5 ||
                (cb->devType == WPAD_DEV_MPLS_PT_FS && cb->devMode != WPAD_DEV_MODE_MPLS_PT_FS) ||
                (cb->devType == WPAD_DEV_MPLS_PT_CLASSIC && cb->devMode != WPAD_DEV_MODE_MPLS_PT_CLASSIC) ||
                cb->devType == WPAD_DEV_MPLS_PT_FUTURE) {
                // ~WPAD_MPLS_STATUS_EXTENSION_DATA_VALID
                mpStatus[0]->stat &= 0xbf;
            } else {
                CALC_MP_PT_EXT_STAT(mpStatus[0]->stat, data[4]);

                if (cb->devType == WPAD_DEV_MPLS_PT_FS) {
                    mpStatus[0]->ext.fs.fsStickX = data[0];
                    mpStatus[0]->ext.fs.fsStickY = data[1];

                    mpStatus[0]->ext.fs.fsAccX = MAKE_MP_FS_ACC_X(cb, data[2], data[5]);
                    mpStatus[0]->ext.fs.fsAccY = MAKE_MP_FS_ACC_Y(cb, data[3], data[5]);
                    mpStatus[0]->ext.fs.fsAccZ = MAKE_MP_FS_ACC_Z(cb, data[4], data[5]);

                    CALC_MP_FS_BUTTON(mpStatus[0]->base.button, data[5]);

                    if (!cb->calibrated) {
                        cb->calibrated = TRUE;

                        cb->extConf.fs.stick.x = mpStatus[0]->ext.fs.fsStickX;
                        cb->extConf.fs.stick.y = mpStatus[0]->ext.fs.fsStickY;
                    }

                    s16 fsStickXClampVal = (u8)mpStatus[0]->ext.fs.fsStickX - (u8)cb->extConf.fs.stick.x;
                    s16 fsStickYClampVal = (u8)mpStatus[0]->ext.fs.fsStickY - (u8)cb->extConf.fs.stick.y;

                    if (fsStickXClampVal < -128)
                        mpStatus[0]->ext.fs.fsStickX = -128;
                    else if (127 < fsStickXClampVal)
                        mpStatus[0]->ext.fs.fsStickX = 127;
                    else
                        mpStatus[0]->ext.fs.fsStickX = fsStickXClampVal;

                    if (fsStickYClampVal < -128) {
                        mpStatus[0]->ext.fs.fsStickY = -128;
                        goto hack;
                    } else if (127 < fsStickYClampVal) {
                        mpStatus[0]->ext.fs.fsStickY = 127;
                        goto hack;
                    } else {
                        mpStatus[0]->ext.fs.fsStickY = fsStickYClampVal;
                        goto hack;
                    }
                } else if (cb->devType == WPAD_DEV_MPLS_PT_CLASSIC) {
                    mpStatus[0]->ext.cl.clLStickX = MAKE_MP_CL_STICK_LX(data[0]);
                    mpStatus[0]->ext.cl.clLStickY = MAKE_MP_CL_STICK_LY(data[1]);
                    mpStatus[0]->ext.cl.clRStickX = MAKE_MP_CL_STICK_RX(data[0], data[1], data[2]);
                    mpStatus[0]->ext.cl.clRStickY = MAKE_MP_CL_STICK_RY(data[2]);
                    mpStatus[0]->ext.cl.clTriggerL = MAKE_MP_CL_TRIGGER_L(data[2], data[3]);
                    mpStatus[0]->ext.cl.clTriggerR = MAKE_MP_CL_TRIGGER_R(data[3]);
                    mpStatus[0]->ext.cl.clButton = MAKE_MP_CL_BUTTON(data[4], data[5], data[0], data[1]);

                    mpStatus[0]->ext.cl.clLStickX -= (s16)512;
                    mpStatus[0]->ext.cl.clLStickY -= (s16)512;
                    mpStatus[0]->ext.cl.clRStickX -= (s16)512;
                    mpStatus[0]->ext.cl.clRStickY -= (s16)512;

                    if (!cb->calibrated) {
                        cb->calibrated = TRUE;

                        cb->extConf.cl.lstk.x = mpStatus[0]->ext.cl.clLStickX;
                        cb->extConf.cl.lstk.y = mpStatus[0]->ext.cl.clLStickY;
                        cb->extConf.cl.rstk.x = mpStatus[0]->ext.cl.clRStickX;
                        cb->extConf.cl.rstk.y = mpStatus[0]->ext.cl.clRStickY;
                        cb->extConf.cl.triggerL = mpStatus[0]->ext.cl.clTriggerL;
                        cb->extConf.cl.triggerR = mpStatus[0]->ext.cl.clTriggerR;
                    }

                    CLAMP_CL_STICK_LX(cb, mpStatus[0]->ext.cl.clLStickX, -512, 511);
                    CLAMP_CL_STICK_LY(cb, mpStatus[0]->ext.cl.clLStickY, -512, 511);
                    CLAMP_CL_STICK_RX(cb, mpStatus[0]->ext.cl.clRStickX, -512, 511);
                    CLAMP_CL_STICK_RY(cb, mpStatus[0]->ext.cl.clRStickY, -512, 511);

                    if (mpStatus[0]->ext.cl.clTriggerL > 72)
                        mpStatus[0]->ext.cl.clButton |= WPAD_CL_TRIGGER_L;

                    if (mpStatus[0]->ext.cl.clTriggerR > 72)
                        mpStatus[0]->ext.cl.clButton |= WPAD_CL_TRIGGER_R;

                    mpStatus[0]->ext.cl.clTriggerL = 0;
                    mpStatus[0]->ext.cl.clTriggerR = 0;
                }
            }
        } else {
            mpStatus[0]->ext = rxBuf->ext;
            CALC_MP_PT_MAIN_BUTTON(mpStatus[0]->base.button, rxBuf);

            mpStatus[0]->stat = MAKE_MP_PT_MAIN_STAT(data[3], data[4]);
            if (mpStatus[0]->stat & WPAD_MPLS_STATUS_EXTENSION_CONNECTED)
                RECALC_MP_PT_MAIN_STAT(mpStatus[0]->stat, rxBuf);

            mpStatus[0]->pitch = MAKE_MP_PT_MAIN_PITCH(data[5], data[2]);
            mpStatus[0]->yaw = MAKE_MP_PT_MAIN_YAW(data[3], data[0]);
            mpStatus[0]->roll = MAKE_MP_PT_MAIN_ROLL(data[4], data[1]);
        }
    hack:;
    } else {
        mpStatus[0]->base.err = WPAD_EBADE;
    }

    if (mpStatus[0]->base.err != WPAD_ESUCCESS)
        return;

    u8 hasReadExtType2 = cb->hasReadExtType2;

    if (!(mpStatus[0]->stat & WPAD_MPLS_STATUS_EXTENSION_CONNECTED)) {
        if (cb->parseMPState != 5)
            hasReadExtType2 = FALSE;

        cb->hasReadExtType2 = FALSE;
        cb->parseMPState = 0;
        cb->devType = WPAD_DEV_MOTION_PLUS;

        // ~(WPAD_MPLS_STATUS_EXTENSION_DATA_VALID | WPAD_MPLS_STATUS_EXTENSION_CONNECTED)
        mpStatus[0]->stat &= 0xbe;

        if (hasReadExtType2 && cb->extensionCallback)
            (*cb->extensionCallback)(chan, cb->devType);
    } else if (!hasReadExtType2 && cb->parseMPState == 0) {
        if (WPADiSendReadData(&cb->extCmdQueue, cb->wmReadDataBuf, 4, WM_REG_EXTENSION_EXT_TYPE_2, NULL)) {
            cb->hasReadExtType2 = TRUE;
            cb->parseMPState = 1;
        }
    }

    if (cb->parseMPState == 2 || cb->parseMPState == 9) {
        if (WPADiSendReadData(&cb->extCmdQueue, cb->wmReadDataBuf, 16, WM_REG_EXTENSION_40, NULL)) {
            ++cb->parseMPState;
        }
    } else if (cb->parseMPState == 4) {
        cb->parseMPState = 5;

        switch (_wpadDevType2[chan]) {
        case 0:
            cb->devType = WPAD_DEV_MPLS_PT_FS;
            break;

        case 1:
            cb->devType = WPAD_DEV_MPLS_PT_CLASSIC;
            break;

        case 3:
            if (__OSInIPL)
                cb->devType = WPAD_DEV_MPLS_PT_CLASSIC;
            else
                cb->devType = WPAD_DEV_MPLS_PT_FUTURE;

            break;

        default:
            cb->devType = WPAD_DEV_MPLS_PT_FUTURE;
            break;
        }

        if (cb->extensionCallback)
            (*cb->extensionCallback)(chan, cb->devType);
    } else if (cb->parseMPState == 6) {
        if (WPADiIsAvailableCmdQueue(&cb->extCmdQueue, 2)) {
            WPADiSendWriteDataCmd(&cb->extCmdQueue, 0x01, WM_REG_EXTENSION_F3, NULL);
            WPADiSendReadData(&cb->extCmdQueue, &cb->parseMPBuf, 1, WM_REG_EXTENSION_F3, NULL);

            cb->parseMPState = 7;
        }
    }
}

// Decodes the extension bytes of a data report: checks them for invalid data, decrypts the previous report's bytes
// (the data is parsed one report late so that a sample's error code comes from the same extension bytes) and parses
// them for the extension in use.
// 0x80383B70
static void __parse_ext_data(WPADChannel chan, void* parseBuf, u8 extFormat, u8* data, u8 length) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = parseBuf;

    if (cb->extErr == WPAD_ENODEV) {
        cb->extErr = status->err;
        cb->extDevType = cb->devType;
        cb->extDataLength = length;

        memcpy(cb->extDataBuf, data, length);
    }

    if (status->err == WPAD_ESUCCESS) {
        if (memcmp(data, _cExtInvalidData2, length) == 0) {
            status->err = WPAD_EINVAL;
        } else if (memcmp(data, _cExtInvalidData, length) == 0) {
            status->err = WPAD_EBADE;
            cb->noParseExtCount = 3;
        } else if (!cb->info.attach) {
            status->err = WPAD_EBADE;
            cb->noParseExtCount = 3;
        } else if (cb->noParseExtCount) {
            status->err = WPAD_EBADE;
            --cb->noParseExtCount;
        }
    }

    if (cb->extErr == WPAD_ESUCCESS && status->err == WPAD_EBADE)
        cb->extErr = WPAD_EBADE;

    if (cb->extDevType != cb->devType)
        cb->extErr = WPAD_EINVAL;

    if (cb->extErr == WPAD_ESUCCESS) {
        cb->noParseExtCount = 0;

        WPADiDecode(chan, cb->extDataBuf, cb->extDataLength, 0);

        if (cb->devType == WPAD_DEV_FS) {
            __parse_fs_data(chan, (WPADFSStatus**)&parseBuf, cb->devMode, cb->extDataBuf, cb->extDataLength);
        } else if (cb->devType == WPAD_DEV_CLASSIC || cb->devType == WPAD_DEV_GUITAR || cb->devType == WPAD_DEV_DRUM ||
                   cb->devType == WPAD_DEV_TURNTABLE || cb->devType == WPAD_DEV_TAIKO)

        {
            __parse_cl_data(chan, (WPADCLStatus**)&parseBuf, cb->devMode, cb->extDataBuf, cb->extDataLength);
        } else if (cb->devType == WPAD_DEV_BULK_1 || cb->devType == WPAD_DEV_BULK_2 || cb->devType == WPAD_DEV_BULK_3 ||
                   cb->devType == WPAD_DEV_BULK_4 || cb->devType == WPAD_DEV_BULK_5 || cb->devType == WPAD_DEV_BULK_6 ||
                   cb->devType == WPAD_DEV_BULK_7 || cb->devType == WPAD_DEV_BULK_8) {
            __parse_bk_data(chan, (WPADBKStatus**)&parseBuf, cb->devMode, cb->extDataBuf, cb->extDataLength);
        } else if (cb->devType == WPAD_DEV_TRAIN) {
            __parse_tr_data(chan, (WPADTRStatus**)&parseBuf, cb->devMode, cb->extDataBuf, cb->extDataLength);
        } else if (cb->devType == WPAD_DEV_BALANCE_CHECKER) {
            __parse_bl_data(chan, (WPADBLStatus**)&parseBuf, cb->devMode, cb->extDataBuf, cb->extDataLength);
        } else if (cb->devType == WPAD_DEV_VSM) {
            // The format argument is the data format here, not the device mode.
            __parse_vs_data(chan, (WPADVSStatus**)&parseBuf, cb->dataFormat, cb->extDataBuf, cb->extDataLength);
        } else if (cb->devType == WPAD_DEV_MOTION_PLUS || cb->devType == WPAD_DEV_MPLS_PT_FS ||
                   cb->devType == WPAD_DEV_MPLS_PT_CLASSIC || cb->devType == WPAD_DEV_MPLS_PT_FUTURE) {
            __parse_mp_data(chan, (WPADMPStatus**)&parseBuf, cb->devMode, cb->extDataBuf, cb->extDataLength);
        }
    }

    s8 tempErr = status->err;
    status->err = cb->extErr;
    cb->extErr = tempErr;

    cb->extDevType = cb->devType;
    cb->extDataLength = length;

    memcpy(cb->extDataBuf, data, length);
}

// Data report 0x30: buttons.
// 0x803840A0
static void __a1_30_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
}

// Data report 0x31: buttons and accelerometer.
// 0x803840E0
static void __a1_31_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
    __parse_acc_data(chan, &status, ACC_FORMAT_STANDARD, &hidReport[RPT_ACC_OFFSET], 0);
}

// Data report 0x32: buttons and 8 extension bytes.
// 0x803841B0
static void __a1_32_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
    __parse_ext_data(chan, rxBuffer, cb->devMode, &hidReport[RPT32_EXT_OFFSET], RPT32_EXT_LENGTH);
}

// Data report 0x33: buttons, accelerometer and 12 pointer sensor bytes.
// 0x80384200
static void __a1_33_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
    __parse_acc_data(chan, &status, ACC_FORMAT_STANDARD, &hidReport[RPT_ACC_OFFSET], 0);
    __parse_dpd_data(chan, &status, cb->currentDpdCommand, &hidReport[RPT33_DPD_OFFSET], RPT33_DPD_LENGTH);
}

// Data report 0x34: buttons and 19 extension bytes.
// 0x80384310
static void __a1_34_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
    __parse_ext_data(chan, rxBuffer, cb->devMode, &hidReport[RPT34_EXT_OFFSET], RPT34_EXT_LENGTH);
}

// Data report 0x35: buttons, accelerometer and 16 extension bytes.
// 0x80384360
static void __a1_35_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
    __parse_acc_data(chan, &status, ACC_FORMAT_STANDARD, &hidReport[RPT_ACC_OFFSET], 0);
    __parse_ext_data(chan, rxBuffer, cb->devMode, &hidReport[RPT35_EXT_OFFSET], RPT35_EXT_LENGTH);
}

// Data report 0x36: buttons, 10 pointer sensor bytes and 9 extension bytes.
// 0x80384440
static void __a1_36_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
    __parse_dpd_data(chan, &status, cb->currentDpdCommand, &hidReport[RPT36_DPD_OFFSET], RPT36_DPD_LENGTH);
    __parse_ext_data(chan, rxBuffer, cb->devMode, &hidReport[RPT36_EXT_OFFSET], RPT36_EXT_LENGTH);
}

// Data report 0x37: buttons, accelerometer, 10 pointer sensor bytes and 6 extension bytes.
// 0x803844F0
static void __a1_37_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    __parse_btn_data(cb, status, BTN_FORMAT_STANDARD, hidReport, 0);
    __parse_acc_data(chan, &status, ACC_FORMAT_STANDARD, &hidReport[RPT_ACC_OFFSET], 0);
    __parse_dpd_data(chan, &status, cb->currentDpdCommand, &hidReport[RPT37_DPD_OFFSET], RPT37_DPD_LENGTH);
    __parse_ext_data(chan, rxBuffer, cb->devMode, &hidReport[RPT37_EXT_OFFSET], RPT37_EXT_LENGTH);
}

// Data report 0x3D: 21 extension bytes.
// 0x80384640
static void __a1_3d_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    __parse_ext_data(chan, rxBuffer, cb->devMode, &hidReport[RPT3D_EXT_OFFSET], RPT3D_EXT_LENGTH);
}

// Interleaved report 0x3E: buttons, half of the accelerometer bytes and pointer objects 0 and 1; the sample is
// complete once the 0x3F report has also arrived.
// 0x80384670
static void __a1_3e_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    if (cb->interleaveFlags == WPAD_ILBUF_NONE)
        memset(rxBuffer, 0, WPAD_RX_DATASIZE);

    __parse_btn_data(cb, status, BTN_FORMAT_INTERLEAVED, hidReport, 0);
    __parse_acc_data(chan, &status, ACC_FORMAT_INTERLEAVED0, &hidReport[RPT_ACC_OFFSET], 0);
    __parse_dpdex_data(chan, (WPADStatusEx**)&rxBuffer, RPT3E_DPD0, &hidReport[RPT3E_DPD0_OFFSET], 0);
    __parse_dpdex_data(chan, (WPADStatusEx**)&rxBuffer, RPT3E_DPD1, &hidReport[RPT3E_DPD1_OFFSET], 0);

    BOOL intrStatus = OSDisableInterrupts();

    cb->interleaveFlags |= WPAD_ILBUF_BUF3E;
    if (cb->interleaveFlags == WPAD_ILBUF_ALL) {
        status->accZ -= (s16)cb->devConf.acc0g.z;
        cb->rxBufIndex = cb->rxBufIndex != 0 ? 0 : 1;
        cb->interleaveFlags = WPAD_ILBUF_NONE;
    }

    OSRestoreInterrupts(intrStatus);
}

// Interleaved report 0x3F: buttons, the other half of the accelerometer bytes and pointer objects 2 and 3.
// 0x803847E0
static void __a1_3f_data_type(u8 chan, u8* hidReport, void* rxBuffer) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    WPADStatus* status = rxBuffer;

    if (cb->interleaveFlags == WPAD_ILBUF_NONE)
        memset(rxBuffer, 0, WPAD_RX_DATASIZE);

    __parse_btn_data(cb, status, BTN_FORMAT_INTERLEAVED, hidReport, 0);
    __parse_acc_data(chan, &status, ACC_FORMAT_INTERLEAVED1, &hidReport[RPT_ACC_OFFSET], 0);
    __parse_dpdex_data(chan, (WPADStatusEx**)&rxBuffer, RPT3F_DPD2, &hidReport[RPT3F_DPD2_OFFSET], 0);
    __parse_dpdex_data(chan, (WPADStatusEx**)&rxBuffer, RPT3F_DPD3, &hidReport[RPT3F_DPD3_OFFSET], 0);

    BOOL intrStatus = OSDisableInterrupts();

    cb->interleaveFlags |= WPAD_ILBUF_BUF3F;
    if (cb->interleaveFlags == WPAD_ILBUF_ALL) {
        status->accZ -= (s16)cb->devConf.acc0g.z;
        cb->rxBufIndex = cb->rxBufIndex != 0 ? 0 : 1;
        cb->interleaveFlags = WPAD_ILBUF_NONE;
    }

    OSRestoreInterrupts(intrStatus);
}

// Parser of the report ids that carry nothing the library uses.
// 0x80384940
static void __a1_unused_report(u8 chan, u8* hidReport, void* rxBuffer) {
}

// Resets the Motion Plus certificate check state of the channel.
static void __wpadCertReset(WPADChannel chan) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    cb->certValidityStatus = WPAD_CERT_UNCHECKED;
    cb->certWorkBusy = FALSE;
    cb->certChallengeRandomBit = -1;
    cb->certState = WPAD_STATE_CERT_INVALID_STATE;
    cb->certStateWorkMs = 0;
    cb->certWorkCounter = 0;
    cb->certWorkMs = 0;

    memset(cb->certLintX, 0, sizeof cb->certLintX);
    memset(cb->certLintY, 0, sizeof cb->certLintY);
    memset(cb->certLintBig, 0, sizeof cb->certLintBig);

    LINTGetSize(cb->certLintX) = LINTGetSize(cb->certLintY) = LINTGetSize(cb->certLintBig) = 1;

    cb->wmParamOffset = 0;
}
