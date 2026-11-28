// Reference: SHSM src/MetroTRK/Processor/ppc/Export/targsupp.c

#include "TRK/targsupp.h"

// ORIGINAL-ASM: traps into the debugger, which services the request (twui); assembly in tp's and xenoblade's targsupp.s
/* Read or write request on an open host file. */
// 0x802B0F84
asm u32 TRKAccessFile(u32 command, u32 handle, u32* count, u8* buffer) {
    nofralloc
    twi 31, r0, 0
    blr
}

// ORIGINAL-ASM: traps into the debugger, which services the request (twui); assembly in tp's and xenoblade's targsupp.s
/* Open request for a host file. */
// 0x802B0F8C
asm u32 TRKOpenFile(u32 command, u32 path, u32* handle, u8* name) {
    nofralloc
    twi 31, r0, 0
    blr
}

// ORIGINAL-ASM: traps into the debugger, which services the request (twui); assembly in tp's and xenoblade's targsupp.s
/* Close request for a host file. */
// 0x802B0F94
asm u32 TRKCloseFile(u32 command, u32 handle) {
    nofralloc
    twi 31, r0, 0
    blr
}

// ORIGINAL-ASM: traps into the debugger, which services the request (twui); assembly in tp's and xenoblade's targsupp.s
/* Seek request on a host file. */
// 0x802B0F9C
asm u32 TRKPositionFile(u32 command, u32 handle, u32* position, u8* seekMode) {
    nofralloc
    twi 31, r0, 0
    blr
}
