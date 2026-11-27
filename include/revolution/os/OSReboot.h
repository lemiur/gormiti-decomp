// Reference: SHSM include/revolution/os/OSReboot.h
#ifndef REVOLUTION_OS_OSREBOOT_H
#define REVOLUTION_OS_OSREBOOT_H

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void __OSReboot(u32 resetCode, u32 bootDol);
void OSSetSaveRegion(void* start, void* end);
void OSGetSaveRegion(void** start, void** end);
void OSGetSavedRegion(void** start, void** end);

#ifdef __cplusplus
}
#endif

#endif
