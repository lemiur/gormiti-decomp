// Reference: SHSM src/MSL_C/MSL_Common/Src/fpclassify.c
// Reference: zeldaret/tp libs/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/math_api.c
#include <MSL_C/MSL_Common/math_float.h>

/*
 * __fpclassifyf
 *
 * Classifies a float by its exponent field and mantissa.
 */
// 0x802BA1D0
int __fpclassifyf(float x) {
    switch ((*(long*)&x) & 0x7F800000) {
    case 0x7F800000:
        if ((*(long*)&x) & 0x007FFFFF) {
            return FP_NAN;
        } else {
            return FP_INFINITE;
        }
    case 0:
        if ((*(long*)&x) & 0x007FFFFF) {
            return FP_SUBNORMAL;
        } else {
            return FP_ZERO;
        }
    }
    return FP_NORMAL;
}

/*
 * __signbitd
 *
 * Returns the sign bit of a double, unshifted.
 */
// 0x802BA230
int __signbitd(double x) {
    return __HI(x) & 0x80000000;
}

/*
 * __fpclassifyd
 *
 * Classifies a double by its exponent field and mantissa.
 */
// 0x802BA248
int __fpclassifyd(double x) {
    switch (__HI(x) & 0x7FF00000) {
    case 0x7FF00000:
        if ((__HI(x) & 0x000FFFFF) || __LO(x)) {
            return FP_NAN;
        }
        return FP_INFINITE;
    case 0:
        if ((__HI(x) & 0x000FFFFF) || __LO(x)) {
            return FP_SUBNORMAL;
        }
        return FP_ZERO;
    }
    return FP_NORMAL;
}
