// Reconstructed from target assembly (Dec 2009 RVL SDK, KMPLS.c)
#include <revolution/kpad/__kmpls.h>
#include <math.h>
#include <revolution/kpad.h>
#include <revolution/types.h>
#include <revolution/wpad.h>
#include <revolution/wpad/__wpad.h>

typedef void (*KMPLSSamplingCallback)(s32 chan, KPADMPStatus* status);

typedef struct KMPLSChannel {
    /* 0x000 */ KPADMPStatus status;
    /* 0x03C */ Vec prev_mpls;
    /* 0x048 */ Vec vel_diff;
    /* 0x054 */ Vec axis_scale;
    /* 0x060 */ KPADMPDir prev_dir;
    /* 0x084 */ KPADMPDir orient_target;
    /* 0x0A8 */ f32 field_0xA8;
    /* 0x0AC */ f32 dt;
    /* 0x0B0 */ f32 field_0xB0;
    /* 0x0B4 */ f32 field_0xB4;
    /* 0x0B8 */ u8 calib_active;
    /* 0x0B9 */ u8 reset_ct_x;
    /* 0x0BA */ u8 reset_ct_y;
    /* 0x0BB */ u8 reset_ct_z;
    /* 0x0BC */ u8 mpls_mode;
    /* 0x0BD */ u8 use_deadzone;
    /* 0x0BE */ u8 field_0xBE;
    /* 0x0BF */ u8 use_orient;
    /* 0x0C0 */ u8 use_acc;
    /* 0x0C1 */ u8 use_dpd;
    /* 0x0C2 */ s8 calib_cb_status;
    /* 0x0C3 */ u8 pad_0xC3;
    /* 0x0C4 */ f32 calib_progress;
    /* 0x0C8 */ f32 deadzone;
    /* 0x0CC */ f32 field_0xCC;
    /* 0x0D0 */ s32 field_0xD0;
    /* 0x0D4 */ f32 field_0xD4;
    /* 0x0D8 */ f32 orient_weight;
    /* 0x0DC */ f32 acc_weight;
    /* 0x0E0 */ f32 acc_thresh;
    /* 0x0E4 */ f32 dpd_weight;
    /* 0x0E8 */ f32 field_0xE8;
    /* 0x0EC */ f32 field_0xEC;
    /* 0x0F0 */ f32 orient_diff;
    /* 0x0F4 */ f32 acc_diff;
    /* 0x0F8 */ f32 dpd_diff;
    /* 0x0FC */ f32 dpd_scale;
    /* 0x100 */ s32 aiming_mode;
    /* 0x104 */ f32 sensor_height;
    /* 0x108 */ f64 high_scale[3];
    /* 0x120 */ f64 low_scale[3];
    /* 0x138 */ WPADMplsCalibration high;
    /* 0x154 */ WPADMplsCalibration low;
    /* 0x170 */ f32 zero[3];
    /* 0x17C */ u32 hist_idx;
    /* 0x180 */ s32 hist_x[256];
    /* 0x580 */ s32 hist_y[256];
    /* 0x980 */ s32 hist_z[256];
    /* 0xD80 */ f64 zero_acc[3];
    /* 0xD98 */ KPADUnifiedWpadStatus* uniRingBuf;
    /* 0xD9C */ KPADUnifiedWpadStatus* uniRingBufExt;
    /* 0xDA0 */ u32 uniRingBufExtLength;
    /* 0xDA4 */ f32 d_scale[3];
} KMPLSChannel; /* size 0xDB0 */

typedef struct KMPLSWork {
    /* 0x0000 */ f32 decay;
    /* 0x0004 */ KMPLSSamplingCallback sampling_callback;
    /* 0x0008 */ KMPLSChannel ch[WPAD_MAX_CONTROLLERS];
} KMPLSWork;

// 0x805B0550
static s32 mpls_assign_deg[3][3] = {
    { 1600, 1600, 1600 },
    { 1600, 1600, 1600 },
    { 1600, 1600, 1600 },
};

// 0x805B0574
static s32 mpls_assign_ct[3][3] = {
    { 0x007FFFFF, 0x007FFFFF, 0x007FFFFF },
    { 0x007FFFFF, 0x007FFFFF, 0x007FFFFF },
    { 0x007FFFFF, 0x007FFFFF, 0x007FFFFF },
};

// 0x80759438
static KMPLSWork* kmpls;

/*
 * clear_calib_buf (inlined)
 */
static void clear_calib_buf(s32 chan) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    if (kmpls != NULL) {
        u8 idx = (u8)(ch->hist_idx + 255);
        ch->hist_z[idx] = (s32)0x80000000; /* sentinel invalid sample */
        ch->hist_y[idx] = (s32)0x80000000; /* sentinel invalid sample */
        ch->hist_x[idx] = (s32)0x80000000; /* sentinel invalid sample */
        ch->field_0xEC = 0.0f;
    }
}

