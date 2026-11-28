// Reference: SHSM src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c
/* Unit name unconfirmed: fdlibm w_pow.c, as in the public decomps; no DOL string names the file. */

#include <MSL_C/MSL_Common_Embedded/Math/fdlibm.h>

/*
 * pow
 *
 * Wrapper: power.
 */
// 0x802C6A48
double pow(double x, double y) {
    return __ieee754_pow(x, y);
}

