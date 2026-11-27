/*
 * fmod_dsp_convert.cpp: FMOD::DSPI::convert, the conversion of sample data between the PCM formats and the
 * float format of the DSP network.
 * Names and layout: Gormiti link map and DWARF (fmodex.a fmod_dsp_convert.obj).
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_dsp_convert.obj)
// Parameter names are invented (the DWARF records no parameters); destptr, srcptr, len, count and val are the
// DWARF's.

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_dspi.h>
#include <libs/FMOD/src/fmod_types.h>

// The value of a scaled sample held inside the range of an 8 bit sample (name invented).
#define FMOD_PCM8_CLAMP( _val ) ( ( _val ) < -128 ? -128 : ( ( _val ) > 127 ? 127 : (signed char)( _val ) ) )

namespace FMOD {

/*
====================
DSPI::convert

Converts length samples from inbuffer, srcchannelstep samples apart, to outbuffer, destchannelstep samples apart,
scaling each by volume. One side must be float: PCM8, PCM16, PCM24, PCM32 or float input to float output, or float
input to PCM8, PCM16 (FMOD_DSP_Convert_FloatToPCM16), PCM24, PCM32 or float output, clamped to the output's range.
Any other pair is FMOD_ERR_DSP_FORMAT; an unknown format on the float side converts nothing.

The four converted samples of the PCM8 output's unrolled loop are an array (name invented): the Final's DWARF
keeps the loop's block but not its local (as in FMOD_DSP_Convert_FloatToPCM16).
====================
*/
FMOD_RESULT DSPI::convert( void *outbuffer, void *inbuffer, FMOD_SOUND_FORMAT outformat, FMOD_SOUND_FORMAT informat,
                           unsigned int length, int destchannelstep, int srcchannelstep, float volume ) {
    if ( outformat == FMOD_SOUND_FORMAT_PCMFLOAT ) {
        float *destptr = (float *)outbuffer;

        switch ( informat ) {
            case FMOD_SOUND_FORMAT_PCM8: {
                signed char *srcptr = (signed char *)inbuffer;
                unsigned int len;

                volume *= 1.0f / 128.0f;

                len = length >> 3;
                while ( len ) {
                    destptr[0]                   = (float)srcptr[0] * volume;
                    destptr[destchannelstep]     = (float)srcptr[srcchannelstep] * volume;
                    destptr[destchannelstep * 2] = (float)srcptr[srcchannelstep * 2] * volume;
                    destptr[destchannelstep * 3] = (float)srcptr[srcchannelstep * 3] * volume;
                    destptr[destchannelstep * 4] = (float)srcptr[srcchannelstep * 4] * volume;
                    destptr[destchannelstep * 5] = (float)srcptr[srcchannelstep * 5] * volume;
                    destptr[destchannelstep * 6] = (float)srcptr[srcchannelstep * 6] * volume;
                    destptr[destchannelstep * 7] = (float)srcptr[srcchannelstep * 7] * volume;
                    destptr += destchannelstep * 8;
                    srcptr += srcchannelstep * 8;
                    len--;
                }

                len = length & 7;
                while ( len ) {
                    destptr[0] = (float)srcptr[0] * volume;
                    destptr += destchannelstep;
                    srcptr += srcchannelstep;
                    len--;
                }
                break;
            }
            case FMOD_SOUND_FORMAT_PCM16: {
                short *srcptr = (short *)inbuffer;
                unsigned int len;

                volume /= 32768.0f;

                len = length >> 3;
                while ( len ) {
                    destptr[0]                   = (float)srcptr[0] * volume;
                    destptr[destchannelstep]     = (float)srcptr[srcchannelstep] * volume;
                    destptr[destchannelstep * 2] = (float)srcptr[srcchannelstep * 2] * volume;
                    destptr[destchannelstep * 3] = (float)srcptr[srcchannelstep * 3] * volume;
                    destptr[destchannelstep * 4] = (float)srcptr[srcchannelstep * 4] * volume;
                    destptr[destchannelstep * 5] = (float)srcptr[srcchannelstep * 5] * volume;
                    destptr[destchannelstep * 6] = (float)srcptr[srcchannelstep * 6] * volume;
                    destptr[destchannelstep * 7] = (float)srcptr[srcchannelstep * 7] * volume;
                    destptr += destchannelstep * 8;
                    srcptr += srcchannelstep * 8;
                    len--;
                }

                len = length & 7;
                while ( len ) {
                    destptr[0] = (float)srcptr[0] * volume;
                    destptr += destchannelstep;
                    srcptr += srcchannelstep;
                    len--;
                }
                break;
            }
            case FMOD_SOUND_FORMAT_PCM24: {
                FMOD_INT24 *srcptr = (FMOD_INT24 *)inbuffer;
                unsigned int count;

                volume /= 8388608.0f;

                for ( count = 0; count < length; count++ ) {
                    int val;

                    // The original's bug: the second and third bytes are indexed by the channel step, so
                    // only a step of 1 reads the sample's own bytes.
                    val = srcptr->val[0] << 8;
                    val |= srcptr->val[srcchannelstep] << 16;
                    val |= srcptr->val[srcchannelstep * 2] << 24;

                    destptr[0] = (float)( val >> 8 ) * volume;
                    srcptr += srcchannelstep;
                    destptr += destchannelstep;
                }
                break;
            }
            case FMOD_SOUND_FORMAT_PCM32: {
                int *srcptr = (int *)inbuffer;
                unsigned int len;

                volume /= 2147483648.0f;

                len = length >> 2;
                while ( len ) {
                    destptr[0]                   = (float)srcptr[0] * volume;
                    destptr[destchannelstep]     = (float)srcptr[srcchannelstep] * volume;
                    destptr[destchannelstep * 2] = (float)srcptr[srcchannelstep * 2] * volume;
                    destptr[destchannelstep * 3] = (float)srcptr[srcchannelstep * 3] * volume;
                    destptr += destchannelstep * 4;
                    srcptr += srcchannelstep * 4;
                    len--;
                }

                len = length & 3;
                while ( len ) {
                    destptr[0] = (float)srcptr[0] * volume;
                    destptr += destchannelstep;
                    srcptr += srcchannelstep;
                    len--;
                }
                break;
            }
            case FMOD_SOUND_FORMAT_PCMFLOAT: {
                float *srcptr = (float *)inbuffer;
                unsigned int len;

                len = length >> 2;
                while ( len ) {
                    destptr[0]                   = srcptr[0] * volume;
                    destptr[destchannelstep]     = srcptr[srcchannelstep] * volume;
                    destptr[destchannelstep * 2] = srcptr[srcchannelstep * 2] * volume;
                    destptr[destchannelstep * 3] = srcptr[srcchannelstep * 3] * volume;
                    destptr += destchannelstep * 4;
                    srcptr += srcchannelstep * 4;
                    len--;
                }

                len = length & 3;
                while ( len ) {
                    destptr[0] = srcptr[0] * volume;
                    destptr += destchannelstep;
                    srcptr += srcchannelstep;
                    len--;
                }
                break;
            }
        }
    } else {
        float *srcptr = (float *)inbuffer;

        if ( informat != FMOD_SOUND_FORMAT_PCMFLOAT ) {
            return FMOD_ERR_DSP_FORMAT;
        }

        // The PCMFLOAT case cannot be reached here (float output took the branch above); retail still emits it.
        switch ( outformat ) {
            case FMOD_SOUND_FORMAT_PCM8: {
                signed char *destptr = (signed char *)outbuffer;
                unsigned int len;

                volume *= 128.0f;

                len = length >> 2;
                while ( len ) {
                    int val[4];

                    val[0] = (int)( srcptr[0] * volume );
                    val[1] = (int)( srcptr[srcchannelstep] * volume );
                    val[2] = (int)( srcptr[srcchannelstep * 2] * volume );
                    val[3] = (int)( srcptr[srcchannelstep * 3] * volume );

                    destptr[0]                   = FMOD_PCM8_CLAMP( val[0] );
                    destptr[destchannelstep]     = FMOD_PCM8_CLAMP( val[1] );
                    destptr[destchannelstep * 2] = FMOD_PCM8_CLAMP( val[2] );
                    destptr[destchannelstep * 3] = FMOD_PCM8_CLAMP( val[3] );

                    srcptr += srcchannelstep * 4;
                    destptr += destchannelstep * 4;
                    len--;
                }

                len = length & 3;
                while ( len ) {
                    int val;

                    val = (int)( srcptr[0] * volume );

                    destptr[0] = FMOD_PCM8_CLAMP( val );

                    srcptr += srcchannelstep;
                    destptr += destchannelstep;
                    len--;
                }
                break;
            }
            case FMOD_SOUND_FORMAT_PCM16: {
                volume *= 32768.0f;

                FMOD_DSP_Convert_FloatToPCM16( outbuffer, srcptr, length, destchannelstep, srcchannelstep, volume );
                break;
            }
            case FMOD_SOUND_FORMAT_PCM24: {
                FMOD_INT24 *destptr = (FMOD_INT24 *)outbuffer;
                unsigned int count;

                volume *= 8388608.0f;

                for ( count = 0; count < length; count++ ) {
                    int val;

                    val = (int)( srcptr[0] * volume );
                    val = val < -8388608 ? -8388608 : ( val > 8388607 ? 8388607 : val ); // the 24 bit range

                    destptr->val[0] = (unsigned char)( val & 0xFF );
                    destptr->val[1] = (unsigned char)( ( val >> 8 ) & 0xFF );
                    destptr->val[2] = (unsigned char)( ( val >> 16 ) & 0xFF );
                    destptr += destchannelstep;
                    srcptr += srcchannelstep;
                }
                break;
            }
            case FMOD_SOUND_FORMAT_PCM32: {
                int *destptr = (int *)outbuffer;
                unsigned int count;

                volume *= 2147483648.0f;

                for ( count = 0; count < length; count++ ) {
                    float val = srcptr[0] * volume;

                    // The 32 bit range, its lower bound one above INT_MIN (the original's choice).
                    destptr[0] = val < -2147483648.0f ? -2147483647 : ( val > 2147483648.0f ? 2147483647 : (int)val );
                    destptr += destchannelstep;
                    srcptr += srcchannelstep;
                }
                break;
            }
            case FMOD_SOUND_FORMAT_PCMFLOAT: {
                float *destptr = (float *)outbuffer;
                unsigned int count;

                for ( count = 0; count < length; count++ ) {
                    float val = srcptr[0] * volume;

                    destptr[0] = val < -1.0f ? -1.0f : ( val > 1.0f ? 1.0f : val );
                    destptr += destchannelstep;
                    srcptr += srcchannelstep;
                }
                break;
            }
        }
    }

    return FMOD_OK;
} // 0x80487C58

} // namespace FMOD
