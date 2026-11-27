// Reference: SHSM include/revolution/nand/NANDOpenClose.h
#ifndef REVOLUTION_NAND_NANDOPENCLOSE_H
#define REVOLUTION_NAND_NANDOPENCLOSE_H

#include <revolution/fs.h>
#include <revolution/nand.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Library-internal declarations owned by revolution/nand/NANDOpenClose.c. */

s32 nandSafeOpen(const char* path, NANDFileInfo* info, u8 accType, void* buf, u32 length, BOOL privilege_flag, BOOL simple_flag);
s32 nandSafeClose(NANDFileInfo* info, BOOL simple_flag);

#ifdef __cplusplus
}
#endif

#endif
