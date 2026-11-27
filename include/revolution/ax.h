// Reference: zeldaret/tp libs/revolution/include/revolution/ax.h
/*
 * ax.h: the RVL SDK's AX audio voice interface. Minimal: only what this project's units use so far; the
 * voice parameter block is left opaque.
 */
#ifndef REVOLUTION_AX_H
#define REVOLUTION_AX_H

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _AXVPB AXVPB;

typedef struct _AXPBADPCMLOOP {
    /* 0x00 */ u16 loop_pred_scale;
    /* 0x02 */ u16 loop_yn1;
    /* 0x04 */ u16 loop_yn2;
} AXPBADPCMLOOP;

void AXSetVoiceAdpcmLoop(AXVPB* vpb, AXPBADPCMLOOP* loop);

#ifdef __cplusplus
}
#endif

#endif
