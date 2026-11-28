// Reference: SHSM include/revolution/wenc.h
// Reference: ThePlayerRolo/sdk_2009-12-11 include/revolution/wenc.h
// Reference: yannicksuter/mscharged-decomp libs/RVL_SDK/include/revolution/wenc/wenc.h (WENC_FLAG_USER_INFO)
// Reference: doldecomp/ogws include/revolution/WENC/wenc.h (the WENCInfo members)
#ifndef REVOLUTION_WENC_H
#define REVOLUTION_WENC_H

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Wii Remote speaker ADPCM encoder. */

/* Flags of WENCGetEncodeData. */
enum {
    WENC_FLAG_USER_INFO = 1 << 0 /* continue from the state in WENCInfo (clear: start a new stream) */
};

/* Encoder state carried from one packet to the next (0x20 bytes). */
typedef struct WENCInfo {
    /* 0x00 */ s32 xn;  /* the last decoded sample */
    /* 0x04 */ s32 dl;  /* the quantiser step */
    /* 0x08 */ s32 qn;  /* the last quantised difference */
    /* 0x0C */ s32 dn;  /* the residue of the last difference */
    /* 0x10 */ s32 dlh; /* the step halved */
    /* 0x14 */ s32 dlq; /* the step quartered */
    /* 0x18 */ u8 padding[8]; // pad: doldecomp/ogws WENCInfo
} WENCInfo;

s32 WENCGetEncodeData(WENCInfo* info, u32 flag, const s16* pcmData, s32 samples, u8* adpcmData);

#ifdef __cplusplus
}
#endif

#endif
