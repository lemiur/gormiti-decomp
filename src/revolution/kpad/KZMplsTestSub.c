// Reconstructed from target assembly (Dec 2009 RVL SDK, KZMplsTestSub.c)
#include <revolution/kpad/__kmpls.h>
#include <math.h>
#include <revolution/types.h>

// 0x805B0598
KMPLSMtx33 e_dir = {
    {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
    },
};

/*
 * __KMPLS_f2i
 */
// 0x803FE140
s32 __KMPLS_f2i(f32 x) {
    if (x < 0.0f) {
        return (s32)(x - 0.5f);
    }
    return (s32)(0.5f + x);
}

/*
 * __KMPLS_normalize_Fxyz
 */
// 0x803FE190
f32 __KMPLS_normalize_Fxyz(f32* xyz) {
    f32 len = (f32)sqrt(xyz[0] * xyz[0] + xyz[1] * xyz[1] + xyz[2] * xyz[2]);
    if (0.0f != len) {
        f32 inv = 1.0f / len;
        xyz[0] *= inv;
        xyz[1] *= inv;
        xyz[2] *= inv;
    }
    return len;
}

/*
 * __KMPLS_normalize_directionXYZ
 */
// 0x803FE220
void __KMPLS_normalize_directionXYZ(f32 (*dir)[3], f32 target) {
    f32 sum;

    do {
        f32 l0, l1, l2;
        f32 inv0, inv1, inv2;
        f32 c[3][3];
        f32 n0, n1, n2;
        f32 ni0, ni1, ni2;
        f32 c0_sq;

        l0 = (f32)sqrt(dir[0][0] * dir[0][0] + dir[0][1] * dir[0][1] + dir[0][2] * dir[0][2]);
        inv0 = 1.0f / l0;
        dir[0][0] *= inv0;
        dir[0][1] *= inv0;
        dir[0][2] *= inv0;

        l1 = (f32)sqrt(dir[1][0] * dir[1][0] + dir[1][1] * dir[1][1] + dir[1][2] * dir[1][2]);
        inv1 = 1.0f / l1;
        dir[1][0] *= inv1;
        dir[1][1] *= inv1;
        dir[1][2] *= inv1;

        l2 = (f32)sqrt(dir[2][0] * dir[2][0] + dir[2][1] * dir[2][1] + dir[2][2] * dir[2][2]);
        inv2 = 1.0f / l2;
        dir[2][0] *= inv2;
        dir[2][1] *= inv2;
        dir[2][2] *= inv2;

        c[0][0] = dir[1][1] * dir[2][2] - dir[1][2] * dir[2][1];
        c[0][1] = dir[1][2] * dir[2][0] - dir[1][0] * dir[2][2];
        c[0][2] = dir[1][0] * dir[2][1] - dir[1][1] * dir[2][0];
        c0_sq = c[0][0] * c[0][0] + c[0][1] * c[0][1] + c[0][2] * c[0][2];

        c[1][0] = dir[2][1] * dir[0][2] - dir[2][2] * dir[0][1];
        c[1][1] = dir[2][2] * dir[0][0] - dir[2][0] * dir[0][2];
        c[1][2] = dir[2][0] * dir[0][1] - dir[2][1] * dir[0][0];

        c[2][0] = dir[0][1] * dir[1][2] - dir[0][2] * dir[1][1];
        c[2][1] = dir[0][2] * dir[1][0] - dir[0][0] * dir[1][2];
        c[2][2] = dir[0][0] * dir[1][1] - dir[0][1] * dir[1][0];

        n0 = (f32)sqrt(c0_sq);
        ni0 = 1.0f / n0;
        dir[0][0] = 0.5f * (dir[0][0] + ni0 * c[0][0]);
        dir[0][1] = 0.5f * (dir[0][1] + ni0 * c[0][1]);
        dir[0][2] = 0.5f * (dir[0][2] + ni0 * c[0][2]);
        sum = n0;

        n1 = (f32)sqrt(c[1][0] * c[1][0] + c[1][1] * c[1][1] + c[1][2] * c[1][2]);
        ni1 = 1.0f / n1;
        dir[1][0] = 0.5f * (dir[1][0] + ni1 * c[1][0]);
        dir[1][1] = 0.5f * (dir[1][1] + ni1 * c[1][1]);
        dir[1][2] = 0.5f * (dir[1][2] + ni1 * c[1][2]);
        sum += n1;

        n2 = (f32)sqrt(c[2][0] * c[2][0] + c[2][1] * c[2][1] + c[2][2] * c[2][2]);
        ni2 = 1.0f / n2;
        dir[2][0] = 0.5f * (dir[2][0] + ni2 * c[2][0]);
        dir[2][1] = 0.5f * (dir[2][1] + ni2 * c[2][1]);
        dir[2][2] = 0.5f * (dir[2][2] + ni2 * c[2][2]);
        sum += n2;
    } while (sum < target);
}

