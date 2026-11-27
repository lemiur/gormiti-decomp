/*
 * fmod_dsp_codecpool.h: FMOD::DSPCodecPool, a pool of DSPCodec units a system hands out to its streams
 * (fmod_dsp_codecpool.cpp).
 * Header name: Gormiti DWARF (fmod_pluginfactory.cpp's line table); layout: Gormiti DWARF
 * (sibling.exe types DSPCodecPool), size 0x110. Method names and signatures: Gormiti link map
 * (fmodex.a fmod_dsp_codecpool.obj, all UNUSED); parameter names and return types invented.
 */
#ifndef _FMOD_DSP_CODECPOOL_H
#define _FMOD_DSP_CODECPOOL_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_dsp.h>

namespace FMOD {

class DSPCodec;
class SystemI;

class DSPCodecPool {
public:
    SystemI       *mSystem;                            // 0x00
    int            mNumDSPCodecs;                      // 0x04
    DSPCodec     **mPool;                              // 0x08
    bool           mAllocated[256];                    // 0x0C
    unsigned char *mReadBuffer;                        // 0x10C

    FMOD_RESULT init( FMOD_DSP_CATEGORY category, int resamplerpcmblocksize, int numdspcodecs ); // no copy in retail (dead-stripped)
    FMOD_RESULT close();                               // no copy in retail (dead-stripped)
    FMOD_RESULT alloc( DSPCodec **dspcodec );          // no copy in retail (dead-stripped)
    FMOD_RESULT areAnyFree();                          // no copy in retail (dead-stripped)
};

} // namespace FMOD

#endif /* _FMOD_DSP_CODECPOOL_H */
