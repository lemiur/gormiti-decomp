// Reference: SHSM include/fmod/fmod_dsp_codec.h
/*
 * FMOD::DSPCodec: DSP unit for streaming/compressed sound playback via codecs (fmod_dsp_codec.cpp).
 * Layout: Gormiti DWARF (sibling.exe types DSPCodec), size 0x498.
 */
#ifndef _FMOD_DSP_CODEC_H
#define _FMOD_DSP_CODEC_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codec.h>
#include <libs/FMOD/src/fmod_codec_raw.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_dsp_resampler.h>
#include <libs/FMOD/src/fmod_file_memory.h>

namespace FMOD {

class DSPCodecPool;

class DSPCodec : public DSPResampler {
public:
    DSPCodecPool          *mPool;                      // 0x1B0
    MemoryFile             mMemoryFile;                // 0x1B4
    unsigned int           mPosition;                  // 0x350
    unsigned int           mNewPosition;               // 0x354
    unsigned int           mSetPosIncrementPrev;       // 0x358
    unsigned int           mLoopCountIncrementPrev;    // 0x35C
    int                    mPoolIndex;                 // 0x360
    int                    mSubSoundListCurrent;       // 0x364
    int                    mSubSoundListNum;           // 0x368
    FMOD_CODEC_WAVEFORMAT  mWaveFormat;                // 0x36C
    Codec                 *mCodec;                     // 0x494

    virtual FMOD_RESULT release( bool freethis );
};

/*
 * FMOD::DSPCodecRaw: a DSPCodec that carries its own raw PCM codec (PluginFactory::createDSP builds it
 * for FMOD_DSP_CATEGORY_DSPCODECRAW). No DWARF type: the layout is from createDSP's constructor
 * (the codec at 0x48A8) and the weak vtable __vt__Q24FMOD11DSPCodecRaw, which repeats DSPCodec's slots.
 * Member names invented; what fills the 0x4410 bytes before the codec is unconfirmed.
 */
class DSPCodecRaw : public DSPCodec {
public:
    unsigned char mBufferMemory[0x4410];               // 0x498, unconfirmed contents
    CodecRaw      mCodecMemory;                        // 0x48A8
};

} // namespace FMOD

#endif /* _FMOD_DSP_CODEC_H */
