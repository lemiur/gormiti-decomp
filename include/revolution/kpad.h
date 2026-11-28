// Reference: SHSM include/revolution/kpad.h
#ifndef REVOLUTION_KPAD_H
#define REVOLUTION_KPAD_H

#include <revolution/types.h>
#include <revolution/mtx.h>
#include <revolution/wpad.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Wii Remote controller-state library: turns the raw WPAD samples into buttons, acceleration, pointer position,
 * distance and horizon. Names follow zeldaret/tp and doldecomp/ogws; the retail (2009) layout is larger. */

#define KPAD_BUTTON_MASK 0x0000ffff
#define KPAD_BUTTON_RPT 0x80000000

#define KPAD_BTN_RPT_TIME_MAX 20000
#define KPAD_BTN_NO_RPT_DELAY 40000

#define KPAD_CMOS_RESO_WX 128
#define KPAD_CMOS_RESO_WY 96
#define KPAD_CMOS_RESO_CX (KPAD_CMOS_RESO_WX / 2)
#define KPAD_CMOS_RESO_CY (KPAD_CMOS_RESO_WY / 2)

#define KPAD_DPD_RESO_WX WPAD_DPD_IMG_RESO_WX
#define KPAD_DPD_RESO_WY WPAD_DPD_IMG_RESO_WY
#define KPAD_DPD_RESO_CX (KPAD_DPD_RESO_WX / 2)
#define KPAD_DPD_RESO_CY (KPAD_DPD_RESO_WY / 2)

#define KPAD_USE_OBJECTS 2

/* Samples kept per controller in the library's own ring buffer (a caller's buffer extends it). Name invented. */
#define KPAD_RING_SAMPLES 16

typedef enum KPADPlayMode { KPAD_PLAY_MODE_LOOSE = 0, KPAD_PLAY_MODE_TIGHT } KPADPlayMode;

typedef s32 KPADResult;

/* Result of a read (the error out-parameter of KPADiRead). Names invented; the values are read from the code. */
#define KPAD_READ_ERR_NONE 0
#define KPAD_READ_ERR_NO_DATA -1
#define KPAD_READ_ERR_NO_CONTROLLER -2
#define KPAD_READ_ERR_NOT_READY -3
#define KPAD_READ_ERR_BUSY -4
#define KPAD_READ_ERR_UNINITIALIZED -5

typedef union KPADEXStatus {
    struct {
        Vec2 stick;
        Vec acc;
        f32 acc_value;
        f32 acc_speed;
    } fs; /* size 0x1c */

    struct {
        u32 hold;
        u32 trig;
        u32 release;
        Vec2 lstick;
        Vec2 rstick;
        f32 ltrigger;
        f32 rtrigger;
    } cl; /* size 0x24 */

    /* Balance Board; names invented (the layout is read from the board path of read_kpad_ext). */
    struct {
        f64 weight;      /* total weight reported by the board library, corrected for temperature */
        f64 cell[4];     /* the four load cells, calibrated by the board library */
        f64 cell_avg[4]; /* slow running average of the cells */
        s32 err;         /* board library result, or a KPAD error (-1 to -4) */
        u32 zeroing;     /* the zero point is still being measured */
    } bl; /* size 0x50 */
} KPADEXStatus;

typedef struct KPADMPDir {
    Vec X;
    Vec Y;
    Vec Z;
} KPADMPDir;

typedef struct KPADMPStatus {
    /* 0x00 */ Vec mpls;
    /* 0x0C */ Vec angle;
    /* 0x18 */ KPADMPDir dir;
} KPADMPStatus; /* size 0x3c */

/* The sample handed to the game; 0xf0 bytes in the Dec 2009 SDK. */
typedef struct KPADStatus {
    /* 0x00 */ u32 hold;
    /* 0x04 */ u32 trig;
    /* 0x08 */ u32 release;
    /* 0x0C */ Vec acc;
    /* 0x18 */ f32 acc_value;
    /* 0x1C */ f32 acc_speed;
    /* 0x20 */ Vec2 pos;
    /* 0x28 */ Vec2 vec;
    /* 0x30 */ f32 speed;
    /* 0x34 */ Vec2 horizon;
    /* 0x3C */ Vec2 hori_vec;
    /* 0x44 */ f32 hori_speed;
    /* 0x48 */ f32 dist;
    /* 0x4C */ f32 dist_vec;
    /* 0x50 */ f32 dist_speed;
    /* 0x54 */ Vec2 acc_vertical;
    /* 0x5C */ u8 dev_type;
    /* 0x5D */ s8 wpad_err;
    /* 0x5E */ s8 dpd_valid_fg;
    /* 0x5F */ u8 data_format;
    /* 0x60 */ KPADEXStatus ex_status;
    /* 0xB0 */ KPADMPStatus mpls;
} KPADStatus;

