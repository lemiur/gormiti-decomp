// Reference: SHSM src/MetroTRK/Portable/mem_TRK.c

#include "TRK/mem_TRK.h"
#include "TRK/ppc_mem.h"

/* Copies size bytes from src to dst, front to back. */
// 0x802B15F4
void* TRK_memcpy(void* dst, const void* src, int size) {
    const u8* srcTemp = (const u8*)src;
    u8* dstTemp = (u8*)dst;
    int i;

    for (i = 0; i != size; i++) {
        ppc_writebyte1(dstTemp, ppc_readbyte1(srcTemp));
        srcTemp++;
        dstTemp++;
    }

    return dst;
}

/* Fills size bytes at dst with the low byte of val. */
void TRK_fill_mem(u8* dst, int val, int size) {
    u8 b = val;
    int i;

    for (i = 0; i != size; i++) {
        ppc_writebyte1(dst, b);
        dst++;
    }
} // no copy in retail (dead-stripped or inlined)

/* Fills size bytes at dst with the low byte of val; returns dst. */
// 0x802B1730
void* TRK_memset(void* dst, int val, int size) {
    TRK_fill_mem(dst, val, size);
    return dst;
}
