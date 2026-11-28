#ifndef RVL_SDK_KPAD_KMPLS_INTERNAL_H
#define RVL_SDK_KPAD_KMPLS_INTERNAL_H

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KMPLSMtx33 {
    f32 m[3][3];
} KMPLSMtx33;

extern KMPLSMtx33 e_dir;

s32 __KMPLS_f2i(f32 x);
f32 __KMPLS_normalize_Fxyz(f32* xyz);
void __KMPLS_normalize_directionXYZ(f32 (*dir)[3], f32 target);
void __KMPLS_make_vec_dir(KMPLSMtx33* out, f32* a, f32* b);
void __KMPLS_mult_dir(f32 (*a)[3], f32 (*b)[3], f32 (*out)[3]);
void __KMPLS_linear_Direction(f32 (*a)[3], f32 (*b)[3], f32 (*out)[3], f32 t);

#ifdef __cplusplus
}
#endif

#endif
