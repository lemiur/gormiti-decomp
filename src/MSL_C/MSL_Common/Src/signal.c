// Reference: zeldaret/tp libs/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/signal.c
#include <stdlib.h>
#include <MSL_C/MSL_Common/signal.h>

#define SIGNAL_NUM 7

__signal_func_ptr signal_funcs[SIGNAL_NUM];

/*
 * raise
 *
 * Dispatches signal sig to its registered handler, or exits if none is set.
 */
// 0x802BDEDC
int raise(int sig) {
    __signal_func_ptr signal_func;

    if (sig < 1 || sig > SIGNAL_NUM) {
        return -1;
    }

    signal_func = signal_funcs[sig - 1];

    if (signal_func != (__signal_func_ptr)1) {
        signal_funcs[sig - 1] = (__signal_func_ptr)0;
    }

    if (signal_func == (__signal_func_ptr)1 ||
        (signal_func == (__signal_func_ptr)0 && sig == 1)) {
        return 0;
    }

    if (signal_func == (__signal_func_ptr)0) {
        exit(0);
    }

    (*signal_func)(sig);
    return 0;
}