/*
 * start_calib_mode (inlined)
 */
static void start_calib_mode(s32 chan) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    if (kmpls != NULL) {
        ch->calib_active = 1;
        ch->calib_progress = 0.03f;
    }
}

/*
 * wpad_callback_func
 */
// 0x803FC020
static void wpad_callback_func(s32 chan, s32 result) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    if (kmpls == NULL) {
        return;
    }
    if (result == 0) {
        ch->calib_cb_status = 1;
    } else {
        ch->calib_cb_status = -1;
    }
}

/*
 * work_calibration
 */
// 0x803FC060
static void work_calibration(s32 chan) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    if (kmpls == NULL) {
        return;
    }
    if (ch->calib_cb_status == 0) {
        clear_calib_buf(chan);
    } else if (ch->calib_cb_status < 0) {
        ch->calib_cb_status = 0;
        WPADiControlMpls(chan, WPAD_MPLS_CMD_80, wpad_callback_func);
    } else if (1.0f == ch->field_0xEC) {
        if (ch->calib_progress <= 0.01f) {
            ch->calib_active = 0;
        } else {
            ch->calib_cb_status = 0;
            WPADiControlMpls(chan, WPAD_MPLS_CMD_80, wpad_callback_func);
            ch->calib_progress -= 0.01f;
            clear_calib_buf(chan);
        }
    }
}

/*
 * KMPLSIsInit
 */
// 0x803FC1A0
BOOL KMPLSIsInit(void) {
    return kmpls != NULL;
}

/*
 * set_mpls_mode (inlined)
 */
static void set_mpls_mode(s32 chan, s32 mode) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    if (kmpls != NULL) {
        if (ch->mpls_mode != mode) {
            ch->high_scale[0] = 0.0;
        }
        ch->mpls_mode = (u8)mode;
        ch->axis_scale.x = (f32)(1.0 / ((360.0 / (f64)mpls_assign_deg[ch->mpls_mode][0]) * (f64)mpls_assign_ct[ch->mpls_mode][0]));
        ch->axis_scale.y = (f32)(1.0 / ((360.0 / (f64)mpls_assign_deg[ch->mpls_mode][1]) * (f64)mpls_assign_ct[ch->mpls_mode][1]));
        ch->axis_scale.z = (f32)(1.0 / ((360.0 / (f64)mpls_assign_deg[ch->mpls_mode][2]) * (f64)mpls_assign_ct[ch->mpls_mode][2]));
    }
}

/*
 * dpd_revise_scale
 */
// 0x803FC1C0
static void dpd_revise_scale(s32 chan) {
    f32 dx = 0.0f;
    f32 dy;
    f32 sx;
    f32 sy;
    f32 diag;

    if (kmpls == NULL) {
        return;
    }
    if (kmpls->ch[chan].aiming_mode != 0) {
        if (WPADGetSensorBarPosition() == WPAD_SENSOR_BAR_TOP) {
            dy = -0.2f;
        } else {
            dy = 0.2f;
        }
    } else {
        dy = -kmpls->ch[chan].sensor_height;
    }

    sx = 1.0f;
    sy = 0.75f;
    diag = (f32)sqrt(sx * sx + sy * sy);
    if (dx < 0.0f) {
        sx += dx;
    } else {
        sx -= dx;
    }
    if (dy < 0.0f) {
        sy += dy;
    } else {
        sy -= dy;
    }
    sx = (sx < sy) ? sx : sy;
    kmpls->ch[chan].dpd_scale = diag / sx;
}

/*
 * move_mpls_orient
 */
// 0x803FC2E0
static f32 move_mpls_orient(KMPLSChannel* ch, f32* dst, f32* src, f32* target) {
    f32 diff[3];
    f32 tdiff[3];
    f32 dist;
    f32 d_dot;
    f32 plen;
    f32 scale;

    diff[0] = dst[0] - src[0];
    diff[1] = dst[1] - src[1];
    diff[2] = dst[2] - src[2];
    dist = (f32)sqrt(diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2]);

    tdiff[0] = dst[0] - target[0];
    tdiff[1] = dst[1] - target[1];
    tdiff[2] = dst[2] - target[2];

    if (tdiff[0] * diff[0] + tdiff[1] * diff[1] + tdiff[2] * diff[2] >= 0.0f) {
        return 0.0f;
    }

    d_dot = dst[0] * tdiff[0] + dst[1] * tdiff[1] + dst[2] * tdiff[2];
    tdiff[0] -= d_dot * dst[0];
    tdiff[1] -= d_dot * dst[1];
    tdiff[2] -= d_dot * dst[2];

    plen = (f32)sqrt(tdiff[0] * tdiff[0] + tdiff[1] * tdiff[1] + tdiff[2] * tdiff[2]);
    if (plen < 0.001f) {
        return 0.0f;
    }

    scale = (dist * ch->orient_weight) / plen;
    dst[0] -= scale * tdiff[0];
    dst[1] -= scale * tdiff[1];
    dst[2] -= scale * tdiff[2];
    return scale;
}

