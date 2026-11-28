// Unit name and boundary: Gormiti link map (fmodex.a fmod_channel_realmanual3d.obj) and DWARF
/*
 * fmod_channel_realmanual3d.cpp: FMOD::ChannelRealManual3D, the base of the real channels that FMOD pans
 * in 3D itself. set2DFreqVolumePanFor3D turns the channel's 3D position relative to the listener into
 * pan values (or per-speaker levels) for each subchannel. Reconstructed from retail with the names,
 * locals and line table of the Gormiti DWARF (fmod_channel_realmanual3d.cpp).
 */

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_3d.h>
#include <libs/FMOD/src/fmod_channel_realmanual3d.h>
#include <libs/FMOD/src/fmod_channeli.h>
#include <libs/FMOD/src/fmod_dspi.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// MSL's cos and sin; include/math.h does not declare them yet (they belong there).
extern "C" double cos( double x );
extern "C" double sin( double x );

namespace FMOD {

// The angle's fixed-point arc tangent: the direction is scaled to integers, angles carry 10 fraction
// bits (names invented; the same helper is inlined in fmod_eventparameteri and fmod_systemi).
#define ANGLE_INPUT_SCALE   256.0f
#define FIXED_PI_4          804     // pi / 4 << 10
#define FIXED_3PI_4         2412    // 3 pi / 4 << 10
#define FIXED_PI            3216    // pi << 10

/*
====================
fixedAtan2Degrees

The angle of the vector (x, y) from the x axis, in whole degrees, 0 to 359 (0 for the zero vector).
A fast approximation of atan2 in fixed point. Name invented; no out-of-line copy in retail.
====================
*/
static inline int fixedAtan2Degrees( int y, int x ) {
    int abs_y;
    int angle;

    if ( x == 0 && y == 0 ) {
        return 0;
    }

    y <<= 10;
    x <<= 10;
    abs_y = abs( y ) + 1;
    if ( x >= 0 ) {
        angle = FIXED_PI_4 - ( ( ( x - abs_y ) / ( ( x + abs_y ) >> 10 ) ) * FIXED_PI_4 >> 10 );
    } else {
        angle = FIXED_3PI_4 - ( ( ( x + abs_y ) / ( ( abs_y - x ) >> 10 ) ) * FIXED_PI_4 >> 10 );
    }
    if ( y < 0 ) {
        angle = -angle;
    }

    angle *= 180;
    angle /= FIXED_PI;
    if ( angle < 0 ) {
        angle += 360;
    } else if ( angle >= 360 ) {
        angle -= 360;
    }

    return angle;
}

/*
====================
ChannelRealManual3D::ChannelRealManual3D
====================
*/
ChannelRealManual3D::ChannelRealManual3D() {
    mAngleToListener = 0.0f;
} // 0x80457FF0

/*
====================
ChannelRealManual3D::alloc

Resets the angle to the listener for the new voice.
====================
*/
FMOD_RESULT ChannelRealManual3D::alloc() {
    mAngleToListener = 0.0f;

    return ChannelReal::alloc();
} // 0x80458034

/*
====================
ChannelRealManual3D::set2DFreqVolumePanFor3D

Pans the voice from the channel's 3D position: with one listener, the direction to the sound gives
each subchannel a left/right and front/back pan (spread apart by the channel's spread angle); the
pans become per-speaker levels between the two speakers around each direction, mixed with the
channel's 2D pan by its 3D pan level. Then sets the frequency and volume.
====================
*/
FMOD_RESULT ChannelRealManual3D::set2DFreqVolumePanFor3D() {
    float lrpan[16] = { 0 }, fbpan[16] = { 0 };
    int   subchannel, numsubchannels;
    float lrpan_base = 0, fbpan_base = 0, m_angle = 0;
    bool  monospread = false;

    if ( !( mMode & FMOD_3D ) ) {
        return FMOD_OK;
    }

    if ( mSound ) {
        if ( mSound->mSubSampleParent ) {
            numsubchannels = mSound->mSubSampleParent->mChannels;
        } else {
            numsubchannels = mSound->mChannels;
        }
    } else if ( mDSP ) {
        numsubchannels = mDSP->mDescription.channels;
    } else {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ( mSystem->mNumListeners == 1 ) {
        FMOD_VECTOR currdiff;
        FMOD_VECTOR front, right;
        FMOD_VECTOR position;
        float       distance;

        position = mParent->mPosition3D;

        if ( mMode & FMOD_3D_HEADRELATIVE ) {
            front.x  = 0;
            front.y  = 0;
            front.z  = 1.0f;
            right.x  = 1.0f;
            right.y  = 0;
            right.z  = 0;
            currdiff = position;
        } else {
            front = mSystem->mListener[0].mFront;
            right = mSystem->mListener[0].mRight;
            FMOD_Vector_Subtract( &position, &mSystem->mListener[0].mPosition, &currdiff );
        }

        if ( mSystem->mFlags & FMOD_INIT_3D_RIGHTHANDED ) {
            front.z    = -front.z;
            currdiff.z = -currdiff.z;
        }

        distance = FMOD_Vector_GetLength( &currdiff );
        if ( distance <= 0 ) {
            currdiff.x = 0;
            currdiff.y = 0;
            currdiff.z = 0;
        } else {
            currdiff.x /= distance;
            currdiff.y /= distance;
            currdiff.z /= distance;
        }

        // Written out: FMOD_Vector_DotProduct schedules the loads differently from the target.
        lrpan_base = currdiff.x * right.x + currdiff.y * right.y + currdiff.z * right.z;
        fbpan_base = currdiff.x * front.x + currdiff.y * front.y + currdiff.z * front.z;

        if ( lrpan_base > 1.01f || lrpan_base < -1.01f ) {
            return FMOD_ERR_INVALID_VECTOR;
        }
        if ( fbpan_base > 1.01f || fbpan_base < -1.01f ) {
            return FMOD_ERR_INVALID_VECTOR;
        }

        lrpan_base = lrpan_base > 1.0f ? 1.0f : lrpan_base;
        lrpan_base = lrpan_base < -1.0f ? -1.0f : lrpan_base;
        fbpan_base = fbpan_base > 1.0f ? 1.0f : fbpan_base;
        fbpan_base = fbpan_base < -1.0f ? -1.0f : fbpan_base;

        m_angle = (float)fixedAtan2Degrees( (int)( ANGLE_INPUT_SCALE * lrpan_base ),
                                            (int)( ANGLE_INPUT_SCALE * fbpan_base ) );

        mAngleToListener = (float)acos( fbpan_base ) * ( 180.0f / FMOD_PI );

        float radian_spread = FMOD_PI * mParent->mSpread / 180.0f;

        if ( mParent->mSpread != 0 && numsubchannels == 1 ) {
            monospread     = true;
            numsubchannels = 2;
        }

        for ( subchannel = 0; subchannel < numsubchannels; subchannel++ ) {
            if ( mParent->mSpread == 0 || numsubchannels == 1 ) {
                lrpan[subchannel] = lrpan_base;
                fbpan[subchannel] = fbpan_base;
            } else {
                float spread_pos = 0;
                // RULE-EXCEPTION: R30, the DWARF declares theta, cost and sint at their assignments (theta
                // first); the target gives cost the higher register (f22, theta f21), which needs cost and
                // sint declared before theta.
                float sint, cost, theta;

                // Where each subchannel sits across the spread, -1 to 1, in the speaker order of a
                // multichannel sound; the centre and LFE subchannels stay at the sound's direction.
                switch ( numsubchannels ) {
                    case 4: {
                        switch ( subchannel ) {
                            case 0: spread_pos = -1.0f; break;
                            case 1: spread_pos = 1.0f; break;
                            case 2: spread_pos = 0; break;
                            case 3: spread_pos = 0; break;
                        }
                        break;
                    }
                    case 6: {
                        switch ( subchannel ) {
                            case 0: spread_pos = -0.5f; break;
                            case 1: spread_pos = 0.5f; break;
                            case 2: spread_pos = 0; break;
                            case 3: spread_pos = 0; break;
                            case 4: spread_pos = -1.0f; break;
                            case 5: spread_pos = 1.0f; break;
                        }
                        break;
                    }
                    case 8: {
                        switch ( subchannel ) {
                            case 0: spread_pos = -0.333f; break;
                            case 1: spread_pos = 0.333f; break;
                            case 2: spread_pos = 0; break;
                            case 3: spread_pos = 0; break;
                            case 4: spread_pos = -1.0f; break;
                            case 5: spread_pos = 1.0f; break;
                            case 6: spread_pos = -0.667f; break;
                            case 7: spread_pos = 0.667f; break;
                        }
                        break;
                    }
                    default: {
                        spread_pos = -1.0f + ( 2.0f * subchannel / ( numsubchannels - 1 ) );
                        break;
                    }
                }

                theta = -0.5f * spread_pos * radian_spread;
                cost  = (float)cos( theta );
                sint  = (float)sin( theta );

                lrpan[subchannel] = cost * lrpan_base - sint * fbpan_base;
                fbpan[subchannel] = cost * fbpan_base + sint * lrpan_base;
            }
        }
    }

    setFrequency( mParent->mFrequency );

    if ( mSystem->mSpeakerMode != FMOD_SPEAKERMODE_MONO && mSystem->mSpeakerMode != FMOD_SPEAKERMODE_RAW ) {
        float speakerlevel[FMOD_SPEAKER_MAX][16];
        int   numspeakers = 0, numrealspeakers = 0;
        int   subchannel;

        memset( speakerlevel, 0, sizeof( speakerlevel ) );

        for ( subchannel = 0; subchannel < numsubchannels; subchannel++ ) {
            speakerlevel[FMOD_SPEAKER_LOW_FREQUENCY][subchannel] =
                mSystem->mSpeaker[FMOD_SPEAKER_LOW_FREQUENCY].mActive ? mParent->mSpeakerLFE : 0;
        }

        if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_STEREO ) {
            numspeakers     = 2;
            numrealspeakers = 2;
        } else if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_PROLOGIC ) {
            numspeakers     = 5;
            numrealspeakers = 6;
        } else if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_QUAD ) {
            numspeakers     = 4;
            numrealspeakers = 4;
        } else if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_SURROUND ) {
            numspeakers     = 5;
            numrealspeakers = 5;
        } else if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_5POINT1 ) {
            numspeakers     = 5;
            numrealspeakers = 6;
        } else if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_7POINT1 ) {
            numspeakers     = 7;
            numrealspeakers = 8;
        }

        if ( mParent->m3DPanLevel > 0 ) {
            for ( subchannel = 0; subchannel < numsubchannels; subchannel++ ) {
                if ( fbpan[subchannel] == 0 && lrpan[subchannel] == 0 ) {
                    float level = 1.4142135f / numspeakers;

                    speakerlevel[FMOD_SPEAKER_FRONT_LEFT][subchannel]   = mSystem->mSpeaker[FMOD_SPEAKER_FRONT_LEFT].mActive ? level : 0;
                    speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][subchannel]  = mSystem->mSpeaker[FMOD_SPEAKER_FRONT_RIGHT].mActive ? level : 0;
                    speakerlevel[FMOD_SPEAKER_FRONT_CENTER][subchannel] = mSystem->mSpeaker[FMOD_SPEAKER_FRONT_CENTER].mActive ? level : 0;
                    speakerlevel[FMOD_SPEAKER_BACK_LEFT][subchannel]    = mSystem->mSpeaker[FMOD_SPEAKER_BACK_LEFT].mActive ? level : 0;
                    speakerlevel[FMOD_SPEAKER_BACK_RIGHT][subchannel]   = mSystem->mSpeaker[FMOD_SPEAKER_BACK_RIGHT].mActive ? level : 0;
                    speakerlevel[FMOD_SPEAKER_SIDE_LEFT][subchannel]    = mSystem->mSpeaker[FMOD_SPEAKER_SIDE_LEFT].mActive ? level : 0;
                    speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][subchannel]   = mSystem->mSpeaker[FMOD_SPEAKER_SIDE_RIGHT].mActive ? level : 0;
                } else {
                    int speaker, xzangle;

                    if ( lrpan[subchannel] == lrpan_base && fbpan[subchannel] == fbpan_base ) {
                        xzangle = (int)m_angle;
                    } else {
                        xzangle = fixedAtan2Degrees( (int)( ANGLE_INPUT_SCALE * lrpan[subchannel] ),
                                                     (int)( ANGLE_INPUT_SCALE * fbpan[subchannel] ) );
                    }

                    if ( mSystem->mSpeakerList[0] ) {
                        if ( !mSystem->mSpeakerList[1] ) {
                            speakerlevel[mSystem->mSpeakerList[0]->mSpeaker][subchannel] = 1.0f;
                        } else {
                            for ( speaker = 1; speaker < numspeakers + 1; speaker++ ) {
                                FMOD_SPEAKER speakerA, speakerB;
                                int          angleA, angleB;

                                angleA = mSystem->mSpeakerList[speaker - 1]->mXZAngle;
                                angleB = mSystem->mSpeakerList[speaker] ? mSystem->mSpeakerList[speaker]->mXZAngle
                                                                        : mSystem->mSpeakerList[0]->mXZAngle + 360;
                                speakerA = mSystem->mSpeakerList[speaker - 1]->mSpeaker;
                                speakerB = mSystem->mSpeakerList[speaker] ? mSystem->mSpeakerList[speaker]->mSpeaker
                                                                          : mSystem->mSpeakerList[0]->mSpeaker;

                                if ( angleA == angleB ) {
                                    continue;
                                }

                                if ( ( xzangle >= angleA && xzangle < angleB ) ||
                                     ( xzangle + 360 >= angleA && xzangle + 360 < angleB ) ) {
                                    float pan;

                                    if ( xzangle < angleA ) {
                                        pan = (float)( xzangle + 360 - angleA ) / (float)( angleB - angleA );
                                    } else {
                                        pan = (float)( xzangle - angleA ) / (float)( angleB - angleA );
                                    }

                                    speakerlevel[speakerA][subchannel] = (float)sqrt( 1.0f - pan );
                                    speakerlevel[speakerB][subchannel] = (float)sqrt( pan );
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }

        if ( numsubchannels > 1 ) {
            int   speaker;
            float levels[96] = { 0 };
            int   numinputlevels;

            if ( mParent->m3DPanLevel < 1.0f ) {
                float _3dmix = mParent->m3DPanLevel, _2dmix = 1.0f - _3dmix;

                if ( mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_PAN ||
                     mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_SPEAKERMIX ) {
                    float fl = 0, fr = 0, c = 0, lfe = 0, bl = 0, br = 0, sl = 0, sr = 0;

                    if ( mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_PAN ) {
                        float pan = ( mParent->mPan + 1.0f ) / 2.0f;
                        float l, r;

                        if ( pan <= 0.5f ) {
                            l = 1.0f;
                            r = pan * 2.0f;
                        } else {
                            l = ( 1.0f - pan ) * 2.0f;
                            r = 1.0f;
                        }

                        if ( numsubchannels == 2 && !( mSound->mDefaultChannelMask & SOUNDI_CHANNELMASK_ALLMONO ) ) {
                            fl  = l;
                            fr  = r;
                            c   = 0;
                            lfe = 0;
                            bl  = 0;
                            br  = 0;
                            sl  = 0;
                            sr  = 0;
                        } else {
                            fl  = l;
                            fr  = r;
                            c   = 1.0f;
                            lfe = 1.0f;
                            bl  = l;
                            br  = r;
                            sl  = l;
                            sr  = r;
                        }
                    } else if ( mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_SPEAKERMIX ) {
                        fl  = mParent->mSpeakerFL;
                        fr  = mParent->mSpeakerFR;
                        c   = mParent->mSpeakerC;
                        lfe = mParent->mSpeakerLFE;
                        bl  = mParent->mSpeakerBL;
                        br  = mParent->mSpeakerBR;
                        sl  = mParent->mSpeakerSL;
                        sr  = mParent->mSpeakerSR;
                    }

                    FMOD_SPEAKERMAPTYPE speakermap = FMOD_SPEAKERMAPTYPE_DEFAULT;

                    if ( mSound ) {
                        if ( mSound->mDefaultChannelMask & SOUNDI_CHANNELMASK_ALLMONO ) {
                            speakermap = FMOD_SPEAKERMAPTYPE_ALLMONO;
                        } else if ( mSound->mDefaultChannelMask & SOUNDI_CHANNELMASK_ALLSTEREO ) {
                            speakermap = FMOD_SPEAKERMAPTYPE_ALLSTEREO;
                        } else if ( mSound->mDefaultChannelMask & SOUNDI_CHANNELMASK_51_PROTOOLS ) {
                            speakermap = FMOD_SPEAKERMAPTYPE_51_PROTOOLS;
                        }
                    }

                    DSPI::calculateSpeakerLevels( fl, fr, c, lfe, bl, br, sl, sr, mSystem->mSpeakerMode, numsubchannels,
                                                  speakermap, levels, &numinputlevels );

                    for ( subchannel = 0; subchannel < numsubchannels; subchannel++ ) {
                        speakerlevel[FMOD_SPEAKER_FRONT_LEFT][subchannel]   = ( speakerlevel[FMOD_SPEAKER_FRONT_LEFT][subchannel] * _3dmix ) + ( levels[( numinputlevels * FMOD_SPEAKER_FRONT_LEFT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][subchannel]  = ( speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][subchannel] * _3dmix ) + ( levels[( numinputlevels * FMOD_SPEAKER_FRONT_RIGHT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_FRONT_CENTER][subchannel] = ( speakerlevel[FMOD_SPEAKER_FRONT_CENTER][subchannel] * _3dmix ) + ( levels[( numinputlevels * FMOD_SPEAKER_FRONT_CENTER ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_BACK_LEFT][subchannel]    = ( speakerlevel[FMOD_SPEAKER_BACK_LEFT][subchannel] * _3dmix ) + ( levels[( numinputlevels * FMOD_SPEAKER_BACK_LEFT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_BACK_RIGHT][subchannel]   = ( speakerlevel[FMOD_SPEAKER_BACK_RIGHT][subchannel] * _3dmix ) + ( levels[( numinputlevels * FMOD_SPEAKER_BACK_RIGHT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_SIDE_LEFT][subchannel]    = ( speakerlevel[FMOD_SPEAKER_SIDE_LEFT][subchannel] * _3dmix ) + ( levels[( numinputlevels * FMOD_SPEAKER_SIDE_LEFT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][subchannel]   = ( speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][subchannel] * _3dmix ) + ( levels[( numinputlevels * FMOD_SPEAKER_SIDE_RIGHT ) + subchannel] * _2dmix );
                    }
                } else if ( mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_SPEAKERLEVELS && mParent->mLevels ) {
                    numinputlevels = mSystem->mMaxInputChannels;

                    for ( subchannel = 0; subchannel < numsubchannels; subchannel++ ) {
                        speakerlevel[FMOD_SPEAKER_FRONT_LEFT][subchannel]   = ( speakerlevel[FMOD_SPEAKER_FRONT_LEFT][subchannel] * _3dmix ) + ( mParent->mLevels[( numinputlevels * FMOD_SPEAKER_FRONT_LEFT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][subchannel]  = ( speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][subchannel] * _3dmix ) + ( mParent->mLevels[( numinputlevels * FMOD_SPEAKER_FRONT_RIGHT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_FRONT_CENTER][subchannel] = ( speakerlevel[FMOD_SPEAKER_FRONT_CENTER][subchannel] * _3dmix ) + ( mParent->mLevels[( numinputlevels * FMOD_SPEAKER_FRONT_CENTER ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_BACK_LEFT][subchannel]    = ( speakerlevel[FMOD_SPEAKER_BACK_LEFT][subchannel] * _3dmix ) + ( mParent->mLevels[( numinputlevels * FMOD_SPEAKER_BACK_LEFT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_BACK_RIGHT][subchannel]   = ( speakerlevel[FMOD_SPEAKER_BACK_RIGHT][subchannel] * _3dmix ) + ( mParent->mLevels[( numinputlevels * FMOD_SPEAKER_BACK_RIGHT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_SIDE_LEFT][subchannel]    = ( speakerlevel[FMOD_SPEAKER_SIDE_LEFT][subchannel] * _3dmix ) + ( mParent->mLevels[( numinputlevels * FMOD_SPEAKER_SIDE_LEFT ) + subchannel] * _2dmix );
                        speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][subchannel]   = ( speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][subchannel] * _3dmix ) + ( mParent->mLevels[( numinputlevels * FMOD_SPEAKER_SIDE_RIGHT ) + subchannel] * _2dmix );
                    }
                }
            }

            if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_PROLOGIC && ( mSound->mMode & FMOD_SOFTWARE ) ) {
                for ( speaker = 0; speaker < numsubchannels; speaker++ ) {
                    DSPI::calculateSpeakerLevels( speakerlevel[FMOD_SPEAKER_FRONT_LEFT][speaker],
                                                  speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][speaker],
                                                  speakerlevel[FMOD_SPEAKER_FRONT_CENTER][speaker],
                                                  speakerlevel[FMOD_SPEAKER_LOW_FREQUENCY][speaker],
                                                  speakerlevel[FMOD_SPEAKER_BACK_LEFT][speaker],
                                                  speakerlevel[FMOD_SPEAKER_BACK_RIGHT][speaker],
                                                  speakerlevel[FMOD_SPEAKER_SIDE_LEFT][speaker],
                                                  speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][speaker], mSystem->mSpeakerMode, 1,
                                                  FMOD_SPEAKERMAPTYPE_DEFAULT, levels, &numinputlevels );

                    speakerlevel[FMOD_SPEAKER_FRONT_LEFT][speaker]   = levels[0];
                    speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][speaker]  = levels[1];
                    speakerlevel[FMOD_SPEAKER_FRONT_CENTER][speaker] = 0;
                    speakerlevel[FMOD_SPEAKER_BACK_LEFT][speaker]    = 0;
                    speakerlevel[FMOD_SPEAKER_BACK_RIGHT][speaker]   = 0;
                    speakerlevel[FMOD_SPEAKER_SIDE_LEFT][speaker]    = 0;
                    speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][speaker]   = 0;
                }
            }

            if ( monospread ) {
                numsubchannels = 1;
            }

            for ( speaker = 0; speaker < numrealspeakers; speaker++ ) {
                if ( monospread ) {
                    speakerlevel[speaker][0] = ( speakerlevel[speaker][0] + speakerlevel[speaker][1] ) / 2.0f;
                }

                setSpeakerLevels( speaker, speakerlevel[speaker], numsubchannels );
            }
        } else {
            if ( mParent->m3DPanLevel < 1.0f ) {
                float _3dmix = mParent->m3DPanLevel, _2dmix = 1.0f - _3dmix;

                if ( mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_PAN ) {
                    float pan = ( mParent->mPan + 1.0f ) / 2.0f;
                    float l   = (float)sqrt( 1.0f - pan );
                    float r   = (float)sqrt( pan );

                    speakerlevel[FMOD_SPEAKER_FRONT_LEFT][0]   = ( speakerlevel[FMOD_SPEAKER_FRONT_LEFT][0] * _3dmix ) + ( l * _2dmix );
                    speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][0]  = ( speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][0] * _3dmix ) + ( r * _2dmix );
                    speakerlevel[FMOD_SPEAKER_FRONT_CENTER][0] = ( speakerlevel[FMOD_SPEAKER_FRONT_CENTER][0] * _3dmix );
                    speakerlevel[FMOD_SPEAKER_BACK_LEFT][0]    = ( speakerlevel[FMOD_SPEAKER_BACK_LEFT][0] * _3dmix );
                    speakerlevel[FMOD_SPEAKER_BACK_RIGHT][0]   = ( speakerlevel[FMOD_SPEAKER_BACK_RIGHT][0] * _3dmix );
                    speakerlevel[FMOD_SPEAKER_SIDE_LEFT][0]    = ( speakerlevel[FMOD_SPEAKER_SIDE_LEFT][0] * _3dmix );
                    speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][0]   = ( speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][0] * _3dmix );
                } else if ( mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_SPEAKERMIX ) {
                    speakerlevel[FMOD_SPEAKER_FRONT_LEFT][0]   = ( speakerlevel[FMOD_SPEAKER_FRONT_LEFT][0] * _3dmix ) + ( mParent->mSpeakerFL * _2dmix );
                    speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][0]  = ( speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][0] * _3dmix ) + ( mParent->mSpeakerFR * _2dmix );
                    speakerlevel[FMOD_SPEAKER_FRONT_CENTER][0] = ( speakerlevel[FMOD_SPEAKER_FRONT_CENTER][0] * _3dmix ) + ( mParent->mSpeakerC * _2dmix );
                    speakerlevel[FMOD_SPEAKER_BACK_LEFT][0]    = ( speakerlevel[FMOD_SPEAKER_BACK_LEFT][0] * _3dmix ) + ( mParent->mSpeakerBL * _2dmix );
                    speakerlevel[FMOD_SPEAKER_BACK_RIGHT][0]   = ( speakerlevel[FMOD_SPEAKER_BACK_RIGHT][0] * _3dmix ) + ( mParent->mSpeakerBR * _2dmix );
                    speakerlevel[FMOD_SPEAKER_SIDE_LEFT][0]    = ( speakerlevel[FMOD_SPEAKER_SIDE_LEFT][0] * _3dmix ) + ( mParent->mSpeakerSL * _2dmix );
                    speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][0]   = ( speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][0] * _3dmix ) + ( mParent->mSpeakerSR * _2dmix );
                } else if ( mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_SPEAKERLEVELS && mParent->mLevels ) {
                    speakerlevel[FMOD_SPEAKER_FRONT_LEFT][0]   = ( speakerlevel[FMOD_SPEAKER_FRONT_LEFT][0] * _3dmix ) + ( mParent->mLevels[mSystem->mMaxInputChannels * FMOD_SPEAKER_FRONT_LEFT] * _2dmix );
                    speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][0]  = ( speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][0] * _3dmix ) + ( mParent->mLevels[mSystem->mMaxInputChannels * FMOD_SPEAKER_FRONT_RIGHT] * _2dmix );
                    speakerlevel[FMOD_SPEAKER_FRONT_CENTER][0] = ( speakerlevel[FMOD_SPEAKER_FRONT_CENTER][0] * _3dmix ) + ( mParent->mLevels[mSystem->mMaxInputChannels * FMOD_SPEAKER_FRONT_CENTER] * _2dmix );
                    speakerlevel[FMOD_SPEAKER_BACK_LEFT][0]    = ( speakerlevel[FMOD_SPEAKER_BACK_LEFT][0] * _3dmix ) + ( mParent->mLevels[mSystem->mMaxInputChannels * FMOD_SPEAKER_BACK_LEFT] * _2dmix );
                    speakerlevel[FMOD_SPEAKER_BACK_RIGHT][0]   = ( speakerlevel[FMOD_SPEAKER_BACK_RIGHT][0] * _3dmix ) + ( mParent->mLevels[mSystem->mMaxInputChannels * FMOD_SPEAKER_BACK_RIGHT] * _2dmix );
                    speakerlevel[FMOD_SPEAKER_SIDE_LEFT][0]    = ( speakerlevel[FMOD_SPEAKER_SIDE_LEFT][0] * _3dmix ) + ( mParent->mLevels[mSystem->mMaxInputChannels * FMOD_SPEAKER_SIDE_LEFT] * _2dmix );
                    speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][0]   = ( speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][0] * _3dmix ) + ( mParent->mLevels[mSystem->mMaxInputChannels * FMOD_SPEAKER_SIDE_RIGHT] * _2dmix );
                }
            }

            setSpeakerMix( speakerlevel[FMOD_SPEAKER_FRONT_LEFT][0], speakerlevel[FMOD_SPEAKER_FRONT_RIGHT][0],
                           speakerlevel[FMOD_SPEAKER_FRONT_CENTER][0], mParent->mSpeakerLFE,
                           speakerlevel[FMOD_SPEAKER_BACK_LEFT][0], speakerlevel[FMOD_SPEAKER_BACK_RIGHT][0],
                           speakerlevel[FMOD_SPEAKER_SIDE_LEFT][0], speakerlevel[FMOD_SPEAKER_SIDE_RIGHT][0] );
        }
    }

    if ( mParent->mFlags & CHANNELI_FLAG_0x8 ) {
        setVolume( 0 );
    } else {
        setVolume( mParent->mVolume );
    }

    return FMOD_OK;
} // 0x80458040

} // namespace FMOD