/* One WPAD sample of any device type; the slots of the ring buffers are 0x42 bytes. */
typedef struct KPADUnifiedWpadStatus {
    union {
        WPADStatus core;
        WPADFSStatus fs;
        WPADCLStatus cl;
        WPADTRStatus tr;
        WPADBLStatus bl;
        WPADMPStatus mpls;
        WPADBKStatus bk;
    } u;
    /* 0x40 */ u8 data_format; /* WPAD data format the sample was read in, stored by KPAD */
} KPADUnifiedWpadStatus;

typedef struct KPADObject {
    Vec2 center;
    s8 error_fg;
    s8 state_fg;
    s8 field_0xA;
    s8 field_0xB;
} KPADObject;

typedef void (*KPADControlDpdCallback)(s32 chan, s32 reason);
typedef WPADCallback KPADCallback;

/* Per-controller working state; inside_kpads holds one per channel. */
typedef struct KPADInsideStatus {
    /* 0x000 */ KPADStatus status;
    /* 0x0F0 */ f32 pos_play_radius;
    /* 0x0F4 */ f32 pos_sensitivity;
    /* 0x0F8 */ f32 hori_play_radius;
    /* 0x0FC */ f32 hori_sensitivity;
    /* 0x100 */ f32 dist_play_radius;
    /* 0x104 */ f32 dist_sensitivity;
    /* 0x108 */ f32 acc_play_radius;
    /* 0x10C */ f32 acc_sensitivity;
    /* 0x110 */ f32 dist_org;
    /* 0x114 */ Vec2 accXY_nrm_hori;
    /* 0x11C */ Vec2 sec_nrm_hori;
    /* 0x124 */ Vec2 center_org;
    /* 0x12C */ f32 dpd2pos_scale;
    /* 0x130 */ KPADObject kobj_sample[WPAD_DPD_MAX_OBJECTS];
    /* 0x160 */ KPADObject kobj_regular[KPAD_USE_OBJECTS];
    /* 0x178 */ s16 valid_objs;
    /* 0x17A */ u8 ring_head;
    /* 0x17B */ u8 ring_count;
    /* 0x17C */ KPADStatus* sampling_buf_ptr;
    /* 0x180 */ KPADUnifiedWpadStatus uniRingBuf[KPAD_RING_SAMPLES];
    /* 0x5A0 */ KPADUnifiedWpadStatus* uniRingBufExt;
    /* 0x5A4 */ u32 uniRingBufExtLength;
    /* 0x5A8 */ f32 sec_length;
    /* 0x5AC */ Vec2 sec_nrm;
    /* 0x5B4 */ f32 sec_dist;
    /* 0x5B8 */ f32 trust_sec_length;
    /* 0x5BC */ Vec hard_acc;
    /* 0x5C8 */ Vec2 obj_horizon;
    /* 0x5D0 */ Vec2 acc_horizon;
    /* 0x5D8 */ Vec2 raw_pos;
    /* 0x5E0 */ Vec2 ah_circle_pos;
    /* 0x5E8 */ u16 ah_circle_ct;
    /* 0x5EA */ u8 dpd_valid2_ct;
    /* 0x5EB */ u8 reading;
    /* 0x5EC */ u16 btn_repeat_time;
    /* 0x5EE */ u16 btn_repeat_next;
    /* 0x5F0 */ u16 btn_repeat_delay;
    /* 0x5F2 */ u16 btn_repeat_pulse;
    /* 0x5F4 */ u16 btn_cl_repeat_time;
    /* 0x5F6 */ u16 btn_cl_repeat_next;
    /* 0x5F8 */ KPADControlDpdCallback dpd_ctrl_callback;
    /* 0x5FC */ Vec acc_scale; /* reciprocal of the remote's 1 G calibration per axis */
    /* 0x608 */ Vec fs_acc_scale; /* the same for the extension's accelerometer */
    /* 0x614 */ Vec2 kobj_frame_min;
    /* 0x61C */ Vec2 kobj_frame_max;
    /* 0x624 */ f32 kp_err_dist_speed_1;
    /* 0x628 */ f32 kp_err_dist_speedM_1;
    /* 0x62C */ f32 kp_ah_circle_radius2;
    /* 0x630 */ f32 kp_dist_vv1;
    /* 0x634 */ f32 kp_err_dist_min;
    /* 0x638 */ WPADSamplingCallback sampling_callback; /* the callback WPAD held before KPAD's own */
    /* 0x63C */ WPADConnectCallback connect_callback; /* the game's callback, chained from KPAD's own */
    /* 0x640 */ u8 needs_reset; /* set at start-up: the first read resets the controller */
    /* 0x641 */ u8 dev_changed; /* the device changed or was reset: the extension's buttons and state start afresh */
    /* 0x642 */ u8 want_dpd; /* the pointer sensor is wanted (picks the second row of the format table) */
    /* 0x643 */ u8 dpd_enabled; /* WPAD reports the pointer sensor on */
    /* 0x644 */ u8 dpd_cmd_busy; /* a pointer sensor command is in flight */
    /* 0x645 */ u8 dpd_cmd; /* the pointer sensor command last issued */
    /* 0x646 */ u8 dpd_off_sent; /* the pointer sensor callback was told the sensor is going off */
    /* 0x647 */ u8 dpd_on_sent; /* ... and that it is back on */
    /* 0x648 */ u8 recalc_center_org;
    /* 0x649 */ u8 aiming_mode;
    /* 0x64A */ u8 fs_acc_rotate; /* turns the extension's acceleration by the library's fixed matrix */
    /* 0x64B */ u8 btn_per_sample; /* 1: buttons are folded sample by sample instead of once per read */
    /* 0x64C */ KPADPlayMode pos_play_mode; /* how the dead zone of each filter behaves */
    /* 0x650 */ KPADPlayMode hori_play_mode;
    /* 0x654 */ KPADPlayMode dist_play_mode;
    /* 0x658 */ KPADPlayMode acc_play_mode;
    /* 0x65C */ u32 dev_type;
    /* 0x660 */ u32 ts_buf[4];
    /* 0x670 */ u32 sample_ts;
    /* 0x674 */ u8 read_len_buf[2];
    /* 0x676 */ u8 mpls_cmd;
    /* 0x677 */ u8 mpls_last_cmd;
    /* 0x678 */ u8 mpls_status;
    /* 0x679 */ u8 mpls_want_status;
    /* 0x67A */ u8 mpls_cmd_busy;
    /* 0x67B */ u8 mpls_cmd_pending;
    /* 0x67C */ u8 mpls_off_sent;
    /* 0x67D */ u8 mpls_wait_ct;
    /* 0x67E */ u8 reload_acc_scale; /* the accelerometer calibration must be read again */
    /* 0x680 */ KPADCallback mpls_ctrl_callback;
} KPADInsideStatus;