/*
 * revise_dir_acc
 */
// 0x803FC490
static f32 revise_dir_acc(s32 chan, f32 (*dir)[3], Vec* acc) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    f32 sq;
    f32 len;
    f32 w;
    f32 inv;
    KMPLSMtx33 rot;
    KMPLSMtx33 tmp_dir;
    f32 g_local[3];
    f32 target[3];
    f32 nacc[3];

    if (kmpls == NULL) {
        return 0.0f;
    }

    sq = acc->x * acc->x + acc->y * acc->y + acc->z * acc->z;
    if (0.0f == sq) {
        return 0.0f;
    }

    len = (f32)sqrt(sq);
    if (len < 1.0f) {
        f32 limit = 1.0f - ch->acc_thresh;
        if (len <= limit) {
            return 0.0f;
        }
        w = (1.0f / ch->acc_thresh) * (len - limit);
    } else {
        f32 limit = 1.0f + ch->acc_thresh;
        if (len >= limit) {
            return 0.0f;
        }
        w = (-1.0f / ch->acc_thresh) * (len - limit);
    }

    w *= w;
    w *= ch->acc_weight;
    inv = 1.0f / len;
    nacc[0] = inv * acc->x;
    nacc[1] = inv * acc->y;
    nacc[2] = inv * acc->z;

    g_local[0] = nacc[0] * dir[0][0] + nacc[1] * dir[1][0] + nacc[2] * dir[2][0];
    g_local[1] = nacc[0] * dir[0][1] + nacc[1] * dir[1][1] + nacc[2] * dir[2][1];
    g_local[2] = nacc[0] * dir[0][2] + nacc[1] * dir[1][2] + nacc[2] * dir[2][2];

    target[0] = g_local[0] + (-g_local[0]) * w;
    target[1] = g_local[1] + (-1.0f - g_local[1]) * w;
    target[2] = g_local[2] + (-g_local[2]) * w;

    if (0.0f == __KMPLS_normalize_Fxyz(target)) {
        return 0.0f;
    }

    __KMPLS_make_vec_dir(&rot, g_local, target);
    __KMPLS_mult_dir(rot.m, dir, tmp_dir.m);
    *(KMPLSMtx33*)dir = tmp_dir;
    __KMPLS_normalize_directionXYZ(dir, 2.999f);

    g_local[0] -= target[0];
    g_local[1] -= target[1];
    g_local[2] -= target[2];
    return (f32)sqrt(g_local[0] * g_local[0] + g_local[1] * g_local[1] + g_local[2] * g_local[2]);
}

/*
 * revise_dir_dpd
 */
// 0x803FC740
static f32 revise_dir_dpd(s32 chan, f32 (*dir)[3], KPADStatus* kpad_status) {
    f32 scale = 0.383864f;
    KMPLSChannel* ch = &kmpls->ch[chan];
    KMPLSMtx33 hori_mtx;
    KMPLSMtx33 tmp;
    KMPLSMtx33 rot;
    Vec v_src;
    Vec v_target;
    f32 xz_len;

    if (kmpls == NULL) {
        return 0.0f;
    }

    if (kmpls->ch[chan].aiming_mode != (u8)KPADIsEnableAimingMode(chan) ||
        kmpls->ch[chan].sensor_height != KPADGetSensorHeight(chan)) {
        kmpls->ch[chan].aiming_mode = (u8)KPADIsEnableAimingMode(chan);
        kmpls->ch[chan].sensor_height = KPADGetSensorHeight(chan);
        dpd_revise_scale(chan);
    }

    scale /= ch->dpd_scale;
    if (kpad_status->dpd_valid_fg == 2) {
        hori_mtx.m[0][0] = kpad_status->horizon.x;
        hori_mtx.m[0][1] = kpad_status->horizon.y;
        hori_mtx.m[0][2] = 0.0f;
        hori_mtx.m[1][0] = -kpad_status->horizon.y;
        hori_mtx.m[1][1] = kpad_status->horizon.x;
        hori_mtx.m[1][2] = 0.0f;
        *(Vec*)hori_mtx.m[2] = *(Vec*)e_dir.m[2];
        v_target = *(Vec*)e_dir.m[2];
        v_src = *(Vec*)e_dir.m[2];

        v_target.x = (-scale) * kpad_status->pos.x;
        __KMPLS_normalize_Fxyz(&v_target.x);
        __KMPLS_make_vec_dir(&rot, &v_src.x, &v_target.x);
        __KMPLS_mult_dir(rot.m, hori_mtx.m, tmp.m);

        v_target = *(Vec*)tmp.m[2];
        v_src = *(Vec*)tmp.m[2];
        xz_len = (f32)sqrt(dir[2][0] * dir[2][0] + dir[2][2] * dir[2][2]);
        v_target.x *= xz_len;
        v_target.z *= xz_len;
        v_target.y = dir[2][1];
        __KMPLS_make_vec_dir(&rot, &v_src.x, &v_target.x);
        __KMPLS_mult_dir(rot.m, tmp.m, hori_mtx.m);

        tmp = *(KMPLSMtx33*)dir;
        __KMPLS_linear_Direction(dir, hori_mtx.m, dir, ch->dpd_weight);

        tmp.m[0][0] -= dir[0][0];
        tmp.m[0][1] -= dir[0][1];
        tmp.m[0][2] -= dir[0][2];
        tmp.m[0][0] = tmp.m[0][0] * tmp.m[0][0] + tmp.m[0][1] * tmp.m[0][1] + tmp.m[0][2] * tmp.m[0][2];

        tmp.m[1][0] -= dir[1][0];
        tmp.m[1][1] -= dir[1][1];
        tmp.m[1][2] -= dir[1][2];
        tmp.m[1][0] = tmp.m[1][0] * tmp.m[1][0] + tmp.m[1][1] * tmp.m[1][1] + tmp.m[1][2] * tmp.m[1][2];

        tmp.m[2][0] -= dir[2][0];
        tmp.m[2][1] -= dir[2][1];
        tmp.m[2][2] -= dir[2][2];
        tmp.m[2][0] = tmp.m[2][0] * tmp.m[2][0] + tmp.m[2][1] * tmp.m[2][1] + tmp.m[2][2] * tmp.m[2][2];

        if (tmp.m[0][0] > tmp.m[1][0]) {
            if (tmp.m[0][0] > tmp.m[2][0]) {
                return (f32)sqrt(tmp.m[0][0]);
            }
            return (f32)sqrt(tmp.m[2][0]);
        } else if (tmp.m[1][0] > tmp.m[2][0]) {
            return (f32)sqrt(tmp.m[1][0]);
        }
        return (f32)sqrt(tmp.m[2][0]);
    }
    return 0.0f;
}

