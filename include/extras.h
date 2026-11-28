// Reference: SHSM include/extras.h
#ifndef _MSL_EXTRAS_H
#define _MSL_EXTRAS_H

#include <stddef.h>

// Metrowerks non-ANSI string extensions.

#ifdef __cplusplus
extern "C" {
#endif

char* strlwr(char* str);
int stricmp(const char* str1, const char* str2);
int strnicmp(const char* str1, const char* str2, size_t n);
char* strupr(char* str);

#ifdef __cplusplus
}
#endif

#endif
