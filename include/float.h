// Reference: SHSM include/float.h
/*
 * float.h: MSL C's floating-point limits. Minimal: only what this project's units use so far. The
 * target reads no __float_* globals, so the limits are literal constants here.
 */
#ifndef _MSL_FLOAT_H
#define _MSL_FLOAT_H

#define FLT_RADIX 2

#define FLT_MANT_DIG 24
#define FLT_DIG 6
#define FLT_MIN 1.17549435e-38F
#define FLT_MAX 3.40282347e+38F
#define FLT_EPSILON 1.19209290e-07F

#define DBL_MANT_DIG 53
#define DBL_DIG 15
#define DBL_MIN 2.2250738585072014e-308
#define DBL_MAX 1.7976931348623157e+308
#define DBL_EPSILON 2.2204460492503131e-16
#define DBL_MAX_EXP 1024

#define LDBL_MANT_DIG DBL_MANT_DIG
#define LDBL_MAX DBL_MAX
#define LDBL_MIN DBL_MIN
#define LDBL_MAX_EXP DBL_MAX_EXP

#endif
