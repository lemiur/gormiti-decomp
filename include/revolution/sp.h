// Reference: zeldaret/tp libs/dolphin/include/dolphin/sp.h
// SP: sound tables for AX. A table, as written by the SDK's sound tools, lists each sound's sample format, rate and
// ARAM addresses (relative to the table's base until SPInitSoundTable makes them absolute); SPPrepareSound loads one
// entry into a voice.
#ifndef REVOLUTION_SP_H
#define REVOLUTION_SP_H

#include <revolution/ax.h>
#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* An ADPCM sound's decoder state and its loop context. */
typedef struct {
    AXPBADPCM adpcm;
    AXPBADPCMLOOP adpcmloop;
} SPADPCM;

typedef struct {
    /* 0x00 */ u32 type; /* sample format and looping (0: ADPCM, 1: ADPCM looped, 2: PCM16, 3: PCM16 looped, 4: PCM8,
                            5: PCM8 looped) */
    /* 0x04 */ u32 sampleRate;
    /* 0x08 */ u32 loopAddr;
    /* 0x0C */ u32 loopEndAddr;
    /* 0x10 */ u32 endAddr;
    /* 0x14 */ u32 currentAddr;
    /* 0x18 */ SPADPCM* adpcm;
} SPSoundEntry;

typedef struct {
    /* 0x00 */ u32 entries;
    /* 0x04 */ SPSoundEntry sound[1]; /* entries of them, followed by the ADPCM sounds' SPADPCM records */
} SPSoundTable;

void SPInitSoundTable(SPSoundTable* table, u32 aramBase, u32 zeroBase);
SPSoundEntry* SPGetSoundEntry(SPSoundTable* table, u32 index);
void SPPrepareSound(SPSoundEntry* sound, AXVPB* axvpb, u32 sampleRate);
void SPPrepareEnd(SPSoundEntry* sound, AXVPB* axvpb);

#ifdef __cplusplus
}
#endif

#endif
