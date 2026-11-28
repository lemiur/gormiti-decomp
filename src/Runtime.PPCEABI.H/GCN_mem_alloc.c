// Reference: doldecomp/ogws src/runtime/GCN_mem_alloc.c
// Reference: SMGCommunity/Petari src/Runtime/GCN_mem_alloc.c

#include <revolution/os.h>
#include <stddef.h>

/* Initializes a default OS heap from remaining arena memory. */
static inline void InitDefaultHeap(void) {
    void* start;
    void* end;

    OSReport("GCN_Mem_Alloc.c : InitDefaultHeap. No Heap Available\n");
    OSReport("Metrowerks CW runtime library initializing default heap\n");

    start = OSGetArenaLo();
    end = OSGetArenaHi();

    start = OSInitAlloc(start, end, 1);
    OSSetArenaLo(start);

    start = (void*)OSRoundUp32B(start);
    end = (void*)OSRoundDown32B(end);

    OSSetCurrentHeap(OSCreateHeap(start, end));
    OSSetArenaLo(end);
}

/* Allocates size bytes from the current OS heap, initializing it if needed. */
// 0x802D3B00
DECL_WEAK void* __sys_alloc(size_t size) {
    if (__OSCurrHeap == -1) {
        InitDefaultHeap();
    }

    return OSAllocFromHeap(__OSCurrHeap, size);
}

/* Frees block back to the current OS heap, initializing it if needed. */
// 0x802D3BB8
DECL_WEAK void __sys_free(void* block) {
    if (__OSCurrHeap == -1) {
        InitDefaultHeap();
    }

    OSFreeToHeap(__OSCurrHeap, block);
}
