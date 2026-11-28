// Reference: SHSM include/MSL_C/MSL_Common/abort_exit.h
#ifndef _MSL_ABORT_EXIT_H
#define _MSL_ABORT_EXIT_H

#ifdef __cplusplus
extern "C" {
#endif

extern void (*__stdio_exit)(void);
extern int __aborting;

int __register_atexit(void (*func)(void));

#ifdef __cplusplus
}
#endif

#endif
