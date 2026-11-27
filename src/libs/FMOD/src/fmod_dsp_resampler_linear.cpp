/*
 * fmod_dsp_resampler_linear.cpp: FMOD_Resampler_Linear, the software mixer's linearly interpolating resampler.
 * Names and layout: Gormiti link map and DWARF (fmodex.a fmod_dsp_resampler_linear.obj).
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_dsp_resampler_linear.obj)
// Parameter names are invented (the DWARF records no parameters); the locals' names are the DWARF's.

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_dsp_resampler.h>
#include <libs/FMOD/src/fmod_types.h>

/*
====================
FMOD_Resampler_Linear

Writes outlength sample frames of channels samples each to outbuffer, each interpolated between the samples of
inbuffer at the whole part of position and the one after it by the fraction of position, converted to float, and
steps position by speed after every frame. Mono sound (other than 24 bit) and 8 and 16 bit stereo sound are
unrolled four frames at a time. An unknown format writes nothing.
====================
*/
void FMOD_Resampler_Linear( float *outbuffer, int outlength, void *inbuffer, FMOD_SOUND_FORMAT informat,
                            FMOD_UINT64P *position, FMOD_SINT64P *speed, int channels ) {
    float scale = 1.0f;

    switch ( informat ) {
        case FMOD_SOUND_FORMAT_PCM8: {
            signed char *inptr = (signed char *)inbuffer;

            scale *= 1.0f / 128.0f;

            if ( channels == 1 ) {
                float f;
                float a, b, r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r2 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r3 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r4 = ( a * ( 1.0f - f ) ) + ( b * f );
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
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );

                    *outbuffer++ = r1;

                    position->mValue += speed->mValue;
                    len--;
                }
            } else if ( channels == 2 ) {
                float f;
                float l_a, l_b, l_r1, l_r2, l_r3, l_r4;
                float r_a, r_b, r_r1, r_r2, r_r3, r_r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r1 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r1 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r2 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r2 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r3 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r3 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r4 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r4 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    outbuffer[0] = l_r1;
                    outbuffer[1] = r_r1;
                    outbuffer[2] = l_r2;
                    outbuffer[3] = r_r2;
                    outbuffer[4] = l_r3;
                    outbuffer[5] = r_r3;
                    outbuffer[6] = l_r4;
                    outbuffer[7] = r_r4;

                    outbuffer += 8;
                    len--;
                }

                len = outlength & 3;
                while ( len ) {
                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r1 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r1 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );

                    *outbuffer++ = l_r1;
                    *outbuffer++ = r_r1;

                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int   count;
                    float f = (float)position->mLo * ( 1.0f / 4294967296.0f );

                    for ( count = 0; count < channels; count++ ) {
                        float p0 = (float)inptr[( position->mHi * channels ) + count] * scale;
                        float p1 = (float)inptr[( ( position->mHi + 1 ) * channels ) + count] * scale;
                        float r;

                        r            = ( p0 * ( 1.0f - f ) ) + ( p1 * f );
                        *outbuffer++ = r;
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
                float f;
                float a, b, r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r2 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r3 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r4 = ( a * ( 1.0f - f ) ) + ( b * f );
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
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );

                    *outbuffer++ = r1;

                    position->mValue += speed->mValue;
                    len--;
                }
            } else if ( channels == 2 ) {
                float f;
                float l_a, l_b, l_r1, l_r2, l_r3, l_r4;
                float r_a, r_b, r_r1, r_r2, r_r3, r_r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r1 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r1 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r2 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r2 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r3 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r3 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r4 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r4 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );
                    position->mValue += speed->mValue;

                    outbuffer[0] = l_r1;
                    outbuffer[1] = r_r1;
                    outbuffer[2] = l_r2;
                    outbuffer[3] = r_r2;
                    outbuffer[4] = l_r3;
                    outbuffer[5] = r_r3;
                    outbuffer[6] = l_r4;
                    outbuffer[7] = r_r4;

                    outbuffer += 8;
                    len--;
                }

                len = outlength & 3;
                while ( len ) {
                    f    = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    l_a  = (float)inptr[position->mHi * 2] * scale;
                    l_b  = (float)inptr[( position->mHi * 2 ) + 2] * scale;
                    r_a  = (float)inptr[( position->mHi * 2 ) + 1] * scale;
                    r_b  = (float)inptr[( position->mHi * 2 ) + 3] * scale;
                    l_r1 = ( l_a * ( 1.0f - f ) ) + ( l_b * f );
                    r_r1 = ( r_a * ( 1.0f - f ) ) + ( r_b * f );

                    *outbuffer++ = l_r1;
                    *outbuffer++ = r_r1;

                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int   count;
                    float f = (float)position->mLo * ( 1.0f / 4294967296.0f );

                    for ( count = 0; count < channels; count++ ) {
                        float p0 = (float)inptr[( position->mHi * channels ) + count] * scale;
                        float p1 = (float)inptr[( ( position->mHi + 1 ) * channels ) + count] * scale;
                        float r;

                        r            = ( p0 * ( 1.0f - f ) ) + ( p1 * f );
                        *outbuffer++ = r;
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
                // The general loop's count over the channels is kept, but the samples ignore it (it runs once).
                while ( outlength ) {
                    int   count;
                    float r;
                    float f = (float)position->mLo * ( 1.0f / 4294967296.0f );

                    for ( count = 0; count < channels; count++ ) {
                        FMOD_INT24 *s0 = &inptr[position->mHi];
                        FMOD_INT24 *s1 = &inptr[position->mHi + 1];
                        float       p0 = (float)( ( ( s0->val[0] << 8 ) | ( s0->val[1] << 16 ) | ( s0->val[2] << 24 ) ) >> 8 ) * scale;
                        float       p1 = (float)( ( ( s1->val[0] << 8 ) | ( s1->val[1] << 16 ) | ( s1->val[2] << 24 ) ) >> 8 ) * scale;

                        r            = ( p0 * ( 1.0f - f ) ) + ( p1 * f );
                        *outbuffer++ = r;
                    }

                    position->mValue += speed->mValue;
                    outlength--;
                }
            } else {
                while ( outlength ) {
                    int   count;
                    float r;
                    float f = (float)position->mLo * ( 1.0f / 4294967296.0f );

                    for ( count = 0; count < channels; count++ ) {
                        FMOD_INT24 *s0 = &inptr[( position->mHi * channels ) + count];
                        FMOD_INT24 *s1 = &inptr[( ( position->mHi + 1 ) * channels ) + count];
                        float       p0 = (float)( ( ( s0->val[0] << 8 ) | ( s0->val[1] << 16 ) | ( s0->val[2] << 24 ) ) >> 8 ) * scale;
                        float       p1 = (float)( ( ( s1->val[0] << 8 ) | ( s1->val[1] << 16 ) | ( s1->val[2] << 24 ) ) >> 8 ) * scale;

                        r            = ( p0 * ( 1.0f - f ) ) + ( p1 * f );
                        *outbuffer++ = r;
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
                float f;
                float a, b, r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r2 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r3 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r4 = ( a * ( 1.0f - f ) ) + ( b * f );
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
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = (float)inptr[position->mHi] * scale;
                    b  = (float)inptr[position->mHi + 1] * scale;
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );

                    *outbuffer++ = r1;

                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int   count;
                    float f = (float)position->mLo * ( 1.0f / 4294967296.0f );

                    for ( count = 0; count < channels; count++ ) {
                        float p0 = (float)inptr[( position->mHi * channels ) + count] * scale;
                        float p1 = (float)inptr[( ( position->mHi + 1 ) * channels ) + count] * scale;
                        float r;

                        r            = ( p0 * ( 1.0f - f ) ) + ( p1 * f );
                        *outbuffer++ = r;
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
                float f;
                float a, b, r1, r2, r3, r4;
                int   len;

                len = outlength >> 2;
                while ( len ) {
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = inptr[position->mHi];
                    b  = inptr[position->mHi + 1];
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = inptr[position->mHi];
                    b  = inptr[position->mHi + 1];
                    r2 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = inptr[position->mHi];
                    b  = inptr[position->mHi + 1];
                    r3 = ( a * ( 1.0f - f ) ) + ( b * f );
                    position->mValue += speed->mValue;

                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = inptr[position->mHi];
                    b  = inptr[position->mHi + 1];
                    r4 = ( a * ( 1.0f - f ) ) + ( b * f );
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
                    f  = (float)position->mLo * ( 1.0f / 4294967296.0f );
                    a  = inptr[position->mHi];
                    b  = inptr[position->mHi + 1];
                    r1 = ( a * ( 1.0f - f ) ) + ( b * f );

                    *outbuffer++ = r1;

                    position->mValue += speed->mValue;
                    len--;
                }
            } else {
                while ( outlength ) {
                    int   count;
                    float f = (float)position->mLo * ( 1.0f / 4294967296.0f );

                    for ( count = 0; count < channels; count++ ) {
                        float p0 = inptr[( position->mHi * channels ) + count];
                        float p1 = inptr[( ( position->mHi + 1 ) * channels ) + count];
                        float r;

                        r            = ( p0 * ( 1.0f - f ) ) + ( p1 * f );
                        *outbuffer++ = r;
                    }

                    position->mValue += speed->mValue;
                    outlength--;
                }
            }
            break;
        }
    }
} // 0x8048A468
