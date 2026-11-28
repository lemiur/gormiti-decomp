// Reference: SHSM src/MetroTRK/gamedev/cust_connection/utils/gc/MWCriticalSection_gc.c

#include <revolution/os.h>

#include "TRK/MWCriticalSection_gc.h"

/* Nothing to set up: the section is just the saved interrupt state. */
// 0x802B121C
void MWInitializeCriticalSection(u32* section) {}

/* Disables interrupts and keeps the previous state in *section. */
// 0x802B1220
void MWEnterCriticalSection(u32* section) {
    *section = OSDisableInterrupts();
}

/* Restores the interrupt state saved by MWEnterCriticalSection. */
// 0x802B1250
void MWExitCriticalSection(u32* section) {
    OSRestoreInterrupts(*section);
}
