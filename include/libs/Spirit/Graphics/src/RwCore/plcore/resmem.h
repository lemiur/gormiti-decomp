// Reference: SHSM include/rwsdk/plcore/resmem.h ("retail" in this file's comments is SHSM's retail build)
#ifndef RWSDK_PLCORE_RESMEM_H
#define RWSDK_PLCORE_RESMEM_H

#include <libs/Spirit/Graphics/rwtypes.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Blocks of a resource heap start on, and are sized in, steps of this many bytes. Name invented. */
#define rwRESHEAPALIGN 32

/* A block's flag: the block is allocated. Name invented. */
#define rwRESHEAPBLOCKUSED 0x1

struct rwResHeapHeader;

/*
 * rwResHeapBlockHeader: the header in front of every block of a resource heap; the blocks form a list
 * in address order. Names: Gormiti DWARF.
 */
typedef struct rwResHeapBlockHeader {
    struct rwResHeapHeader* heap;               /* 0x0: the heap the block belongs to */
    struct rwResHeapBlockHeader* next;          /* 0x4: the block after this one */
    struct rwResHeapBlockHeader* prev;          /* 0x8: the block before this one */
    RwUInt32 size;                              /* 0xC: bytes after the header */
    RwUInt32 flags;                             /* 0x10: rwRESHEAPBLOCKUSED */
    RwUInt32 pad[3];                            /* 0x14 pad: the DWARF name; the header fills rwRESHEAPALIGN bytes */
} rwResHeapBlockHeader;

/* rwResHeapHeader: a heap of blocks inside a caller's memory area, at its start. Names: Gormiti DWARF. */
typedef struct rwResHeapHeader {
    rwResHeapBlockHeader* firstBlock;           /* 0x0 */
    rwResHeapBlockHeader* firstFreeBlock;       /* 0x4: no free block lies before it */
} rwResHeapHeader;

RwBool _rwResHeapInit(void* ptr, RwUInt32 size);
RwBool _rwResHeapClose(void* ptr);
void _rwResHeapFree(void* ptr);
void* _rwResHeapAlloc(void* ptr, RwUInt32 size);

#ifdef __cplusplus
}
#endif

#endif
