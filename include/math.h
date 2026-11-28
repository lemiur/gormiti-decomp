// Reference: zeldaret/tp MSL_C math.h
/*
 * math.h: MSL C's mathematics. Minimal: only what this project's units use so far; fabs is the
 * compiler's __fabs intrinsic, as in MSL.
 */
#ifndef MSL_MATH_H
#define MSL_MATH_H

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
inline float powf(float x, float y) { return pow(x, y); }

#ifdef __cplusplus
}
#endif

#endif
