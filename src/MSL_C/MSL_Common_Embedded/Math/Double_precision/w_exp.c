// Reference: SHSM src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_exp.c
/* Unit name unconfirmed: fdlibm w_exp.c, as in the public decomps; no DOL string names the file. */

#include <MSL_C/MSL_Common_Embedded/Math/fdlibm.h>

/*
 * exp
 *
 * Wrapper: exponential.
 */
// 0x802C6A38
double exp(double x) {
    return __ieee754_exp(x);
}
