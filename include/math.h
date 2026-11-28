// Reference: zeldaret/tp MSL_C math.h
// Reference: SHSM include/math.h
/*
 * math.h: MSL C's mathematics. fabs is the compiler's __fabs intrinsic, as in MSL.
 */
#ifndef MSL_MATH_H
#define MSL_MATH_H

#include <errno.h>
#include <MSL_C/MSL_Common/math_float.h>

#ifdef __cplusplus
extern "C" {
#endif

float sqrtf(float x);
float sinf(float x);
double acos(double x);
double asin(double x);
double atan(double x);
double atan2(double y, double x);
double cos(double x);
double sin(double x);
double tan(double x);
double sqrt(double x);
double acos(double x);
double log(double x);
double log10(double x);
double exp(double x);
double pow(double x, double y);
double floor(double x);
double ceil(double x);
double fmod(double x, double y);
double copysign(double x, double y);
double frexp(double x, int* exp);
double ldexp(double x, int exp);
double scalbn(double x, int n);
float roundf(float x);
double nan(const char* tagp);

inline float acosf(float x) { return acos(x); }
inline float asinf(float x) { return asin(x); }
inline float atanf(float x) { return atan(x); }
inline float atan2f(float y, float x) { return atan2(y, x); }
inline float cosf(float x) { return cos(x); }
inline float sinf(float x) { return sin(x); }
inline float tanf(float x) { return tan(x); }
inline float expf(float x) { return exp(x); }
inline float logf(float x) { return log(x); }
inline float fmodf(float x, float y) { return fmod(x, y); }
inline double fabs(double x) { return __fabs(x); }
inline float fabsf(float x) { return fabs(x); }
inline long double fabsl(long double x) { return __fabs(x); }
inline float powf(float x, float y) { return pow(x, y); }

extern unsigned long __float_nan[];
extern unsigned long __float_huge[];
extern unsigned long __double_huge[];

#define NAN (*(float*)__float_nan)

#define HUGE_VALF (*(float*)__float_huge)
#define HUGE_VAL (*(double*)__double_huge)
#define INFINITY (*(float*)__float_huge)

#define fpclassify(x) __fpclassifyd(x)
#define signbit(x) __signbitd(x)
#define isfinite(x) (fpclassify(x) > FP_INFINITE)
#define isnan(x) (fpclassify(x) == FP_NAN)

#ifdef __cplusplus
}
#include <cmath>
#endif

#endif
