// Reference: SHSM src/Runtime.PPCEABI.H/__mem.c
// Reference: xbret/xenoblade libs/PowerPC_EABI_Support/src/Runtime/__mem.c (strlen)
// Reference: zeldaret/tp libs/PowerPC_EABI_Support/Runtime/Src/__mem.c (__fill_mem, memset)
//
// The Metrowerks runtime's memory primitives. __fill_mem and memset sit in .init so the startup code can
// clear sections before .text is usable; strlen is in .text.
#include <string.h>

/* Fills n bytes at dst with val: bytes up to word alignment, then 32-byte blocks, then words, then the tail. */
// 0x80005F34
__declspec(section ".init") void __fill_mem(void* dst, int val, size_t n) {
    unsigned long v = (unsigned char)val;
    unsigned long i;

    ((unsigned char*)dst) = ((unsigned char*)dst) - 1;

    if (n >= 32) {
        i = (~(unsigned long)dst) & 3;

        if (i) {
            n -= i;

            do {
                *++(((unsigned char*)dst)) = v;
            } while (--i);
        }

        if (v) {
            v |= v << 24 | v << 16 | v << 8;
        }

        ((unsigned long*)dst) = ((unsigned long*)(((unsigned char*)dst) + 1)) - 1;

        i = n >> 5;

        if (i) {
            do {
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
            } while (--i);
        }

        i = (n & 31) >> 2;

        if (i) {
            do {
                *++((unsigned long*)dst) = v;
            } while (--i);
        }

        ((unsigned char*)dst) = ((unsigned char*)(((unsigned long*)dst) + 1)) - 1;

        n &= 3;
    }

    if (n) {
        do {
            *++((unsigned char*)dst) = v;
        } while (--n);
    }
}

/* Fills n bytes at dst with val and returns dst. */
// 0x80005FE8
__declspec(section ".init") void* memset(void* dst, int val, size_t n) {
    __fill_mem(dst, val, n);

    return dst;
}

/* Returns the length of str. */
// 0x802D1270
__declspec(weak) size_t strlen(const char* str) {
    size_t len = -1;
    unsigned char* p = (unsigned char*)str - 1;

    do {
        len++;
    } while (*++p);

    return len;
}
