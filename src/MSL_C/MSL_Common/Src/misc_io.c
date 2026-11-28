// Reference: SHSM src/MSL_C/MSL_Common/Src/misc_io.c
#include <MSL_C/MSL_Common/abort_exit.h>
#include <MSL_C/MSL_Common/ansi_files.h>
#include <MSL_C/MSL_Common/misc_io.h>

/*
 * __stdio_atexit
 *
 * Registers the stream cleanup (__close_all) to run at exit; called the
 * first time a console stream is written.
 */
// 0x802BA2C4
void __stdio_atexit(void) {
    __stdio_exit = __close_all;
}