/*
 * calc_mpls_dir
 */
// 0x803FCAD0
static void calc_mpls_dir(KMPLSChannel* ch) {
    f32 wx = ch->field_0xA8 * ch->status.mpls.x;
    f32 wy = ch->field_0xA8 * ch->status.mpls.y;
    f32 dx = ch->field_0xB0 * wx;
    f32 dy = ch->field_0xB0 * wy;
    f32 sx = (1.0f + 0.0001f * (dx * dx)) * (ch->field_0xB4 * wx);
    f32 sy = (1.0f + 0.0001f * (dy * dy)) * (ch->field_0xB4 * wy);
    KPADMPDir d = ch->status.dir;
    f32 ny0, ny1, ny2;
    f32 nx0, nx1, nx2;
    f32 wz;
    f32 dz;
    f32 sz;

    ch->status.dir.Z.x = (ch->status.dir.Z.x - sx * d.Y.x) + sy * d.X.x;
    ch->status.dir.Z.y = (ch->status.dir.Z.y - sx * d.Y.y) + sy * d.X.y;
    ch->status.dir.Z.z = (ch->status.dir.Z.z - sx * d.Y.z) + sy * d.X.z;

    ny0 = ch->status.dir.Y.x + sx * d.Z.x;
    ny1 = ch->status.dir.Y.y + sx * d.Z.y;
    ny2 = ch->status.dir.Y.z + sx * d.Z.z;

    nx0 = ch->status.dir.X.x - sy * d.Z.x;
    nx1 = ch->status.dir.X.y - sy * d.Z.y;
    nx2 = ch->status.dir.X.z - sy * d.Z.z;

    wz = ch->field_0xA8 * ch->status.mpls.z;
    dz = ch->field_0xB0 * wz;
    sz = (1.0f + 0.0001f * (dz * dz)) * (ch->field_0xB4 * wz);

    ch->status.dir.X.x = nx0 + sz * d.Y.x;
    ch->status.dir.X.y = nx1 + sz * d.Y.y;
    ch->status.dir.X.z = nx2 + sz * d.Y.z;

    ch->status.dir.Y.x = ny0 - sz * d.X.x;
    ch->status.dir.Y.y = ny1 - sz * d.X.y;
    ch->status.dir.Y.z = ny2 - sz * d.X.z;

    __KMPLS_normalize_directionXYZ((f32 (*)[3])&ch->status.dir, 2.999f);
}

/*
 * get_mpls_data_x
 */
// 0x803FCD90
static s32 get_mpls_data_x(KMPLSChannel* ch, WPADMPStatus* mp) {
    f32 zero;
    f64 scale;
    f64 val;
    f64 w;
    f64 d;

    if (mp->stat & WPAD_MPLS_STATUS_PITCH_SLOW_MODE) {
        zero = ch->low.pitchZero;
        scale = ch->low_scale[0];
    } else {
        zero = ch->high.pitchZero;
        scale = ch->high_scale[0];
    }

    val = scale * ((f64)mp->pitch - zero);
    val -= ch->zero_acc[0];
    w = 50.0 * val;
    if (w < 0.0) {
        w = -w;
    }
    if (w < 0.1) {
        w = 0.1;
    } else if (w > 1.0) {
        w = 1.0;
    }

    ch->zero_acc[0] += val * w;
    d = ch->zero_acc[0] * ch->d_scale[0];
    if (d < 0.0) {
        return (s32)(d - 0.5);
    }
    return (s32)(0.5 + d);
}

