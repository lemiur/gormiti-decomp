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
double atan2(double y, double x);
double cos(double x);
double sin(double x);
double sqrt(double x);
double log(double x);
double log10(double x);
double exp(double x);
double pow(double x, double y);
double floor(double x);
double ceil(double x);

inline float cosf(float x) { return cos(x); }
inline double fabs(double x) { return __fabs(x); }
inline float fabsf(float x) { return fabs(x); }
inline float powf(float x, float y) { return pow(x, y); }

#ifdef __cplusplus
}
#endif

#endif
