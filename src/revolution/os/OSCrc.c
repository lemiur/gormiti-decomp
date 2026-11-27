// Not in the public references: rebuilt from the bytes. The link map names the object's two functions
// (OSCalcCRC16, dead-stripped with its table, and OSCalcCRC32) and the function-local table
// @LOCAL@OSCalcCRC32__FPCvUl@crc32_table, whose mangled owner gives the parameter types.
#include <revolution/os.h>

/*
 * OSCalcCRC32
 *
 * Returns the CRC-32 (IEEE 802.3, reflected polynomial 0xEDB88320) of the length bytes at data, computed a
 * nibble at a time from a 16-entry table, low nibble first.
 */
u32 OSCalcCRC32(const void* data, u32 length) {
    static const u32 crc32_table[16] = {
        0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
        0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
    };
    u32 crc;
    const u8* ptr;
    u32 byte;

    crc = 0xFFFFFFFF;
    ptr = (const u8*)data;

    while (length--) {
        byte = *ptr;
        crc = (crc >> 4) ^ crc32_table[(crc ^ byte) & 0xF];
        crc = (crc >> 4) ^ crc32_table[(crc ^ (byte >> 4)) & 0xF];
        ptr++;
    }

    return ~crc;
} // 0x803A03F0