extern KPADInsideStatus inside_kpads[WPAD_MAX_CONTROLLERS];

void KPADSetPosParam(s32 chan, f32 play_radius, f32 sensitivity);

s32 KPADRead(s32 chan, KPADStatus* sampling_bufs, s32 length);

void KPADInit(void);
void KPADInitEx(KPADUnifiedWpadStatus* uwp_bufs, u32 length);

WPADConnectCallback KPADSetConnectCallback(s32 chan, WPADConnectCallback cb);

void KPADEnableAimingMode(s32 chan);
BOOL KPADIsEnableAimingMode(s32 chan);
f32 KPADGetSensorHeight(s32 chan);
void KPADDisableDPD(s32 chan);
void KPADEnableDPD(s32 chan);
void KPADGetUnifiedWpadStatus(s32 chan, KPADUnifiedWpadStatus* uwp_bufs, u32 length);

BOOL KMPLSIsInit(void);
void KMPLSSetKpadRingBuffer(s32 chan, KPADUnifiedWpadStatus* ring, KPADUnifiedWpadStatus* ext, u32 ext_len);
void KMPLSSetSamplingCallback(void* cb);
void KMPLSRead(s32 chan, KPADMPStatus* status, s32 ring_idx, s32 read_len, KPADStatus* kpad_status, f64 dt);

#ifdef __cplusplus
}
#endif

#endif
