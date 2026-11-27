/*
 * fmod_dsp_resampler_multiinput.h: FMOD::DSPResamplerMultiInput, a resampler that mixes several inputs
 * (fmod_dsp_resampler_multiinput.cpp).
 * Header name: Gormiti DWARF (fmod_pluginfactory.cpp's line table); layout: Gormiti DWARF
 * (sibling.exe types DSPResamplerMultiInput), size 0x1B0, no members of its own.
 * Virtuals: retail vtable __vt__Q24FMOD22DSPResamplerMultiInput + Gormiti link map.
 */
#ifndef _FMOD_DSP_RESAMPLER_MULTIINPUT_H
#define _FMOD_DSP_RESAMPLER_MULTIINPUT_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_dsp_resampler.h>

namespace FMOD {

class DSPResamplerMultiInput : public DSPResampler {
public:
    // Overrides of DSPResampler (vtable __vt__Q24FMOD22DSPResamplerMultiInput).
    virtual FMOD_RESULT execute( float *inbuffer, float **outbuffer, unsigned int *length, int inchannels,
                                 int *outchannels, FMOD_SPEAKERMODE speakermode, unsigned int tick );
    virtual FMOD_RESULT addInput( DSPI *target );
};

} // namespace FMOD

#endif /* _FMOD_DSP_RESAMPLER_MULTIINPUT_H */