/*
 * get_mpls_data_y
 */
// 0x803FCE80
static s32 get_mpls_data_y(KMPLSChannel* ch, WPADMPStatus* mp) {
    f32 zero;
    f64 scale;
    f64 val;
    f64 w;
    f64 d;

    if (mp->stat & WPAD_MPLS_STATUS_YAW_SLOW_MODE) {
        zero = ch->low.yawZero;
        scale = ch->low_scale[1];
    } else {
        zero = ch->high.yawZero;
        scale = ch->high_scale[1];
    }

    val = scale * ((f64)mp->yaw - zero);
    val -= ch->zero_acc[1];
    w = 50.0 * val;
    if (w < 0.0) {
        w = -w;
    }
    if (w < 0.1) {
        w = 0.1;
    } else if (w > 1.0) {
        w = 1.0;
    }

    ch->zero_acc[1] += val * w;
    d = ch->zero_acc[1] * ch->d_scale[1];
    if (d < 0.0) {
        return (s32)(d - 0.5);
    }
    return (s32)(0.5 + d);
}

/*
 * get_mpls_data_z
 */
// 0x803FCF70
static s32 get_mpls_data_z(KMPLSChannel* ch, WPADMPStatus* mp) {
    f32 zero;
    f64 scale;
    f64 val;
    f64 w;
    f64 d;

    if (mp->stat & WPAD_MPLS_STATUS_ROLL_SLOW_MODE) {
        zero = ch->low.rollZero;
        scale = ch->low_scale[2];
    } else {
        zero = ch->high.rollZero;
        scale = ch->high_scale[2];
    }

    val = scale * ((f64)mp->roll - zero);
    val -= ch->zero_acc[2];
    w = 50.0 * val;
    if (w < 0.0) {
        w = -w;
    }
    if (w < 0.1) {
        w = 0.1;
    } else if (w > 1.0) {
        w = 1.0;
    }

    ch->zero_acc[2] += val * w;
    d = ch->zero_acc[2] * ch->d_scale[2];
    if (d < 0.0) {
        return (s32)(d - 0.5);
    }
    return (s32)(0.5 + d);
}

/*
 * read_mpls
 */
