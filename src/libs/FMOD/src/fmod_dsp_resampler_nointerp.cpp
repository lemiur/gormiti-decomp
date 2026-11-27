/*
 * fmod_dsp_resampler_nointerp.cpp: FMOD_Resampler_NoInterp, the software mixer's nearest-sample resampler.
 * Names and layout: Gormiti link map and DWARF (fmodex.a fmod_dsp_resampler_nointerp.obj).
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_dsp_resampler_nointerp.obj)
// Parameter names are invented (the DWARF records no parameters); scale, inptr, len, count, r1 to r4, p0 to p3, s
// and s0 are the DWARF's.

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_dsp_resampler.h>
#include <libs/FMOD/src/fmod_types.h>

/*
====================
FMOD_Resampler_NoInterp

Writes outlength sample frames of channels samples each to outbuffer, each the sample of inbuffer at the whole
part of position, converted to float, and steps position by speed after every frame. Mono sound is unrolled four
frames at a time. An unknown format writes nothing.
====================
*/
void FMOD_Resampler_NoInterp( float *outbuffer, int outlength, void *inbuffer, FMOD_SOUND_FORMAT informat,
                              FMOD_UINT64P *position, FMOD_SINT64P *speed, int channels ) {
    float scale = 1.0f;

    switch ( informat ) {
        case FMOD_SOUND_FORMAT_PCM8: {
            signed char *inptr = (signed char *)inbuffer;

            scale *= 1.0f / 128.0f;

            if ( channels == 1 ) {
                float r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    r1 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r2 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r3 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r4 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;

                    outbuffer[0] = r1;
                    outbuffer[1] = r2;
                    outbuffer[2] = r3;
                    outbuffer[3] = r4;

                    outbuffer += 4;
                    len--;
                }

                len = outlength & 3;
                while ( len ) {
                    *outbuffer++ = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int count;

                    for ( count = 0; count < channels; count++ ) {
                        *outbuffer++ = (float)inptr[( position->mHi * channels ) + count] * scale;
                    }

                    position->mValue += speed->mValue;
                    outlength--;
                }
            }
            break;
        }
        case FMOD_SOUND_FORMAT_PCM16: {
            short *inptr = (short *)inbuffer;

            scale /= 32768.0f;

            if ( channels == 1 ) {
                float r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    r1 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r2 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r3 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r4 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;

                    outbuffer[0] = r1;
                    outbuffer[1] = r2;
                    outbuffer[2] = r3;
                    outbuffer[3] = r4;

                    outbuffer += 4;
                    len--;
                }

                len = outlength & 3;
                while ( len ) {
                    *outbuffer++ = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int count;

                    for ( count = 0; count < channels; count++ ) {
                        *outbuffer++ = (float)inptr[( position->mHi * channels ) + count] * scale;
                    }

                    position->mValue += speed->mValue;
                    outlength--;
                }
            }
            break;
        }
        case FMOD_SOUND_FORMAT_PCM24: {
            FMOD_INT24 *inptr = (FMOD_INT24 *)inbuffer;

            scale /= 8388608.0f;

            if ( channels == 1 ) {
                int len;

                len = outlength >> 2;
                while ( len ) {
                    FMOD_INT24 *s;
                    float       p0, p1, p2, p3;

                    s  = &inptr[position->mHi];
                    p0 = (float)( ( ( s->val[0] << 8 ) | ( s->val[1] << 16 ) | ( s->val[2] << 24 ) ) >> 8 ) * scale;
                    position->mValue += speed->mValue;
                    s  = &inptr[position->mHi];
                    p1 = (float)( ( ( s->val[0] << 8 ) | ( s->val[1] << 16 ) | ( s->val[2] << 24 ) ) >> 8 ) * scale;
                    position->mValue += speed->mValue;
                    s  = &inptr[position->mHi];
                    p2 = (float)( ( ( s->val[0] << 8 ) | ( s->val[1] << 16 ) | ( s->val[2] << 24 ) ) >> 8 ) * scale;
                    position->mValue += speed->mValue;
                    s  = &inptr[position->mHi];
                    p3 = (float)( ( ( s->val[0] << 8 ) | ( s->val[1] << 16 ) | ( s->val[2] << 24 ) ) >> 8 ) * scale;
                    position->mValue += speed->mValue;

                    outbuffer[0] = p0;
                    outbuffer[1] = p1;
                    outbuffer[2] = p2;
                    outbuffer[3] = p3;

                    outbuffer += 4;
                    len--;
                }

                len = outlength & 3;
                while ( len ) {
                    FMOD_INT24 *s0;
                    float       p0;

                    s0 = &inptr[position->mHi];
                    p0 = (float)( ( ( s0->val[0] << 8 ) | ( s0->val[1] << 16 ) | ( s0->val[2] << 24 ) ) >> 8 ) * scale;

                    *outbuffer++ = p0;
                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int count;

                    for ( count = 0; count < channels; count++ ) {
                        FMOD_INT24 *s0;
                        float       p0;

                        s0 = &inptr[( position->mHi * channels ) + count];
                        p0 = (float)( ( ( s0->val[0] << 8 ) | ( s0->val[1] << 16 ) | ( s0->val[2] << 24 ) ) >> 8 ) * scale;

                        *outbuffer++ = p0;
                    }

                    position->mValue += speed->mValue;
                    outlength--;
                }
            }
            break;
        }
        case FMOD_SOUND_FORMAT_PCM32: {
            int *inptr = (int *)inbuffer;

            scale /= 2147483648.0f;

            if ( channels == 1 ) {
                float r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    r1 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r2 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r3 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    r4 = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;

                    outbuffer[0] = r1;
                    outbuffer[1] = r2;
                    outbuffer[2] = r3;
                    outbuffer[3] = r4;

                    outbuffer += 4;
                    len--;
                }

                len = outlength & 3;
                while ( len ) {
                    *outbuffer++ = (float)inptr[position->mHi] * scale;
                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int count;

                    for ( count = 0; count < channels; count++ ) {
                        *outbuffer++ = (float)inptr[( position->mHi * channels ) + count] * scale;
                    }

                    position->mValue += speed->mValue;
                    outlength--;
                }
            }
            break;
        }
        case FMOD_SOUND_FORMAT_PCMFLOAT: {
            float *inptr = (float *)inbuffer;

            if ( channels == 1 ) {
                float r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    r1 = inptr[position->mHi];
                    position->mValue += speed->mValue;
                    r2 = inptr[position->mHi];
                    position->mValue += speed->mValue;
                    r3 = inptr[position->mHi];
                    position->mValue += speed->mValue;
                    r4 = inptr[position->mHi];
                    position->mValue += speed->mValue;

                    outbuffer[0] = r1;
                    outbuffer[1] = r2;
                    outbuffer[2] = r3;
                    outbuffer[3] = r4;

                    outbuffer += 4;
                    len--;
                }

                len = outlength & 3;
                while ( len ) {
                    *outbuffer++ = inptr[position->mHi];
                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int count;

                    for ( count = 0; count < channels; count++ ) {
                        *outbuffer++ = inptr[( position->mHi * channels ) + count];
                    }

                    position->mValue += speed->mValue;
                    outlength--;
                }
            }
            break;
        }
    }
} // 0x8048D15C
