// unit name: lint.c (the map's object name)
//
// Long-integer arithmetic used by the WPAD extension certificate check (__wpadCertCalcModX, __wpadCertCalcModY,
// __wpadCertVerifyParamY, __wpadCertWork in WPAD.c). No public reference has this file: every body is reconstructed
// from the target's code. Parameter and local names are invented.
//
// A number is an array of u32: element 0 holds the count of digit words, elements 1..count the 32-bit digits, least
// significant first (tp libs/revolution/src/wpad/__wpad.h sizes such buffers as LINT_NUM_MAX_BUFSIZ).

#include <string.h>

#include <revolution/types.h>
#include <revolution/wpad/__wpad.h>

/*
====================
LINTCmp

Compares two numbers: 1 if a > b, -1 if a < b, 0 if equal. A longer number is the larger one.
====================
*/
// 0x80385920
int LINTCmp(u32* a, u32* b) {
    u32 aLen = a[0];
    u32* aDigits = &a[1];
    u32 bLen = b[0];
    u32* bDigits = &b[1];
    int i;

    if (aLen > bLen) {
        return 1;
    }
    if (aLen < bLen) {
        return -1;
    }

    for (i = (int)aLen - 1; i >= 0; i--) {
        if (aDigits[i] > bDigits[i]) {
            return 1;
        }
        if (aDigits[i] < bDigits[i]) {
            return -1;
        }
    }

    return 0;
}

/*
====================
LINTLshift

dst = src << shift.
====================
*/
// 0x803859A0
void LINTLshift(u32* dst, u32* src, u32 shift) {
    u32 i;
    u32 len = src[0];
    u32* srcDigits = &src[1];
    u32* dstDigits = &dst[1];
    u32 wordShift = shift / 32;
    u32 bitShift = shift % 32;
    u64 carry;

    for (i = 0; i < wordShift; i++) {
        dstDigits[i] = 0;
    }

    carry = 0;
    for (i = 0; i < len; i++) {
        carry += (u64)srcDigits[i] << bitShift;
        dstDigits[i + wordShift] = (u32)(carry & 0xFFFFFFFF); // low word
        carry = (carry >> 32) & 0xFFFFFFFF; // high word
    }
    dstDigits[i + wordShift] = (u32)carry;

    dst[0] = len + wordShift;
    if (carry != 0) {
        dst[0]++;
    }
}

/*
====================
LINTMsb

Returns the bit length of a number (the position of its most significant set bit, counting from 1).
====================
*/
// 0x80385C70
int LINTMsb(u32* a) {
    int i;
    u32 len = a[0];
    u32 top = a[len];
    int bits = 32;

    for (i = 0; i < 32; i++, bits--) {
        if ((0x80000000 >> i) & top) { // scan from the top bit down
            break;
        }
    }

    return (len - 1) * 32 + bits;
}

/*
====================
LINTSub

dst = a - b, for a >= b.
Quirks kept (R36): the trim of the digit count starts at dstDigits[len], one word past the top digit the loop
wrote, which is harmless only while that word is zero; the second borrow test reads bDigits[i] also for i >= bLen.
====================
*/
// 0x80385D50
void LINTSub(u32* dst, u32* a, u32* b) {
    u32 i;
    u32 len = a[0];
    u32* aDigits = &a[1];
    u32 bLen = b[0];
    u32* bDigits = &b[1];
    u32* dstDigits = &dst[1];
    u64 borrow = 0;

    for (i = 0; i < len; i++) {
        dstDigits[i] = aDigits[i] - (u32)borrow;
        borrow = dstDigits[i] > 0xFFFFFFFF - borrow; // borrow out of the word
        if (i < bLen) {
            dstDigits[i] -= bDigits[i];
        }
        if (dstDigits[i] > 0xFFFFFFFF - bDigits[i]) { // borrow out of the word
            borrow++;
        }
    }

    while (len != 0 && dstDigits[len] == 0) {
        len--;
    }
    dst[0] = len + 1;
}

/*
====================
LINTMul

dst = a * b. Only the first 32 digit words of dst are cleared (the product of two 16-word numbers, the size
the certificate code uses).
Not matched: register/schedule residue (wall.exe: which register takes the high word of the sum, 19 rows).
====================
*/
// 0x80385E60
void LINTMul(u32* dst, u32* a, u32* b) {
    u32 j;
    u32 i;
    u32 aLen = a[0];
    u32 bLen = b[0];
    u32* aDigits = &a[1];
    u32* bDigits = &b[1];
    u32* dstDigits = &dst[1];
    u64 carry = 0;

    dst[0] = 1;
    memset(dstDigits, 0, 32 * sizeof(u32));

    if ((a[0] == 1 && a[1] == 0) || (b[0] == 1 && b[1] == 0)) {
        return;
    }

    for (j = 0; j < bLen; j++) {
        carry = 0;
        for (i = 0; i < aLen; i++) {
            carry += dstDigits[i + j] + (u64)aDigits[i] * bDigits[j];
            dstDigits[i + j] = (u32)(carry & 0xFFFFFFFF); // low word
            carry = (carry & 0xFFFFFFFF00000000) >> 32; // high word
        }
        dstDigits[j + i] = (u32)carry;
    }

    if (carry == 0) {
        dst[0] = aLen + bLen - 1;
    } else {
        dst[0] = aLen + bLen;
    }
}