// 0x803FD060
static void read_mpls(s32 chan, s32 ring_idx, s32 read_len) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    u8 use_zero_update;
    f32 thresh_deg;
    s32 max_hist;
    f32 zero_rate;
    s32 ct_x, ct_y, ct_z;
    s32 neg_ct_x, neg_ct_y, neg_ct_z;
    s32 thr_x, thr_y, thr_z;

    if (read_len <= 0) {
        return;
    }
    if (kmpls == NULL) {
        return;
    }

    if (ch->calib_active != 0) {
        thresh_deg = ch->calib_progress;
        use_zero_update = 1;
        max_hist = (s32)(1500.0f * thresh_deg);
        zero_rate = 0.9f;
    } else {
        use_zero_update = kmpls->ch[chan].field_0xBE;
        thresh_deg = kmpls->ch[chan].field_0xCC;
        max_hist = kmpls->ch[chan].field_0xD0;
        zero_rate = kmpls->ch[chan].field_0xD4;
    }

    ct_x = mpls_assign_ct[ch->mpls_mode][0];
    ct_y = mpls_assign_ct[ch->mpls_mode][1];
    ct_z = mpls_assign_ct[ch->mpls_mode][2];
    neg_ct_x = -ct_x;
    neg_ct_y = -ct_y;
    neg_ct_z = -ct_z;

    thr_x = __KMPLS_f2i(thresh_deg / ch->axis_scale.x);
    thr_y = __KMPLS_f2i(thresh_deg / ch->axis_scale.y);
    thr_z = __KMPLS_f2i(thresh_deg / ch->axis_scale.z);
    if (thr_x == 0) {
        thr_x++;
    }
    if (thr_y == 0) {
        thr_y++;
    }
    if (thr_z == 0) {
        thr_z++;
    }

    ch->reset_ct_z = 0;
    ch->reset_ct_y = 0;
    ch->reset_ct_x = 0;
    ch->field_0xE8 = 1.0f;
    ch->field_0xEC = 1.0f;

    do {
        s32 idx;
        KPADUnifiedWpadStatus* uwp;
        Vec prev2;

        idx = ring_idx - read_len - 1;
        if (idx < 0) {
            idx += ch->uniRingBufExtLength + 16;
        }
        if (idx >= 16) {
            uwp = &ch->uniRingBufExt[idx - 16];
        } else {
            uwp = &ch->uniRingBuf[idx];
        }

        prev2 = ch->prev_mpls;
        ch->prev_mpls = ch->status.mpls;

        if (uwp->u.core.err != 0) {
            ch->vel_diff.x *= kmpls->decay;
            ch->status.mpls.x += ch->vel_diff.x;
            ch->vel_diff.y *= kmpls->decay;
            ch->status.mpls.y += ch->vel_diff.y;
            ch->vel_diff.z *= kmpls->decay;
            ch->status.mpls.z += ch->vel_diff.z;
            ch->field_0xE8 = 0.0f;
            ch->field_0xEC = 0.0f;
        } else {
            s32 count_x;
            s32 count_y;
            s32 count_z;
            s32 raw;
            s32 diff;
            s32 min_ct;
            f32 c_min;

            ch->hist_idx = (u8)(ch->hist_idx + 1);

            if (ch->mpls_mode < 2) {
                raw = get_mpls_data_x(ch, &uwp->u.mpls);
            } else {
                raw = uwp->u.mpls.ext.fs.fsAccZ;
            }
            count_x = 1;
            ch->hist_x[ch->hist_idx] = raw;
            diff = raw - __KMPLS_f2i(ch->zero[0]);
            if (diff <= neg_ct_x || diff >= ct_x) {
                ch->vel_diff.x *= kmpls->decay;
                ch->status.mpls.x += ch->vel_diff.x;
                ch->reset_ct_x++;
                ch->field_0xE8 = 0.0f;
            } else {
                s32 lo = raw - thr_x;
                s32 hi = raw + thr_x;
                s32 i = (u8)(ch->hist_idx - 1);
                s32 end = (u8)(ch->hist_idx - max_hist);
                s32 sum = raw;
                f32 t;

                ch->status.mpls.x = (f32)raw;
                do {
                    s32 h = ch->hist_x[i];
                    if (h < lo || h > hi) {
                        break;
                    }
                    sum += h;
                    i = (u8)(i - 1);
                    count_x++;
                } while (i != end);

                t = (f32)(count_x - 1) / (f32)(max_hist - 1);
                t = t * t;
                t = t * t;
                t = t * t;
                t = t * t;
                t = t * t;
                ch->status.mpls.x = ch->status.mpls.x + t * ((f32)sum / (f32)count_x - ch->status.mpls.x);
                if (use_zero_update != 0) {
                    ch->zero[0] += (t * zero_rate) * (ch->status.mpls.x - ch->zero[0]);
                }
                ch->status.mpls.x = ch->axis_scale.x * (ch->status.mpls.x - ch->zero[0]);
                if (ch->use_deadzone != 0) {
                    f32 v = ch->status.mpls.x;
                    if (v >= -ch->deadzone && v <= ch->deadzone) {
                        f32 c;
                        if (v < 0.0) {
                            v = -v;
                        }
                        c = 1.0f - v / ch->deadzone;
                        if (c < ch->field_0xE8) {
                            ch->field_0xE8 = c;
                        }
                        ch->status.mpls.x = 0.0f;
                    } else {
                        ch->field_0xE8 = 0.0f;
                    }
                }
                if (ch->mpls_mode == 1) {
                    ch->vel_diff.x = 0.5f * (ch->status.mpls.x - prev2.x);
                } else {
                    ch->vel_diff.x = ch->status.mpls.x - ch->prev_mpls.x;
                }
            }

            if (ch->mpls_mode < 2) {
                raw = get_mpls_data_y(ch, &uwp->u.mpls);
            } else {
                raw = -uwp->u.mpls.ext.fs.fsAccX;
            }
            count_y = 1;
            ch->hist_y[ch->hist_idx] = raw;
            diff = raw - __KMPLS_f2i(ch->zero[1]);
            if (diff <= neg_ct_y || diff >= ct_y) {
                ch->vel_diff.y *= kmpls->decay;
                ch->status.mpls.y += ch->vel_diff.y;
                ch->reset_ct_y++;
                ch->field_0xE8 = 0.0f;
            } else {
                s32 lo = raw - thr_y;
                s32 hi = raw + thr_y;
                s32 i = (u8)(ch->hist_idx - 1);
                s32 end = (u8)(ch->hist_idx - max_hist);
                s32 sum = raw;
                f32 t;

                ch->status.mpls.y = (f32)raw;
                do {
                    s32 h = ch->hist_y[i];
                    if (h < lo || h > hi) {
                        break;
                    }
                    sum += h;
                    i = (u8)(i - 1);
                    count_y++;
                } while (i != end);

                t = (f32)(count_y - 1) / (f32)(max_hist - 1);
                t = t * t;
                t = t * t;
                t = t * t;
                t = t * t;
                t = t * t;
                ch->status.mpls.y = ch->status.mpls.y + t * ((f32)sum / (f32)count_y - ch->status.mpls.y);
                if (use_zero_update != 0) {
                    ch->zero[1] += (t * zero_rate) * (ch->status.mpls.y - ch->zero[1]);
                }
                ch->status.mpls.y = ch->axis_scale.y * (ch->status.mpls.y - ch->zero[1]);
                if (ch->use_deadzone != 0) {
                    f32 v = ch->status.mpls.y;
                    if (v >= -ch->deadzone && v <= ch->deadzone) {
                        f32 c;
                        if (v < 0.0) {
                            v = -v;
                        }
                        c = 1.0f - v / ch->deadzone;
                        if (c < ch->field_0xE8) {
                            ch->field_0xE8 = c;
                        }
                        ch->status.mpls.y = 0.0f;
                    } else {
                        ch->field_0xE8 = 0.0f;
                    }
                }
                if (ch->mpls_mode == 1) {
                    ch->vel_diff.y = 0.5f * (ch->status.mpls.y - prev2.y);
                } else {
                    ch->vel_diff.y = ch->status.mpls.y - ch->prev_mpls.y;
                }
            }

            if (ch->mpls_mode < 2) {
                raw = get_mpls_data_z(ch, &uwp->u.mpls);
            } else {
                raw = uwp->u.mpls.ext.fs.fsAccY;
            }
            count_z = 1;
            ch->hist_z[ch->hist_idx] = raw;
            diff = raw - __KMPLS_f2i(ch->zero[2]);
            if (diff <= neg_ct_z || diff >= ct_z) {
                ch->vel_diff.z *= kmpls->decay;
                ch->status.mpls.z += ch->vel_diff.z;
                ch->reset_ct_z++;
                ch->field_0xE8 = 0.0f;
            } else {
                s32 lo = raw - thr_z;
                s32 hi = raw + thr_z;
                s32 i = (u8)(ch->hist_idx - 1);
                s32 end = (u8)(ch->hist_idx - max_hist);
                s32 sum = raw;
                f32 t;

                ch->status.mpls.z = (f32)raw;
                do {
                    s32 h = ch->hist_z[i];
                    if (h < lo || h > hi) {
                        break;
                    }
                    sum += h;
                    i = (u8)(i - 1);
                    count_z++;
                } while (i != end);

                t = (f32)(count_z - 1) / (f32)(max_hist - 1);
                t = t * t;
                t = t * t;
                t = t * t;
                t = t * t;
                t = t * t;
                ch->status.mpls.z = ch->status.mpls.z + t * ((f32)sum / (f32)count_z - ch->status.mpls.z);
                if (use_zero_update != 0) {
                    ch->zero[2] += (t * zero_rate) * (ch->status.mpls.z - ch->zero[2]);
                }
                ch->status.mpls.z = ch->axis_scale.z * (ch->status.mpls.z - ch->zero[2]);
                if (ch->use_deadzone != 0) {
                    f32 v = ch->status.mpls.z;
                    if (v >= -ch->deadzone && v <= ch->deadzone) {
                        f32 c;
                        if (v < 0.0) {
                            v = -v;
                        }
                        c = 1.0f - v / ch->deadzone;
                        if (c < ch->field_0xE8) {
                            ch->field_0xE8 = c;
                        }
                        ch->status.mpls.z = 0.0f;
                    } else {
                        ch->field_0xE8 = 0.0f;
                    }
                }
                if (ch->mpls_mode == 1) {
                    ch->vel_diff.z = 0.5f * (ch->status.mpls.z - prev2.z);
                } else {
                    ch->vel_diff.z = ch->status.mpls.z - ch->prev_mpls.z;
                }
            }

            if (count_x < count_y) {
                min_ct = (count_x < count_z) ? count_x : count_z;
            } else {
                min_ct = (count_y < count_z) ? count_y : count_z;
            }
            c_min = (f32)(min_ct - 1) / (f32)(max_hist - 1);
            if (c_min < ch->field_0xEC) {
                ch->field_0xEC = c_min;
            }
        }

        ch->status.angle.x += ch->dt * ch->status.mpls.x;
        ch->status.angle.y += ch->dt * ch->status.mpls.y;
        ch->status.angle.z += ch->dt * ch->status.mpls.z;
        calc_mpls_dir(ch);

        if (kmpls->sampling_callback != NULL) {
            KPADMPStatus tmp_mp = ch->status;
            kmpls->sampling_callback(chan, &tmp_mp);
        }
    } while (--read_len != 0);

    kmpls->sampling_callback = NULL;
}

