// Reference: SHSM src/MSL_C/MSL_Common/Src/abs.c
#include <stdlib.h>

/*
 * abs
 *
 * Absolute value of an int.
 */
// 0x802B8E88
int abs(int value) {
    return (value < 0) ? -value : value;
}
