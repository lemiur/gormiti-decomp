// Reference: SHSM src/rwsdk/src/plcore/resmem.c
// Unit name: Gormiti DWARF and link map (RwCore.a resmem.obj); type and static names: Gormiti DWARF.
/*
 * resmem.c: the resource heap. A heap manages a caller's memory area as a list of blocks in
 * address order, each behind a 32-byte header; allocation takes the first free block that is
 * large enough and splits off what is left, and freeing merges a block with its free neighbours.
 */
#include <libs/Spirit/Graphics/src/RwCore/plcore/resmem.h>

/*
 * Splits block after size bytes; the rest becomes a new free block, merged with a free next block.
 * The DWARF records newBlock only: next (the block after this one) is a local the optimiser drops.
 */
static void splitBlock(rwResHeapBlockHeader* block, RwUInt32 size) {
    rwResHeapBlockHeader* next = block->next;
    rwResHeapBlockHeader* newBlock =
        (rwResHeapBlockHeader*)((RwUInt8*)block + size + sizeof(rwResHeapBlockHeader));

    if (next != NULL && (~next->flags & rwRESHEAPBLOCKUSED)) {
        newBlock->next = next->next;
        newBlock->size = block->next->size + (block->size - size);
    } else {
        newBlock->next = next;
        newBlock->size = block->size - size - sizeof(rwResHeapBlockHeader);
    }

    block->next = newBlock;
    newBlock->flags = 0;
    newBlock->prev = block;
    if (newBlock->next != NULL) {
        newBlock->next->prev = newBlock;
    }

    block->size = size;
    newBlock->heap = block->heap;
} // 0x803477B8

/* Makes the memory area ptr (size bytes) a heap of one free block; FALSE if it is too small. */
RwBool _rwResHeapInit(void* ptr, RwUInt32 size) {
    rwResHeapHeader* heap = (rwResHeapHeader*)ptr;
    rwResHeapBlockHeader* block;
    RwInt32 blockSize;

    block = (rwResHeapBlockHeader*)(((RwUInt32)heap + sizeof(rwResHeapHeader) + rwRESHEAPALIGN - 1) &
                              ~(rwRESHEAPALIGN - 1));
    blockSize = (((RwUInt32)heap + size) & ~(rwRESHEAPALIGN - 1)) - (RwUInt32)block -
                sizeof(rwResHeapBlockHeader);
    if (blockSize < rwRESHEAPALIGN) {
        return FALSE;
    }

    block->heap = heap;
    block->next = NULL;
    block->prev = NULL;
    block->flags = 0;
    block->size = blockSize;

    heap->firstBlock = block;
    heap->firstFreeBlock = block;

    return TRUE;
} // 0x80347844

/* Closes a heap; the memory area stays the caller's. */
RwBool _rwResHeapClose(void* ptr) {
    return TRUE;
} // 0x80347894

/* Frees the block whose memory is ptr, merging it with its free neighbours. */
void _rwResHeapFree(void* ptr) {
    rwResHeapBlockHeader* block = (rwResHeapBlockHeader*)ptr - 1;
    rwResHeapHeader* heap;
    rwResHeapBlockHeader* prev;
    rwResHeapBlockHeader* next;

    block->flags = 0;
    heap = block->heap;
    prev = block->prev;
    next = block->next;

    if (heap->firstFreeBlock == NULL || block < heap->firstFreeBlock) {
        heap->firstFreeBlock = block;
    }

    if (prev != NULL && (~prev->flags & rwRESHEAPBLOCKUSED)) {
        prev->next = next;
        if (next != NULL) {
            next->prev = prev;
        }
        prev->size += block->size + sizeof(rwResHeapBlockHeader);
        block = prev;
    }

    if (next != NULL && (~next->flags & rwRESHEAPBLOCKUSED)) {
        block->next = next->next;
        if (next->next != NULL) {
            next->next->prev = block;
        }
        block->size += next->size + sizeof(rwResHeapBlockHeader);
    }
} // 0x8034789C

/* Allocates size bytes from a heap: the first free block large enough; NULL if there is none. */
void* _rwResHeapAlloc(void* ptr, RwUInt32 size) {
    rwResHeapHeader* heap = (rwResHeapHeader*)ptr;
    rwResHeapBlockHeader* found = NULL;
    rwResHeapBlockHeader* block;

    size += rwRESHEAPALIGN - 1;
    size &= ~(rwRESHEAPALIGN - 1);

    for (block = heap->firstFreeBlock; block != NULL && found == NULL; block = block->next) {
        if ((~block->flags & rwRESHEAPBLOCKUSED) && block->size >= size) {
            found = block;
        }
    }

    if (found == NULL) {
        return NULL;
    }

    /* Split only when the newBlock can hold a header and a block of its own. */
    if (found->size > size + sizeof(rwResHeapBlockHeader) + rwRESHEAPALIGN) {
        splitBlock(found, size);
    }

    if (found == heap->firstFreeBlock) {
        do {
            heap->firstFreeBlock = heap->firstFreeBlock->next;
        } while (heap->firstFreeBlock != NULL && (heap->firstFreeBlock->flags & rwRESHEAPBLOCKUSED));
    }

    found->flags = rwRESHEAPBLOCKUSED;

    return found + 1;
} // 0x80347954
