// Reference: SHSM include/revolution/os.h
#ifndef REVOLUTION_OS_H
#define REVOLUTION_OS_H

/*
 * RVL SDK operating system interface. Only the parts the BTE glue and FMOD use are declared so far; the umbrella
 * includes the OS headers that exist in this tree.
 */

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OSPhysicalToCached(paddr) ((void*)((u32)(paddr) + 0x80000000))
#define OSCachedToPhysical(caddr) ((u32)(caddr) - 0x80000000)

#define OSRoundUp32B(x) (((u32)(x) + 32 - 1) & ~(32 - 1))
#define OSRoundDown32B(x) (((u32)(x)) & ~(32 - 1))

#ifdef __cplusplus
}
#endif

#include <revolution/os/OSAlarm.h>
#include <revolution/os/OSAlloc.h>
#include <revolution/os/OSCache.h>
#include <revolution/os/OSContext.h>
#include <revolution/os/OSError.h>
#include <revolution/os/OSInterrupt.h>
#include <revolution/os/OSMutex.h>
#include <revolution/os/OSSemaphore.h>
#include <revolution/os/OSThread.h>
#include <revolution/os/OSTime.h>

#endif