/*
 * set_calibration_data
 */
// 0x803FDB20
static void set_calibration_data(s32 chan) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    f64 high_num;
    f64 low_num;

    if (kmpls == NULL) {
        return;
    }
    if (ch->mpls_mode >= 2) {
        ch->high_scale[0] = 0.0;
        return;
    }

    WPADiGetMplsCalibration(chan, &ch->high, &ch->low);
    if (0.0f == ch->high.pitchScale || 0.0f == ch->high.yawScale || 0.0f == ch->high.rollScale ||
        0.0f == ch->low.pitchScale || 0.0f == ch->low.yawScale || 0.0f == ch->low.rollScale) {
        ch->high_scale[0] = 0.0;
        return;
    }

    high_num = 5242.879375 * (f64)ch->high.degrees;
    ch->high_scale[0] = high_num / ch->high.pitchScale;
    ch->high_scale[1] = high_num / ch->high.yawScale;
    ch->high_scale[2] = high_num / ch->high.rollScale;

    low_num = 5242.879375 * (f64)ch->low.degrees;
    ch->low_scale[0] = low_num / ch->low.pitchScale;
    ch->low_scale[1] = low_num / ch->low.yawScale;
    ch->low_scale[2] = low_num / ch->low.rollScale;

    ch->calib_cb_status = 1;
    start_calib_mode(chan);
    clear_calib_buf(chan);
}

