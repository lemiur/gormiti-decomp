// Reference: SHSM include/revolution/wud.h
#ifndef REVOLUTION_WUD_H
#define REVOLUTION_WUD_H

/*
 * Wii remote driver (WUD). Only the memory callouts the BTE stack's GKI calls are declared so far.
 */

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Allocator callouts the stack's GKI uses for its buffer pools (defined in WUD.c). */
void* App_MEMalloc(u32 size);
BOOL App_MEMfree(void* pBlock);

#ifdef __cplusplus
}
#endif

#endif
