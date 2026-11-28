#ifndef _MSL_ERRNO_H
#define _MSL_ERRNO_H

#ifdef __cplusplus
extern "C" {
#endif

#define EDOM 33
#define ERANGE 34
#define EFPOS 40

extern int errno;

/* Names errno to the compiler: a math library call then writes no memory but errno, so values loaded before
 * the call survive it (the CodeWarrior MSL headers' form for a plain errno variable). */
#pragma errno_name errno

#ifdef __cplusplus
}
#endif

#endif