/*
 * KMPLSSetKpadRingBuffer
 */
// 0x803FDCC0
void KMPLSSetKpadRingBuffer(s32 chan, KPADUnifiedWpadStatus* ring, KPADUnifiedWpadStatus* ext, u32 ext_len) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    if (kmpls == NULL) {
        return;
    }
    ch->uniRingBuf = ring;
    ch->uniRingBufExt = ext;
    ch->uniRingBufExtLength = ext_len;
}

/*
 * update_orient (inlined)
 */
static f32 update_orient(s32 chan) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    f32 max_d;
    f32 d;

    if (kmpls == NULL) {
        return 0.0f;
    }
    max_d = move_mpls_orient(ch, &ch->status.dir.X.x, &ch->prev_dir.X.x, &ch->orient_target.X.x);
    d = move_mpls_orient(ch, &ch->status.dir.Y.x, &ch->prev_dir.Y.x, &ch->orient_target.Y.x);
    if (d > max_d) {
        max_d = d;
    }
    d = move_mpls_orient(ch, &ch->status.dir.Z.x, &ch->prev_dir.Z.x, &ch->orient_target.Z.x);
    if (d > max_d) {
        max_d = d;
    }
    __KMPLS_normalize_directionXYZ((f32 (*)[3])&ch->status.dir, 2.999f);
    return max_d;
}

/*
 * KMPLSRead
 */
// 0x803FDCF0
void KMPLSRead(s32 chan, KPADMPStatus* status, s32 ring_idx, s32 read_len, KPADStatus* kpad_status, f64 dt) {
    KMPLSChannel* ch = &kmpls->ch[chan];
    WPADDeviceType dev;
    s32 mode;

    if (kmpls == NULL) {
        return;
    }

    mode = 2;

    if (WPADProbe(chan, &dev) != WPAD_ERR_NO_CONTROLLER) {
        if ((dev >= WPAD_DEV_MOTION_PLUS && dev <= WPAD_DEV_MPLS_PT_CLASSIC) || dev == WPAD_DEV_MPLS_PT_FUTURE) {
            u8 mpls_stat = WPADiGetMplsStatus(chan);
            if (mpls_stat == WPAD_MPLS_MAIN) {
                mode = 0;
            } else if (mpls_stat != 0) {
                mode = dev != WPAD_DEV_MOTION_PLUS;
                ch->mpls_mode = (u8)mode;
            }
        }
    }

    set_mpls_mode(chan, mode);

    if (read_len > 0 && kpad_status != NULL && mode != 2) {
        ch->dt = (f32)dt;
        ch->field_0xB0 = (f32)(360.0 * dt);
        ch->field_0xB4 = (f32)(6.283185307179586 * dt);
        if (0.0 == ch->high_scale[0]) {
            set_calibration_data(chan);
        }
        ch->prev_dir = ch->status.dir;
        read_mpls(chan, ring_idx, read_len);
        if (ch->calib_active != 0) {
            work_calibration(chan);
        }
        if (ch->use_orient != 0) {
            ch->orient_diff = update_orient(chan);
        } else {
            ch->orient_diff = 0.0f;
        }
        if (ch->use_acc != 0) {
            ch->acc_diff = revise_dir_acc(chan, (f32 (*)[3])&ch->status.dir, &kpad_status->acc);
        } else {
            ch->acc_diff = 0.0f;
        }
        if (ch->use_dpd != 0) {
            ch->dpd_diff = revise_dir_dpd(chan, (f32 (*)[3])&ch->status.dir, kpad_status);
        } else {
            ch->dpd_diff = 0.0f;
        }
    }

    status->mpls = ch->status.mpls;
    status->angle = ch->status.angle;
    status->dir = ch->status.dir;
}

/*
 * KMPLSSetSamplingCallback
 */
// 0x803FE120
void KMPLSSetSamplingCallback(void* cb) {
    if (kmpls == NULL) {
        return;
    }
    kmpls->sampling_callback = (KMPLSSamplingCallback)cb;
}
