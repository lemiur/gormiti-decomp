// Reference: SHSM src/fmod/fmod_dsp_convert_wii.cpp
// Parked (NonMatching): 0/1 exact; FMOD_DSP_Convert_FloatToPCM16 97.83%, a register/schedule residue in the stride setup.
/*
 * fmod_dsp_convert_wii.cpp: the Wii's conversion of the mixer's float samples to 16 bit PCM.
 */
// Names and layout: Gormiti link map and DWARF (fmodex.a fmod_dsp_convert_wii.obj).
// Parameter names are invented (the DWARF records no parameters); destptr, srcptr, len and val are the DWARF's.

#include <libs/FMOD/src/fmod_dspi.h>

// The value of a scaled sample held inside the range of a 16 bit sample.
#define FMOD_PCM16_CLAMP( _val ) ( ( _val ) < -32768 ? -32768 : ( ( _val ) > 32767 ? 32767 : (short)( _val ) ) )

/*
====================
FMOD_DSP_Convert_FloatToPCM16

Converts length samples of floats, srcchannelstep apart, to 16 bit samples destchannelstep apart, scaling each by
volume: four samples at a time, then the remainder one at a time.

The four converted samples of the unrolled loop are an array (name invented): the Final's DWARF keeps the loop's
block but not its local, which the optimiser keeps in registers, and the array's elements are coloured as compiler
objects, which gives retail's registers (four named ints take the strided pointers' registers instead).
Not matched: register/schedule. The pre-allocation schedule issues the destination's 2 * destchannelstep before
the source's 12 * srcchannelstep, so the 3 * srcchannelstep temporary takes r11 instead of retail's r8 (mwtrace
sched: lost on height); every other instruction and register matches.
====================
*/
extern "C" void FMOD_DSP_Convert_FloatToPCM16( void *outbuffer, void *inbuffer, unsigned int length,
                                               int destchannelstep, int srcchannelstep, float volume ) {
    short *destptr = (short *)outbuffer;
    float *srcptr  = (float *)inbuffer;
    unsigned int len;

    len = length >> 2;
    while ( len ) {
        int val[4];

        val[0] = (int)( srcptr[0] * volume );
        val[1] = (int)( srcptr[srcchannelstep] * volume );
        val[2] = (int)( srcptr[srcchannelstep * 2] * volume );
        val[3] = (int)( srcptr[srcchannelstep * 3] * volume );

        destptr[0]                   = FMOD_PCM16_CLAMP( val[0] );
        destptr[destchannelstep]     = FMOD_PCM16_CLAMP( val[1] );
        destptr[destchannelstep * 2] = FMOD_PCM16_CLAMP( val[2] );
        destptr[destchannelstep * 3] = FMOD_PCM16_CLAMP( val[3] );

        srcptr += srcchannelstep * 4;
        destptr += destchannelstep * 4;
        len--;
    }

    len = length & 3;
    while ( len ) {
        int val;

        val = (int)( srcptr[0] * volume );

        destptr[0] = FMOD_PCM16_CLAMP( val );

        srcptr += srcchannelstep;
        destptr += destchannelstep;
        len--;
    }
} // 0x80481A64
