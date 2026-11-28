// Reference: SHSM src/MSL_C/MSL_Common_Embedded/Src/math_sun.c
/* Unit name unconfirmed: MSL math_sun.c, as in the public decomps; no DOL string names the file. */

#include <math.h>

/*
 * scalbn
 *
 * Returns x * 2^n by splitting off the binary exponent and rebuilding the
 * number with the adjusted one.
 */
// 0x802C2894
double scalbn(double x, int n) {
    double mant;
    int exp;

    mant = frexp(x, &exp);
    exp += n;
    return ldexp(mant, exp);
}

/*
 * roundf
 *
 * Rounds a float to the nearest integer value, rounding halfway cases away from zero.
 */
// 0x802C28D4
float roundf(float x) {
    int neg = 0;
    float frac;
    float res;

    if (__fpclassifyf(x) <= FP_INFINITE) {
        return x;
    }

    if (x < 0.0) {
        neg = 1;
        x = -x;
    }

    frac = x - (long)x;
    res = x - frac;
    if (frac >= 0.5) {
        res += 1.0;
    }
    if (neg) {
        res = -res;
    }
    return res;
}
