// Reference: SHSM src/MetroTRK/Os/dolphin/target_options.c

#include "TRK/target_options.h"

/* Whether console and file output go through the serial link. */
static u8 bUseSerialIO;

/* Selects whether console and file output go through the serial link. */
// 0x802B60B0
void SetUseSerialIO(u8 serialIO) {
    bUseSerialIO = serialIO;
}

/* Returns whether console and file output go through the serial link. */
// 0x802B60B8
u8 GetUseSerialIO(void) {
    return bUseSerialIO;
}
