// Reference: SHSM src/revolution/os/OSReboot.c
// Reference: zeldaret/tp libs/revolution/src/os/OSReboot.c (OSSetSaveRegion, OSGetSaveRegion, OSGetSavedRegion)
#include <revolution/os.h>

/* Bounds of the arena the reboot code runs in. */
#define REBOOT_ARENA_LO ((void*)0x81280000)
#define REBOOT_ARENA_HI ((void*)0x812F0000)

/* Low-memory word (the disc partition type the previous program ran from) copied into __OSNextPartitionType before rebooting. */

static void* SaveStart = NULL;
static void* SaveEnd = NULL;

/*
 * __OSReboot
 *
 * Boots the DOL at bootDol on the disc with no arguments, passing
 * resetCode as the restart code.
 */
// 0x8039A980
void __OSReboot(u32 resetCode, u32 bootDol) {
    const char* argv;

    OSDisableInterrupts();

    OSSetArenaLo(REBOOT_ARENA_LO);
    OSSetArenaHi(REBOOT_ARENA_HI);

    argv = NULL; /* an empty, NULL-terminated argument list */
    __OSNextPartitionType = __OSLaunchPartitionType;
    __OSBootDol(bootDol, resetCode | OS_RESET_RESTART, &argv);
}

/*
 * OSSetSaveRegion
 *
 * Sets the bounds of the memory region preserved across a reboot. The
 * Debug build checks that the region lies inside MEM1 above 0x80700000.
 */
void OSSetSaveRegion(void* start, void* end) {
    // Debug build: assertion at this point (Gormiti Debug)
    SaveStart = start;
    SaveEnd = end;
} // no copy in retail

/*
 * OSGetSaveRegion
 *
 * Returns the bounds of the memory region preserved across a reboot.
 */
// 0x8039A9F0
void OSGetSaveRegion(void** start, void** end) {
    *start = SaveStart;
    *end = SaveEnd;
}

/*
 * OSGetSavedRegion
 *
 * Returns the bounds of the region the previous program preserved.
 */
void OSGetSavedRegion(void** start, void** end) {
    *start = __OSRebootParams.regionStart;
    *end = __OSRebootParams.regionEnd;
} // no copy in retail
