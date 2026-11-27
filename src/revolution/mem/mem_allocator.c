// Reference: SHSM src/revolution/mem/mem_allocator.c
// Reference: zeldaret/tp libs/revolution/src/mem/mem_allocator.c
#include <revolution/mem.h>

/*
 * AllocatorAllocForExpHeap_
 *
 * Allocator callback: allocates from the bound expanded heap at the stored alignment.
 */
// 0x803BE7F0
static void* AllocatorAllocForExpHeap_(MEMAllocator* allocator, u32 size) {
    return MEMAllocFromExpHeapEx(allocator->pHeap, size, allocator->heapParam1);
}

/*
 * AllocatorFreeForExpHeap_
 *
 * Allocator callback: frees into the bound expanded heap.
 */
// 0x803BE800
static void AllocatorFreeForExpHeap_(MEMAllocator* allocator, void* memBlock) {
    MEMFreeToExpHeap(allocator->pHeap, memBlock);
}

/*
 * MEMAllocFromAllocator
 *
 * Allocates through the allocator's own alloc callback.
 */
// 0x803BE810
void* MEMAllocFromAllocator(MEMAllocator* allocator, u32 size) {
    return (*allocator->pFunc->pfAlloc)(allocator, size);
}

/*
 * MEMFreeToAllocator
 *
 * Frees through the allocator's own free callback.
 */
// 0x803BE820
void MEMFreeToAllocator(MEMAllocator* allocator, void* memBlock) {
    (*allocator->pFunc->pfFree)(allocator, memBlock);
}

/*
 * MEMInitAllocatorForExpHeap
 *
 * Binds an allocator to an expanded heap with a fixed alignment.
 */
// 0x803BE830
void MEMInitAllocatorForExpHeap(MEMAllocator* allocator, MEMHeapHandle heap,
                                int align) {
    static const MEMAllocatorFunc sAllocatorFunc = {
        AllocatorAllocForExpHeap_,
        AllocatorFreeForExpHeap_
    };

    allocator->pFunc = &sAllocatorFunc;
    allocator->pHeap = heap;
    allocator->heapParam1 = align;
    allocator->heapParam2 = 0;
}