/*
 * __KMPLS_make_vec_dir
 */
// 0x803FE590
void __KMPLS_make_vec_dir(KMPLSMtx33* out, f32* a, f32* b) {
    f32 c[3];
    f32 d1[3];
    f32 d2[3];
    f32 len;
    f32 ab12 = a[1] * b[2];
    f32 ab10 = a[1] * b[0];
    f32 ab20 = a[2] * b[0];
    f32 ab21 = a[2] * b[1];
    f32 ab01 = a[0] * b[1];
    f32 ab02 = a[0] * b[2];

    c[0] = ab12 - ab21;
    c[1] = ab20 - ab02;
    c[2] = ab01 - ab10;
    len = (f32)sqrt(c[2] * c[2] + (c[0] * c[0] + c[1] * c[1]));

    if (0.0f == len) {
        *out = e_dir;
    } else {
        f32 inv = 1.0f / len;

        c[0] *= inv;
        c[1] *= inv;
        c[2] *= inv;

        d1[0] = a[1] * c[2] - a[2] * c[1];
        d1[1] = a[2] * c[0] - a[0] * c[2];
        d1[2] = a[0] * c[1] - a[1] * c[0];

        d2[0] = b[1] * c[2] - b[2] * c[1];
        d2[1] = b[2] * c[0] - b[0] * c[2];
        d2[2] = b[0] * c[1] - b[1] * c[0];

        out->m[0][1] = ab01 + (c[1] * c[0] + d2[1] * d1[0]);
        out->m[0][2] = ab02 + (c[2] * c[0] + d2[2] * d1[0]);
        out->m[1][0] = ab10 + (c[1] * c[0] + d2[0] * d1[1]);
        out->m[0][0] = b[0] * a[0] + (c[0] * c[0] + d2[0] * d1[0]);
        out->m[1][2] = ab12 + (c[2] * c[1] + d2[2] * d1[1]);
        out->m[2][0] = ab20 + (c[2] * c[0] + d2[0] * d1[2]);
        out->m[2][1] = ab21 + (c[2] * c[1] + d2[1] * d1[2]);
        out->m[1][1] = b[1] * a[1] + (c[1] * c[1] + d2[1] * d1[1]);
        out->m[2][2] = b[2] * a[2] + (c[2] * c[2] + d2[2] * d1[2]);
    }
}

/*
 * __KMPLS_mult_dir
 */
// 0x803FE8A0
void __KMPLS_mult_dir(f32 (*a)[3], f32 (*b)[3], f32 (*out)[3]) {
    out[0][0] = b[0][0] * a[0][0] + b[0][1] * a[1][0] + b[0][2] * a[2][0];
    out[0][1] = b[0][0] * a[0][1] + b[0][1] * a[1][1] + b[0][2] * a[2][1];
    out[0][2] = b[0][0] * a[0][2] + b[0][1] * a[1][2] + b[0][2] * a[2][2];

    out[1][0] = b[1][0] * a[0][0] + b[1][1] * a[1][0] + b[1][2] * a[2][0];
    out[1][1] = b[1][0] * a[0][1] + b[1][1] * a[1][1] + b[1][2] * a[2][1];
    out[1][2] = b[1][0] * a[0][2] + b[1][1] * a[1][2] + b[1][2] * a[2][2];

    out[2][0] = b[2][0] * a[0][0] + b[2][1] * a[1][0] + b[2][2] * a[2][0];
    out[2][1] = b[2][0] * a[0][1] + b[2][1] * a[1][1] + b[2][2] * a[2][1];
    out[2][2] = b[2][0] * a[0][2] + b[2][1] * a[1][2] + b[2][2] * a[2][2];
}

/*
 * __KMPLS_linear_Direction
 */
// 0x803FEA60
void __KMPLS_linear_Direction(f32 (*a)[3], f32 (*b)[3], f32 (*out)[3], f32 t) {
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            out[i][j] = a[i][j] + t * (b[i][j] - a[i][j]);
        }
    }
    __KMPLS_normalize_directionXYZ(out, 2.999f);
}
