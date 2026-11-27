#ifndef REVOLUTION_OS_OSCRC_H
#define REVOLUTION_OS_OSCRC_H

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

u16 OSCalcCRC16(const void* data, u32 length);
u32 OSCalcCRC32(const void* data, u32 length);

#ifdef __cplusplus
}
#endif

#endif
