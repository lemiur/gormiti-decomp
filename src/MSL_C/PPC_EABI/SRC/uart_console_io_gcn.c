// Reference: SHSM src/MSL_C/PPC_EABI/Src/uart_console_io_gcn.c
/* Unit name unconfirmed: MSL uart_console_io_gcn.c, as in the public decomps; no DOL string names the file. */

#include <MSL_C/MSL_Common/console_io.h>
#include <revolution/euart.h>
#include <revolution/os.h>

/* OSGetConsoleType bit set on a development target with a debugger attached (no UART output then). */
#define CONSOLE_TYPE_TDEV 0x20000000

/*
 * __init_uart_console
 *
 * Initializes the UART at 57600 baud on first use.
 */
static int __init_uart_console(void) {
    int err = 0;
    static int initialized = 0;

    if (initialized == 0) {
        err = InitializeUART(kBaud57600);

        if (err == 0) {
            initialized = 1;
        }
    }

    return err;
}

/*
 * __write_console
 *
 * Writes the console stream to the UART, opening it at 57600 baud on first
 * use; on a development target the text goes to the debugger instead.
 * Returns 1 when the UART fails, 0 otherwise.
 */
// 0x802C2774
__declspec(weak) int __write_console(__file_handle handle, unsigned char* buffer, size_t* count, void* idle_proc) {
    if ((OSGetConsoleType() & CONSOLE_TYPE_TDEV) == 0) {
        if (__init_uart_console() != 0) {
            return 1;
        }

        if (WriteUARTN(buffer, *count) != 0) {
            *count = 0;
            return 1;
        }
    }

    __TRK_write_console(handle, buffer, count, idle_proc);
    return 0;
}
