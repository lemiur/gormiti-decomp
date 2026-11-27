// Reference: zeldaret/tp libs/revolution/include/revolution/os/OSCache.h
/*
 * OSCache.h: the RVL SDK's cache control. Minimal: only what this project's units use so far.
 */
#ifndef REVOLUTION_OS_OSCACHE_H
#define REVOLUTION_OS_OSCACHE_H

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void DCFlushRange(void* addr, u32 nBytes);

#ifdef __cplusplus
}
#endif

#endif
