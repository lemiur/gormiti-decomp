// Reference: SHSM src/MSL_C/MSL_Common/Src/environment.c
#include <stdlib.h>

/*
 * getenv
 *
 * There is no environment on the console: every name is unset.
 */
// 0x802C276C
char* getenv(const char* name) {
    return NULL;
}
