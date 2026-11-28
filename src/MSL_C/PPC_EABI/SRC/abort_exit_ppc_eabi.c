// Reference: Petari src/MSL_C/abort_exit_ppc_eabi.c
#include <stdlib.h>
#include <MSL_C/MSL_Common/abort_exit.h>
#include <MSL_C/MSL_Common/signal.h>

int __aborting = 0;
void (*__stdio_exit)(void) = 0;

/*
 * abort
 *
 * Raises SIGABRT and exits with failure status.
 */
// 0x802C2844
void abort(void) {
    raise(1);
    __aborting = 1;
    exit(1);
}

/*
 * atexit
 *
 * Registers a function to be called at normal program termination.
 */
// 0x802C2878
int atexit(void (*func)(void)) {
    return __register_atexit(func);
}
