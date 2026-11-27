// Reference: SHSM include/stdio.h
#ifndef _MSL_STDIO_H
#define _MSL_STDIO_H

/* MSL C standard I/O. Only the formatted-output functions and sscanf are declared so far. */

#include <stdarg.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EOF (-1)

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

int printf(const char* format, ...);
int vprintf(const char* format, va_list arg);
int vsprintf(char* buffer, const char* format, va_list arg);
int vsnprintf(char* buffer, size_t n, const char* format, va_list arg);
int sprintf(char* buffer, const char* format, ...);
int snprintf(char* buffer, size_t n, const char* format, ...);
int sscanf(const char* s, const char* format, ...);

#ifdef __cplusplus
}
#endif

#endif
