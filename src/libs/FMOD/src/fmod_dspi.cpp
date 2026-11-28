/*
 * fmod_dspi.cpp: FMOD::DSPI, the internal DSP graph node, connection tree management,
 * parameter/config dispatch, and speaker level calculation.
 * Allocation tags carry the original file's line numbers (#line, from the target's constants).
 */
// Unit name and boundary: Gormiti link map and Final DWARF (fmodex.a fmod_dspi.obj).

#include <math.h>
#include <string.h>

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_dsp.h>
#include <libs/FMOD/src/fmod_dsp_connectioni.h>
#include <libs/FMOD/src/fmod_dsp_connectionpool.h>
#include <libs/FMOD/src/fmod_dspi.h>
#include <libs/FMOD/src/fmod_globals.h>
#include <libs/FMOD/src/fmod_linkedlist.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/src/fmod_string.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <libs/FMOD/src/fmod_types.h>

namespace FMOD {

/*
====================
DSPI::doesUnitExist
====================
*/
FMOD_RESULT DSPI::doesUnitExist( DSPI *target, bool protect ) {
    FMOD_RESULT result;
    int         count;
    int         numinputs;

    if ( this == target ) {
        return FMOD_OK;
    }

    result = getNumInputs( &numinputs, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    for ( count = 0; count < numinputs; count++ ) {
        DSPConnectionI *connection;

        result = getInput( count, NULL, &connection, protect );
        if ( result != FMOD_OK ) {
            return result;
        }

        result = connection->mInputUnit->doesUnitExist( target, protect );
        if ( result == FMOD_OK ) {
            return result;
        }
    }

    return FMOD_ERR_INVALID_PARAM;
} // 0x8048F82C

/*
====================
DSPI::alloc
====================
*/
FMOD_RESULT DSPI::alloc( FMOD_DSP_DESCRIPTION_EX *description ) {
    FMOD_RESULT result;
    int         channels;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( description->channels < 0 ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = mSystem->getSoftwareFormat( NULL, NULL, &channels, NULL, NULL, NULL );
    if ( result != FMOD_OK ) {
        return result;
    }

    switch ( description->mCategory ) {
        case FMOD_DSP_CATEGORY_FILTER:
            if ( description->channels > channels ) {
                return FMOD_ERR_TOOMANYCHANNELS;
            }
            break;

        case FMOD_DSP_CATEGORY_DSPCODECMPEG:
        case FMOD_DSP_CATEGORY_DSPCODECADPCM:
        case FMOD_DSP_CATEGORY_DSPCODECXMA:
        case FMOD_DSP_CATEGORY_DSPCODECRAW:
            if ( description->channels == 0 ) {
                return FMOD_ERR_INVALID_PARAM;
            }
            break;

        case FMOD_DSP_CATEGORY_SOUNDCARD:
        case FMOD_DSP_CATEGORY_WAVETABLE:
            break;

        case FMOD_DSP_CATEGORY_RESAMPLER:
            if ( description->channels != 0 ) {
                return FMOD_ERR_INVALID_PARAM;
            }
            break;

        default:
            return FMOD_ERR_INVALID_PARAM;
    }

    memcpy( &mDescription, description, sizeof( FMOD_DSP_DESCRIPTION_EX ) );

    mDSPTick    = 0;
    mFlags     &= ~DSPI_FLAG_ACTIVE;
    mFlags     &= ~DSPI_FLAG_0x20;
    speakermask = 0xFFFF; // all speakers active

    return FMOD_OK;
} // 0x8048F908

/*
====================
DSPI::getInput
====================
*/
FMOD_RESULT DSPI::getInput( int index, DSPI **inputdsp, DSPConnectionI **input, bool protect ) {
    LocalCriticalSection crit( mSystem->mDSPConnectionCrit );

    if ( protect ) {
        mSystem->flushDSPConnectionRequests( true );
        crit.enter();
    }

    if ( index >= mNumInputs ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    int             count;
    LinkedListNode *current;
    DSPConnectionI *connection;

    current = mInputHead.getNext();
    if ( current == &mInputHead ) {
        return FMOD_ERR_INTERNAL;
    }

    for ( count = 0; count < index; count++ ) {
        current = current->getNext();
    }

    connection = (DSPConnectionI *)current->getData();
    if ( input ) {
        *input = connection;
    }
    if ( inputdsp ) {
        *inputdsp = connection->mInputUnit;
    }

    if ( protect ) {
        crit.leave();
    }

    return FMOD_OK;
} // 0x8048FA04

/*
====================
DSPI::getOutput
====================
*/
FMOD_RESULT DSPI::getOutput( int index, DSPI **outputdsp, DSPConnectionI **output, bool protect ) {
    LocalCriticalSection crit( mSystem->mDSPConnectionCrit );

    if ( protect ) {
        mSystem->flushDSPConnectionRequests( true );
        crit.enter();
    }

    if ( index >= mNumOutputs ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    int             count;
    LinkedListNode *current;
    DSPConnectionI *connection;

    current = mOutputHead.getNext();
    if ( current == &mOutputHead ) {
        return FMOD_ERR_INTERNAL;
    }

    for ( count = 0; count < index; count++ ) {
        current = current->getNext();
    }

    connection = (DSPConnectionI *)current->getData();
    if ( output ) {
        *output = connection;
    }
    if ( outputdsp ) {
        *outputdsp = connection->mOutputUnit;
    }

    if ( protect ) {
        crit.leave();
    }

    return FMOD_OK;
} // 0x8048FBC0

/*
====================
DSPI::execute
====================
*/
FMOD_RESULT DSPI::execute( float *inbuffer, float **outbuffer, unsigned int *length, int inchannels, int *outchannels,
                           FMOD_SPEAKERMODE speakermode, unsigned int tick ) {
    return FMOD_ERR_INTERNAL;
} // 0x8048FD7C

/*
====================
DSPI::execute
====================
*/
FMOD_RESULT DSPI::execute( void *inbuffer, void **outbuffer, unsigned int *length, int inchannels, int *outchannels,
                           FMOD_SPEAKERMODE speakermode, unsigned int tick ) {
    return execute( (float *)inbuffer, (float **)outbuffer, length, inchannels, outchannels, speakermode, tick );
} // 0x8048FD84

/*
====================
DSPI::validate
====================
*/
FMOD_RESULT DSPI::validate( DSP *dsp, DSPI **dspi ) {
    if ( !dspi ) {
        return FMOD_ERR_INVALID_PARAM;
    }
    if ( !dsp ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    *dspi = (DSPI *)dsp;
    return FMOD_OK;
} // 0x8048FD94

/*
====================
DSPI::setPosition
====================
*/
FMOD_RESULT DSPI::setPosition( unsigned int position, bool processinputs ) {
    FMOD_RESULT result;

    if ( processinputs ) {
        int count;
        int numinputs;

        result = getNumInputs( &numinputs, true );
        if ( result != FMOD_OK ) {
            return result;
        }

        for ( count = 0; count < numinputs; count++ ) {
            DSPI *dsp = NULL;
            getInput( count, &dsp, NULL, true );
            dsp->setPosition( position, true );
        }
    }

    if ( !mDescription.setposition ) {
        return FMOD_OK;
    }

    instance = (FMOD_DSP *)this;
    return mDescription.setposition( (FMOD_DSP_STATE *)this, position );
} // 0x8048FDC0

/*
====================
DSPI::calculateSpeakerLevels
====================
*/
FMOD_RESULT DSPI::calculateSpeakerLevels( float frontleft, float frontright, float center, float lfe, float backleft,
                                          float backright, float sideleft, float sideright,
                                          FMOD_SPEAKERMODE speakermode, int channels, FMOD_SPEAKERMAPTYPE speakermap,
                                          float *outlevels, int *numinputlevels ) {
    *numinputlevels = 0;

    switch ( speakermode ) {
        case FMOD_SPEAKERMODE_MONO: {
            switch ( channels ) {
                case 1: {
                    float levels[1][1] = {
                        { (float)sqrt( frontleft * frontleft + 0.5f * ( center * center ) +
                                       0.25f * ( backleft * backleft ) ) }
                    };
                    memcpy( outlevels, levels, sizeof( levels ) );
                    *numinputlevels = 1;
                    break;
                }
                case 2: {
                    float levels[1][2] = {
                        { (float)sqrt( frontleft * frontleft + 0.5f * ( center * center ) +
                                       0.25f * ( backleft * backleft ) ),
                          0.0f }
                    };
                    memcpy( outlevels, levels, sizeof( levels ) );
                    *numinputlevels = 1;
                    break;
                }
                case 4: {
                    float levels[1][4] = {
                        { frontleft, 0.0f, 0.5f * backleft, 0.0f }
                    };
                    memcpy( outlevels, levels, sizeof( levels ) );
                    *numinputlevels = 4;
                    break;
                }
                case 6: {
                    float levels[1][6] = {
                        { frontleft, frontright, center, lfe, backleft, backright }
                    };
                    memcpy( outlevels, levels, sizeof( levels ) );
                    *numinputlevels = 6;
                    break;
                }
                case 8: {
                    float levels[1][8] = {
                        { frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright }
                    };
                    memcpy( outlevels, levels, sizeof( levels ) );
                    *numinputlevels = 8;
                    break;
                }
            }
            break;
        }

        case FMOD_SPEAKERMODE_STEREO: {
            if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLMONO ) {
                int count;
                memset( outlevels, 0, channels * 2 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    outlevels[count]            = 0.707f * center;
                    outlevels[channels + count] = 0.707f * center;
                }
                *numinputlevels = channels;
            } else if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLSTEREO || channels > 8 ) {
                int count;
                memset( outlevels, 0, channels * 2 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    if ( count & 1 ) {
                        outlevels[channels + count] = frontright;
                    } else {
                        outlevels[count] = frontleft;
                    }
                }
                *numinputlevels = channels;
            } else {
                switch ( channels ) {
                    case 1: {
                        float levels[2][1] = {
                            { (float)sqrt( frontleft * frontleft + 0.5f * ( center * center ) +
                                           0.25f * ( backleft * backleft ) ) },
                            { (float)sqrt( frontright * frontright + 0.5f * ( center * center ) +
                                           0.25f * ( backright * backright ) ) }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 1;
                        break;
                    }
                    case 2: {
                        float levels[2][2] = {
                            { (float)sqrt( frontleft * frontleft + 0.5f * ( center * center ) +
                                           0.25f * ( backleft * backleft ) ),
                              0.0f },
                            { 0.0f,
                              (float)sqrt( frontright * frontright + 0.5f * ( center * center ) +
                                           0.25f * ( backright * backright ) ) }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 2;
                        break;
                    }
                    case 4: {
                        float levels[2][4] = {
                            { frontleft, 0.0f, 0.5f * backleft, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.5f * backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 4;
                        break;
                    }
                    case 6: {
                        if ( speakermap == FMOD_SPEAKERMAPTYPE_51_PROTOOLS ) {
                            float levels[2][6] = {
                                { frontleft, 0.5f * center, 0.0f, 0.5f * backleft, 0.0f, 0.5f * lfe },
                                { 0.0f, 0.5f * center, frontright, 0.0f, 0.5f * backright, 0.5f * lfe }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        } else {
                            float levels[2][6] = {
                                { frontleft, 0.0f, 0.5f * center, 0.5f * lfe, 0.5f * backleft, 0.0f },
                                { 0.0f, frontright, 0.5f * center, 0.5f * lfe, 0.0f, 0.5f * backright }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        }
                        *numinputlevels = 6;
                        break;
                    }
                    case 8: {
                        float levels[2][8] = {
                            { frontleft, 0.0f, 0.5f * center, 0.5f * lfe, 0.5f * backleft, 0.0f, 0.75f * sideleft,
                              0.0f },
                            { 0.0f, frontright, 0.5f * center, 0.5f * lfe, 0.0f, 0.5f * backright, 0.0f,
                              0.75f * sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 8;
                        break;
                    }
                }
            }
            break;
        }

        case FMOD_SPEAKERMODE_QUAD: {
            if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLMONO ) {
                int count;
                memset( outlevels, 0, channels * 4 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    outlevels[count]            = 0.707f * center;
                    outlevels[channels + count] = 0.707f * center;
                }
                *numinputlevels = channels;
            } else if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLSTEREO || channels > 8 ) {
                int count;
                memset( outlevels, 0, channels * 4 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    if ( count & 1 ) {
                        outlevels[channels + count] = frontright;
                    } else {
                        outlevels[count] = frontleft;
                    }
                }
                *numinputlevels = channels;
            } else {
                switch ( channels ) {
                    case 1: {
                        float levels[4][1] = {
                            { frontleft + center },
                            { frontright + center },
                            { backleft },
                            { backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 1;
                        break;
                    }
                    case 2: {
                        float levels[4][2] = {
                            { frontleft, 0.0f },
                            { 0.0f, frontright },
                            { backleft, 0.0f },
                            { 0.0f, backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 2;
                        break;
                    }
                    case 4: {
                        float levels[4][4] = {
                            { frontleft, 0.0f, 0.0f, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.5f * backleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.5f * backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 4;
                        break;
                    }
                    case 6: {
                        if ( speakermap == FMOD_SPEAKERMAPTYPE_51_PROTOOLS ) {
                            float levels[4][6] = {
                                { frontleft, 0.5f * center, 0.0f, 0.0f, 0.0f, 0.25f * lfe },
                                { 0.0f, 0.5f * center, frontright, 0.0f, 0.0f, 0.25f * lfe },
                                { 0.0f, 0.0f, 0.0f, backleft, 0.0f, 0.25f * lfe },
                                { 0.0f, 0.0f, 0.0f, 0.0f, backright, 0.25f * lfe }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        } else {
                            float levels[4][6] = {
                                { frontleft, 0.0f, 0.5f * center, 0.25f * lfe, 0.0f, 0.0f },
                                { 0.0f, frontright, 0.5f * center, 0.25f * lfe, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.25f * lfe, backleft, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.25f * lfe, 0.0f, backright }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        }
                        *numinputlevels = 6;
                        break;
                    }
                    case 8: {
                        float levels[4][8] = {
                            { frontleft, 0.0f, 0.5f * center, 0.25f * lfe, 0.0f, 0.0f, 0.5f * sideleft, 0.0f },
                            { 0.0f, frontright, 0.5f * center, 0.25f * lfe, 0.0f, 0.0f, 0.0f, 0.5f * sideright },
                            { 0.0f, 0.0f, 0.0f, 0.25f * lfe, backleft, 0.0f, 0.5f * sideleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.25f * lfe, 0.0f, backright, 0.0f, 0.5f * sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 8;
                        break;
                    }
                }
            }
            break;
        }

        case FMOD_SPEAKERMODE_SURROUND: {
            if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLMONO ) {
                int count;
                memset( outlevels, 0, channels * 5 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    outlevels[channels * 2 + count] = center;
                }
                *numinputlevels = channels;
            } else if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLSTEREO || channels > 8 ) {
                int count;
                memset( outlevels, 0, channels * 5 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    if ( count & 1 ) {
                        outlevels[channels + count] = frontright;
                    } else {
                        outlevels[count] = frontleft;
                    }
                }
                *numinputlevels = channels;
            } else {
                switch ( channels ) {
                    case 1: {
                        float levels[5][1] = {
                            { frontleft },
                            { frontright },
                            { center },
                            { backleft },
                            { backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 1;
                        break;
                    }
                    case 2: {
                        float levels[5][2] = {
                            { frontleft, 0.0f },
                            { 0.0f, frontright },
                            { 0.5f * center, 0.5f * center },
                            { backleft, 0.0f },
                            { 0.0f, backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 2;
                        break;
                    }
                    case 4: {
                        float levels[5][4] = {
                            { frontleft, 0.0f, 0.0f, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.0f },
                            { 0.5f * center, 0.5f * center, 0.0f, 0.0f },
                            { 0.0f, 0.0f, backleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 4;
                        break;
                    }
                    case 6: {
                        if ( speakermap == FMOD_SPEAKERMAPTYPE_51_PROTOOLS ) {
                            float levels[5][6] = {
                                { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, frontright, 0.0f, 0.0f, 0.0f },
                                { 0.0f, center, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, backleft, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, backright, 0.0f }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        } else {
                            float levels[5][6] = {
                                { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, frontright, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, center, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, backleft, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, backright }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        }
                        *numinputlevels = 6;
                        break;
                    }
                    case 8: {
                        float levels[5][8] = {
                            { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f * sideleft, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f * sideright },
                            { 0.0f, 0.0f, center, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, backleft, 0.0f, 0.5f * sideleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, backright, 0.0f, 0.5f * sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 8;
                        break;
                    }
                }
            }
            break;
        }

        case FMOD_SPEAKERMODE_5POINT1: {
            if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLMONO ) {
                int count;
                memset( outlevels, 0, channels * 6 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    outlevels[channels * 2 + count] = center;
                }
                *numinputlevels = channels;
            } else if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLSTEREO || channels > 8 ) {
                int count;
                memset( outlevels, 0, channels * 6 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    if ( count & 1 ) {
                        outlevels[channels + count] = frontright;
                    } else {
                        outlevels[count] = frontleft;
                    }
                }
                *numinputlevels = channels;
            } else {
                switch ( channels ) {
                    case 1: {
                        float levels[6][1] = {
                            { frontleft },
                            { frontright },
                            { center },
                            { lfe },
                            { backleft },
                            { backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 1;
                        break;
                    }
                    case 2: {
                        float levels[6][2] = {
                            { frontleft, 0.0f },
                            { 0.0f, frontright },
                            { 0.5f * center, 0.5f * center },
                            { 0.5f * lfe, 0.5f * lfe },
                            { backleft, 0.0f },
                            { 0.0f, backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 2;
                        break;
                    }
                    case 4: {
                        float levels[6][4] = {
                            { frontleft, 0.0f, 0.0f, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.0f },
                            { 0.5f * center, 0.5f * center, 0.0f, 0.0f },
                            { 0.5f * lfe, 0.5f * lfe, 0.0f, 0.0f },
                            { 0.0f, 0.0f, backleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, backright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 4;
                        break;
                    }
                    case 6: {
                        if ( speakermap == FMOD_SPEAKERMAPTYPE_51_PROTOOLS ) {
                            float levels[6][6] = {
                                { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, frontright, 0.0f, 0.0f, 0.0f },
                                { 0.0f, center, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, lfe },
                                { 0.0f, 0.0f, 0.0f, backleft, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, backright, 0.0f }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        } else {
                            float levels[6][6] = {
                                { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, frontright, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, center, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, lfe, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, backleft, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, backright }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        }
                        *numinputlevels = 6;
                        break;
                    }
                    case 8: {
                        float levels[6][8] = {
                            { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f * sideleft, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f * sideright },
                            { 0.0f, 0.0f, center, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.0f, lfe, 0.0f, 0.0f, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, backleft, 0.0f, 0.5f * sideleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, backright, 0.0f, 0.5f * sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 8;
                        break;
                    }
                }
            }
            break;
        }

        case FMOD_SPEAKERMODE_7POINT1: {
            if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLMONO ) {
                int count;
                memset( outlevels, 0, channels * 8 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    outlevels[channels * 2 + count] = center;
                }
                *numinputlevels = channels;
            } else if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLSTEREO || channels > 8 ) {
                int count;
                memset( outlevels, 0, channels * 8 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    if ( count & 1 ) {
                        outlevels[channels + count] = frontright;
                    } else {
                        outlevels[count] = frontleft;
                    }
                }
                *numinputlevels = channels;
            } else {
                switch ( channels ) {
                    case 1: {
                        float levels[8][1] = {
                            { frontleft },
                            { frontright },
                            { center },
                            { lfe },
                            { backleft },
                            { backright },
                            { sideleft },
                            { sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 1;
                        break;
                    }
                    case 2: {
                        float levels[8][2] = {
                            { frontleft, 0.0f },
                            { 0.0f, frontright },
                            { 0.5f * center, 0.5f * center },
                            { 0.5f * lfe, 0.5f * lfe },
                            { backleft, 0.0f },
                            { 0.0f, backright },
                            { sideleft, 0.0f },
                            { 0.0f, sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 2;
                        break;
                    }
                    case 4: {
                        float levels[8][4] = {
                            { frontleft, 0.0f, 0.0f, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.0f },
                            { 0.5f * center, 0.5f * center, 0.0f, 0.0f },
                            { 0.5f * lfe, 0.5f * lfe, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.5f * backleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.5f * backright },
                            { 0.0f, 0.0f, 0.5f * sideleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.5f * sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 4;
                        break;
                    }
                    case 6: {
                        if ( speakermap == FMOD_SPEAKERMAPTYPE_51_PROTOOLS ) {
                            float levels[8][6] = {
                                { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, frontright, 0.0f, 0.0f, 0.0f },
                                { 0.0f, center, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, lfe },
                                { 0.0f, 0.0f, 0.0f, backleft, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, backright, 0.0f },
                                { 0.5f * sideleft, 0.0f, 0.0f, 0.5f * sideleft, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.5f * sideright, 0.0f, 0.5f * sideleft, 0.0f }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        } else {
                            float levels[8][6] = {
                                { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, frontright, 0.0f, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, center, 0.0f, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, lfe, 0.0f, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, backleft, 0.0f },
                                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, backright },
                                { 0.5f * sideleft, 0.0f, 0.0f, 0.0f, 0.5f * sideleft, 0.0f },
                                { 0.0f, 0.5f * sideright, 0.0f, 0.0f, 0.0f, 0.5f * sideleft }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        }
                        *numinputlevels = 6;
                        break;
                    }
                    case 8: {
                        float levels[8][8] = {
                            { frontleft, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                            { 0.0f, frontright, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                            { 0.0f, 0.0f, center, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.0f, lfe, 0.0f, 0.0f, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, backleft, 0.0f, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, backright, 0.0f, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, sideleft, 0.0f },
                            { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, sideright }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 8;
                        break;
                    }
                }
            }
            break;
        }

        case FMOD_SPEAKERMODE_PROLOGIC: {
            if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLMONO ) {
                int count;
                memset( outlevels, 0, channels * 2 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    outlevels[count]            = 0.707f * center;
                    outlevels[channels + count] = 0.707f * center;
                }
                *numinputlevels = channels;
            } else if ( speakermap == FMOD_SPEAKERMAPTYPE_ALLSTEREO || channels > 8 ) {
                int count;
                memset( outlevels, 0, channels * 2 * sizeof( float ) );
                for ( count = 0; count < channels; count++ ) {
                    if ( count & 1 ) {
                        outlevels[channels + count] = frontright;
                    } else {
                        outlevels[count] = frontleft;
                    }
                }
                *numinputlevels = channels;
            } else {
                float fl2 = frontleft * frontleft;
                float fr2 = frontright * frontright;
                float c2  = center * center;
                float bl2 = backleft * backleft;
                float br2 = backright * backright;

                switch ( channels ) {
                    case 1: {
                        float levels[2][1] = {
                            { fl2 + 0.707f * c2 + -0.872f * bl2 + -0.49f * br2 },
                            { fr2 + 0.707f * c2 + 0.49f * bl2 + 0.872f * br2 }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 1;
                        break;
                    }
                    case 2: {
                        float levels[2][2] = {
                            { fl2 + 0.707f * c2 + -0.872f * bl2, 0.707f * c2 + -0.49f * br2 },
                            { 0.707f * c2 + 0.49f * bl2, fr2 + 0.707f * c2 + 0.872f * br2 }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 2;
                        break;
                    }
                    case 4: {
                        float levels[2][4] = {
                            { fl2, 0.0f, 0.5f * bl2, 0.0f },
                            { 0.0f, fr2, 0.0f, 0.5f * br2 }
                        };
                        memcpy( outlevels, levels, sizeof( levels ) );
                        *numinputlevels = 4;
                        break;
                    }
                    case 6: {
                        if ( speakermap == FMOD_SPEAKERMAPTYPE_51_PROTOOLS ) {
                            float levels[2][6] = {
                                { fl2, 0.5f * c2, 0.0f, bl2, 0.0f, 0.5f * lfe },
                                { 0.0f, 0.5f * c2, fr2, 0.0f, br2, 0.5f * lfe }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        } else {
                            float levels[2][6] = {
                                { fl2, 0.0f, 0.5f * c2, 0.5f * lfe, bl2, 0.0f },
                                { 0.0f, fr2, 0.5f * c2, 0.5f * lfe, 0.0f, br2 }
                            };
                            memcpy( outlevels, levels, sizeof( levels ) );
                        }
                        *numinputlevels = 6;
                        break;
                    }
                }
            }
            break;
        }
    }

    return FMOD_OK;
} // 0x8048FEAC

/*
====================
DSPI::DSPI
====================
*/
DSPI::DSPI() {
    mBuffer           = NULL;
    mOutputBuffer     = NULL;
    mFlags            = 0;
    mNumInputs        = 0;
    mNumOutputs       = 0;
    mTreeLevel        = -1;
    mLastChannels     = 0;
    mDefaultVolume    = 1.0f;
    mDefaultFrequency = 44100.0f;
    mDefaultPan       = 0.0f;
    mDefaultPriority  = 128;
} // 0x804917E8

/*
====================
DSPI::release
====================
*/
FMOD_RESULT DSPI::release( bool freethis ) {
    FMOD_RESULT result;

    if ( mSystem ) {
        result = mSystem->stopDSP( this );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    mSystem->flushDSPConnectionRequests( true );

    if ( removeInternal( true ) != FMOD_OK ) {
        result = disconnectFromInternal( NULL, NULL, true );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    if ( mOutputBuffer ) {
#line 2137
        FMOD_Memory_Free( mOutputBuffer );
        mOutputBuffer = NULL;
    }

    SortedLinkedListNode::removeNode();

    if ( mDescription.release ) {
        instance = (FMOD_DSP *)this;
        mDescription.release( (FMOD_DSP_STATE *)this );
    }

    if ( freethis ) {
#line 2191
        FMOD_Memory_Free( this );
    }

    return FMOD_OK;
} // 0x80491890

/*
====================
DSPI::getSystemObject
====================
*/
FMOD_RESULT DSPI::getSystemObject( System **system ) {
    if ( !system ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *system = (System *)mSystem;
    return FMOD_OK;
} // 0x804919E0

/*
====================
DSPI::updateTreeLevel
====================
*/
FMOD_RESULT DSPI::updateTreeLevel( int level ) {
    LinkedListNode *current;

    if ( mNumOutputs > 1 && level < mTreeLevel ) {
        return FMOD_OK;
    }

    if ( level >= 128 ) {
        if ( gGlobal->mSystemCallback ) {
            gGlobal->mSystemCallback( (FMOD_SYSTEM *)mSystem, FMOD_SYSTEM_CALLBACKTYPE_BADDSPLEVEL, this, NULL );
        }
        return FMOD_ERR_DSP_CONNECTION;
    }

    mTreeLevel = (short)level;

    if ( !mOutputBuffer || mBuffer != (float *)( ( (unsigned int)mOutputBuffer + 15 ) & ~15 ) ) {
        if ( level > 0 && !mSystem->mDSPMixBuff[level - 1] ) {
            int maxch = mSystem->mMaxOutputChannels;
            if ( maxch < mSystem->mMaxInputChannels ) {
                maxch = mSystem->mMaxInputChannels;
            }
#line 2280
            mSystem->mDSPMixBuff[level - 1] = (float *)FMOD_Memory_CallocType( ( mSystem->mDSPBlockSize * maxch ) * sizeof( float ) + 16, FMOD_MEMORY_PERSISTENT );
            if ( !mSystem->mDSPMixBuff[level - 1] ) {
                return FMOD_ERR_MEMORY;
            }
        }
    }

    for ( current = mInputHead.getNext(); current != &mInputHead; current = current->getNext() ) {
        ( (DSPConnectionI *)current->getData() )->mInputUnit->updateTreeLevel( mTreeLevel + 1 );
    }

    if ( !mOutputBuffer || mBuffer != (float *)( ( (unsigned int)mOutputBuffer + 15 ) & ~15 ) ) {
        mBuffer = (float *)( ( (unsigned int)mSystem->mDSPMixBuff[mTreeLevel] + 15 ) & ~15 );
    }

    return FMOD_OK;
} // 0x80491A00

/*
====================
DSPI::updateDSPTick
====================
*/
FMOD_RESULT DSPI::updateDSPTick( unsigned int tick ) {
    LinkedListNode *current;

    mDSPTick = tick;

    for ( current = mInputHead.getNext(); current != &mInputHead; current = current->getNext() ) {
        ( (DSPConnectionI *)current->getData() )->mInputUnit->updateDSPTick( tick );
    }

    return FMOD_OK;
} // 0x80491BB8

/*
====================
DSPI::addInputInternal
====================
*/
FMOD_RESULT DSPI::addInputInternal( DSPI *target, bool checkcircular, DSPConnectionI *connection,
                                    DSPConnectionI **connection_out, bool protect ) {
    FMOD_RESULT          result;
    LocalCriticalSection crit_dsp( mSystem->mDSPCrit );
    LocalCriticalSection crit_dspconnect( mSystem->mDSPConnectionCrit );
    bool                 reset = false;

    if ( !target ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( mDescription.mCategory == FMOD_DSP_CATEGORY_RESAMPLER && target->mNumOutputs ) {
        return FMOD_ERR_DSP_CONNECTION;
    }

    if ( target->mDescription.mCategory == FMOD_DSP_CATEGORY_SOUNDCARD ) {
        return FMOD_ERR_DSP_CONNECTION;
    }

    if ( checkcircular && target->doesUnitExist( this, protect ) == FMOD_OK ) {
        if ( gGlobal->mSystemCallback ) {
            gGlobal->mSystemCallback( (FMOD_SYSTEM *)mSystem, FMOD_SYSTEM_CALLBACKTYPE_BADDSPCONNECTION, this, target );
        }
        return FMOD_ERR_DSP_CONNECTION;
    }

    if ( protect ) {
        crit_dsp.enter();
        crit_dspconnect.enter();
    }

    if ( !connection ) {
        result = mSystem->mDSPConnectionPool.alloc( &connection, true );
        if ( result != FMOD_OK ) {
            return result;
        }
        reset = true;
    }

    connection->mInputNode.addBefore( &mInputHead );
    mNumInputs++;

    connection->mOutputNode.addBefore( &target->mOutputHead );
    target->mNumOutputs++;

    connection->mInputUnit  = target;
    connection->mOutputUnit = this;

    if ( reset ) {
        connection->reset();
    }

    if ( mTreeLevel >= 0 ) {
        target->updateTreeLevel( mTreeLevel + 1 );
    }

    if ( !mOutputBuffer ) {
        mBuffer = (float *)( ( (unsigned int)mSystem->mDSPMixBuff[mTreeLevel] + 15 ) & ~15 );
    }

    if ( target->mNumOutputs > 1 ) {
        if ( !target->mOutputBuffer ) {
#line 2486
            target->mOutputBuffer = (float *)FMOD_Memory_Calloc( ( mSystem->mDSPBlockSize * ( mSystem->mMaxOutputChannels < mSystem->mMaxInputChannels ? mSystem->mMaxInputChannels : mSystem->mMaxOutputChannels ) ) * sizeof( float ) + 16 );
            if ( !target->mOutputBuffer ) {
                return FMOD_ERR_MEMORY;
            }
        }
        target->mBuffer = (float *)( ( (unsigned int)target->mOutputBuffer + 15 ) & ~15 );
    }

    if ( protect ) {
        crit_dsp.leave();
        crit_dspconnect.leave();
    }

    if ( connection_out ) {
        *connection_out = connection;
    }

    return FMOD_OK;
} // 0x80491C7C

/*
====================
DSPI::addInput
====================
*/
FMOD_RESULT DSPI::addInput( DSPI *target, DSPConnectionI **connection ) {
    if ( !mSystem ) {
        return FMOD_ERR_UNINITIALIZED;
    }

    return addInputQueued( target, true, NULL, connection );
} // 0x804920B4

/*
====================
DSPI::addInputQueued
====================
*/
FMOD_RESULT DSPI::addInputQueued( DSPI *target, bool checkcircular, DSPConnectionI *connection_old,
                                  DSPConnectionI **connection_out ) {
    FMOD_RESULT     result;
    DSPConnectionI *connection;

    if ( !target ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( mDescription.mCategory == FMOD_DSP_CATEGORY_RESAMPLER && target->mNumOutputs ) {
        return FMOD_ERR_DSP_CONNECTION;
    }

    if ( target->mDescription.mCategory == FMOD_DSP_CATEGORY_SOUNDCARD ) {
        return FMOD_ERR_DSP_CONNECTION;
    }

    result = mSystem->mDSPConnectionPool.alloc( &connection, true );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( connection_old ) {
        connection->copy( connection_old );
    } else {
        connection->reset();
    }

    FMOD_OS_CriticalSection_Enter( mSystem->mDSPConnectionCrit );

    if ( mSystem->mConnectionRequestFreeHead.isEmpty() ) {
        mSystem->flushDSPConnectionRequests( true );
    }

    {
        DSPConnectionRequest *request = (DSPConnectionRequest *)mSystem->mConnectionRequestFreeHead.getNext();
        request->removeNode();
        request->addBefore( &mSystem->mConnectionRequestUsedHead );

        request->mThis       = this;
        request->mTarget     = target;
        request->mConnection = connection;
        if ( checkcircular ) {
            request->mRequest = DSPCONNECTION_REQUEST_ADDINPUT_ERRCHECK;
        } else {
            request->mRequest = DSPCONNECTION_REQUEST_ADDINPUT;
        }
    }

    FMOD_OS_CriticalSection_Leave( mSystem->mDSPConnectionCrit );

    if ( connection_out ) {
        *connection_out = connection;
    }

    return FMOD_OK;
} // 0x804920D8

/*
====================
DSPI::disconnectFromInternal
====================
*/
FMOD_RESULT DSPI::disconnectFromInternal( DSPI *target, DSPConnectionI *connection, bool protect ) {
    FMOD_RESULT          result = FMOD_OK;
    LocalCriticalSection crit_dsp( mSystem->mDSPCrit );
    LocalCriticalSection crit_dspconnect( mSystem->mDSPConnectionCrit );

    if ( !target ) {
        int numinputs;
        int numoutputs;

        getNumInputs( &numinputs, protect );

        while ( numinputs ) {
            DSPI           *input;
            DSPConnectionI *inputconnection;

            result = getInput( 0, &input, &inputconnection, protect );
            if ( result != FMOD_OK ) {
                return result;
            }

            disconnectFromInternal( input, inputconnection, protect );

            getNumInputs( &numinputs, protect );
        }

        getNumOutputs( &numoutputs, protect );

        while ( numoutputs ) {
            DSPI           *output;
            DSPConnectionI *outputconnection;

            result = getOutput( 0, &output, &outputconnection, protect );
            if ( result != FMOD_OK ) {
                return result;
            }

            output->disconnectFromInternal( this, outputconnection, protect );

            getNumOutputs( &numoutputs, protect );
        }

        return FMOD_OK;
    }

    if ( protect ) {
        crit_dspconnect.enter();
        crit_dsp.enter();
    }

    if ( !connection ) {
        int count;
        for ( count = 0; count < mNumInputs; count++ ) {
            DSPConnectionI *inputconnection;
            result = getInput( count, NULL, &inputconnection, protect );
            if ( result != FMOD_OK ) {
                return result;
            }
            if ( inputconnection->mInputUnit == target ) {
                connection = inputconnection;
                break;
            }
        }
    }

    if ( !connection ) {
        return FMOD_ERR_DSP_NOTFOUND;
    }

    if ( !connection->mInputUnit && !connection->mOutputUnit ) {
        return FMOD_OK;
    }

    connection->mInputNode.removeNode();
    mNumInputs--;

    if ( mOutputBuffer && mNumOutputs <= 1 ) {
#line 2776
        FMOD_Memory_Free( mOutputBuffer );
        if ( mBuffer == (float *)( ( (unsigned int)mOutputBuffer + 15 ) & ~15 ) ) {
            mBuffer = (float *)( ( (unsigned int)mSystem->mDSPMixBuff[mTreeLevel] + 15 ) & ~15 );
        }
        mOutputBuffer = NULL;
    }

    connection->mOutputNode.removeNode();
    target->mNumOutputs--;

    result = mSystem->mDSPConnectionPool.free( connection, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( protect ) {
        crit_dsp.leave();
        crit_dspconnect.leave();
    }

    return FMOD_OK;
} // 0x8049227C

/*
====================
DSPI::disconnectFrom
====================
*/
FMOD_RESULT DSPI::disconnectFrom( DSPI *target, DSPConnectionI *connection ) {
    FMOD_OS_CriticalSection_Enter( mSystem->mDSPConnectionCrit );

    if ( mSystem->mConnectionRequestFreeHead.isEmpty() ) {
        mSystem->flushDSPConnectionRequests( true );
    }

    {
        DSPConnectionRequest *request = (DSPConnectionRequest *)mSystem->mConnectionRequestFreeHead.getNext();
        request->removeNode();
        request->addBefore( &mSystem->mConnectionRequestUsedHead );

        request->mThis       = this;
        request->mTarget     = target;
        request->mConnection = connection;
        request->mRequest    = DSPCONNECTION_REQUEST_DISCONNECTFROM;

        if ( target ) {
            request->mTarget->mFlags |= DSPI_FLAG_0x100;
        } else {
            request->mThis->mFlags |= DSPI_FLAG_0x100;
        }
    }

    FMOD_OS_CriticalSection_Leave( mSystem->mDSPConnectionCrit );

    return FMOD_OK;
} // 0x804927F4

/*
====================
DSPI::disconnectAllInternal
====================
*/
FMOD_RESULT DSPI::disconnectAllInternal( bool inputs, bool outputs, bool protect ) {
    FMOD_RESULT result;
    int         count;
    int         numinputs;
    int         numoutputs;

    if ( inputs ) {
        result = getNumInputs( &numinputs, protect );
        if ( result != FMOD_OK ) {
            return result;
        }

        for ( count = 0; count < numinputs; count++ ) {
            DSPI           *input;
            DSPConnectionI *inputconnection;

            result = getInput( 0, &input, &inputconnection, protect );
            if ( result != FMOD_OK ) {
                return result;
            }

            result = disconnectFromInternal( input, inputconnection, protect );
            if ( result != FMOD_OK ) {
                return result;
            }
        }
    }

    if ( outputs ) {
        result = getNumOutputs( &numoutputs, protect );
        if ( result != FMOD_OK ) {
            return result;
        }

        for ( count = 0; count < numoutputs; count++ ) {
            DSPI           *output;
            DSPConnectionI *outputconnection;

            result = getOutput( 0, &output, &outputconnection, protect );
            if ( result != FMOD_OK ) {
                return result;
            }

            result = output->disconnectFromInternal( this, outputconnection, protect );
            if ( result != FMOD_OK ) {
                return result;
            }
        }
    }

    return FMOD_OK;
} // 0x80492924

/*
====================
DSPI::disconnectAll
====================
*/
FMOD_RESULT DSPI::disconnectAll( bool inputs, bool outputs ) {
    if ( !inputs && !outputs ) {
        return FMOD_OK;
    }

    FMOD_OS_CriticalSection_Enter( mSystem->mDSPConnectionCrit );

    if ( mSystem->mConnectionRequestFreeHead.isEmpty() ) {
        mSystem->flushDSPConnectionRequests( true );
    }

    {
        DSPConnectionRequest *request = (DSPConnectionRequest *)mSystem->mConnectionRequestFreeHead.getNext();
        request->removeNode();
        request->addBefore( &mSystem->mConnectionRequestUsedHead );

        request->mThis   = this;
        request->mTarget = NULL;

        if ( inputs && outputs ) {
            request->mRequest        = DSPCONNECTION_REQUEST_DISCONNECTALL;
            request->mThis->mFlags  |= DSPI_FLAG_0x100;
        } else if ( inputs ) {
            request->mRequest = DSPCONNECTION_REQUEST_DISCONNECTALLINPUTS;
        } else {
            request->mRequest        = DSPCONNECTION_REQUEST_DISCONNECTALLOUTPUTS;
            request->mThis->mFlags  |= DSPI_FLAG_0x100;
        }
    }

    FMOD_OS_CriticalSection_Leave( mSystem->mDSPConnectionCrit );

    return FMOD_OK;
} // 0x80492A98

/*
====================
DSPI::insertInputBetween
====================
*/
FMOD_RESULT DSPI::insertInputBetween( DSPI *dsptoinsert, int inputindex, DSPConnectionI **connection_out ) {
    DSPConnectionI *connection;
    FMOD_RESULT     result;

    result = mSystem->mDSPConnectionPool.alloc( &connection, true );
    if ( result != FMOD_OK ) {
        return result;
    }

    connection->reset();

    FMOD_OS_CriticalSection_Enter( mSystem->mDSPConnectionCrit );

    if ( mSystem->mConnectionRequestFreeHead.isEmpty() ) {
        mSystem->flushDSPConnectionRequests( true );
    }

    {
        DSPConnectionRequest *request = (DSPConnectionRequest *)mSystem->mConnectionRequestFreeHead.getNext();
        request->removeNode();
        request->addBefore( &mSystem->mConnectionRequestUsedHead );

        request->mThis       = this;
        request->mTarget     = dsptoinsert;
        request->mConnection = connection;
        request->mInputIndex = inputindex;
        request->mRequest    = DSPCONNECTION_REQUEST_INSERTINBETWEENFORADDDSP;
    }

    FMOD_OS_CriticalSection_Leave( mSystem->mDSPConnectionCrit );

    if ( connection_out ) {
        *connection_out = connection;
    }

    return FMOD_OK;
} // 0x80492C00

/*
====================
DSPI::insertInputBetweenInternal
====================
*/
FMOD_RESULT DSPI::insertInputBetweenInternal( DSPI *dsp, int inputindex, DSPConnectionI *connection, bool protect ) {
    FMOD_RESULT     result;
    DSPI           *target = NULL;
    DSPConnectionI *targetconnection;

    if ( dsp->mFlags & DSPI_FLAG_0x20 ) {
        result = dsp->removeInternal( protect );
        if ( result != FMOD_OK ) {
            return result;
        }
    } else {
        result = dsp->disconnectFromInternal( NULL, NULL, protect );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    getInput( inputindex, &target, &targetconnection, protect );

    if ( target ) {
        result = disconnectFromInternal( target, targetconnection, protect );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    result = addInputInternal( dsp, false, connection, NULL, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( target ) {
        result = dsp->addInputInternal( target, false, NULL, NULL, protect );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    return FMOD_OK;
} // 0x80492D50

/*
====================
DSPI::remove
====================
*/
FMOD_RESULT DSPI::remove() {
    return removeInternal( true );
} // 0x80492E70

/*
====================
DSPI::removeInternal
====================
*/
FMOD_RESULT DSPI::removeInternal( bool protect ) {
    FMOD_RESULT result;
    DSPI       *output;
    DSPI       *input;
    int         numinputs;
    int         numoutputs;

    if ( !( mFlags & DSPI_FLAG_0x20 ) ) {
        return disconnectFromInternal( NULL, NULL, protect );
    }

    result = getNumInputs( &numinputs, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = getNumOutputs( &numoutputs, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( !numinputs && !numoutputs ) {
        return FMOD_OK;
    }

    if ( numinputs != 1 || numoutputs != 1 ) {
        mFlags &= ~DSPI_FLAG_0x20;
        return disconnectFromInternal( NULL, NULL, protect );
    }

    result = setActive( false );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = getInput( 0, &input, NULL, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = getOutput( 0, &output, NULL, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = disconnectFromInternal( NULL, NULL, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = output->addInputInternal( input, false, NULL, NULL, protect );
    if ( result != FMOD_OK ) {
        return result;
    }

    mFlags &= ~DSPI_FLAG_0x20;

    return FMOD_OK;
} // 0x80492E78

/*
====================
DSPI::getNumInputs
====================
*/
FMOD_RESULT DSPI::getNumInputs( int *numinputs, bool protect ) {
    if ( !numinputs ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( protect ) {
        mSystem->flushDSPConnectionRequests( true );
        FMOD_OS_CriticalSection_Enter( mSystem->mDSPConnectionCrit );
    }

    *numinputs = mNumInputs;

    if ( protect ) {
        FMOD_OS_CriticalSection_Leave( mSystem->mDSPConnectionCrit );
    }

    return FMOD_OK;
} // 0x8049305C

/*
====================
DSPI::getNumOutputs
====================
*/
FMOD_RESULT DSPI::getNumOutputs( int *numoutputs, bool protect ) {
    if ( !numoutputs ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( protect ) {
        mSystem->flushDSPConnectionRequests( true );
        FMOD_OS_CriticalSection_Enter( mSystem->mDSPConnectionCrit );
    }

    *numoutputs = mNumOutputs;

    if ( protect ) {
        FMOD_OS_CriticalSection_Leave( mSystem->mDSPConnectionCrit );
    }

    return FMOD_OK;
} // 0x804930EC

/*
====================
DSPI::reset
====================
*/
FMOD_RESULT DSPI::reset() {
    if ( !mDescription.reset ) {
        return FMOD_ERR_UNSUPPORTED;
    }

    instance = (FMOD_DSP *)this;
    return mDescription.reset( (FMOD_DSP_STATE *)this );
} // 0x8049317C

/*
====================
DSPI::setParameter
====================
*/
FMOD_RESULT DSPI::setParameter( int index, float value ) {
    FMOD_RESULT result;

    if ( !mDescription.setparameter ) {
        return FMOD_ERR_UNSUPPORTED;
    }

    if ( index < 0 || index > mDescription.numparameters ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( value < mDescription.paramdesc[index].min ) {
        value = mDescription.paramdesc[index].min;
    }
    if ( value > mDescription.paramdesc[index].max ) {
        value = mDescription.paramdesc[index].max;
    }

    instance = (FMOD_DSP *)this;
    result   = mDescription.setparameter( (FMOD_DSP_STATE *)this, index, value );
    if ( result != FMOD_OK ) {
        return result;
    }

    return FMOD_OK;
} // 0x804931B8

/*
====================
DSPI::getParameter
====================
*/
FMOD_RESULT DSPI::getParameter( int index, float *value, char *valuestr, int valuestrlen ) {
    FMOD_RESULT result;
    float       v;
    char        s[32];

    if ( !mDescription.getparameter ) {
        return FMOD_ERR_UNSUPPORTED;
    }

    if ( index < 0 || index > mDescription.numparameters ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    instance = (FMOD_DSP *)this;
    result   = mDescription.getparameter( (FMOD_DSP_STATE *)this, index, &v, s );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( value ) {
        *value = v;
    }
    if ( valuestr ) {
        FMOD_strncpy( valuestr, s, valuestrlen > 16 ? 16 : valuestrlen );
    }

    return FMOD_OK;
} // 0x80493264

/*
====================
DSPI::getNumParameters
====================
*/
FMOD_RESULT DSPI::getNumParameters( int *numparams ) {
    if ( !numparams ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numparams = mDescription.numparameters;
    return FMOD_OK;
} // 0x80493344

/*
====================
DSPI::getParameterInfo
====================
*/
FMOD_RESULT DSPI::getParameterInfo( int index, char *name, char *label, char *description, int descriptionlen,
                                    float *min, float *max ) {
    if ( index < 0 || index >= mDescription.numparameters ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( name ) {
        FMOD_strcpy( name, mDescription.paramdesc[index].name );
    }
    if ( description && descriptionlen ) {
        if ( mDescription.paramdesc[index].description ) {
            FMOD_strncpy( description, mDescription.paramdesc[index].description, descriptionlen );
        } else {
            description[0] = '\0';
        }
    }
    if ( label ) {
        FMOD_strcpy( label, mDescription.paramdesc[index].label );
    }
    if ( min ) {
        *min = mDescription.paramdesc[index].min;
    }
    if ( max ) {
        *max = mDescription.paramdesc[index].max;
    }

    return FMOD_OK;
} // 0x80493364

/*
====================
DSPI::showConfigDialog
====================
*/
FMOD_RESULT DSPI::showConfigDialog( void *hwnd, bool show ) {
    if ( !mDescription.config ) {
        return FMOD_ERR_UNSUPPORTED;
    }

    instance = (FMOD_DSP *)this;
    return mDescription.config( (FMOD_DSP_STATE *)this, hwnd, show );
} // 0x80493480

/*
====================
DSPI::getInfo
====================
*/
FMOD_RESULT DSPI::getInfo( char *name, unsigned int *version, int *channels, int *configwidth, int *configheight ) {
    if ( name ) {
        FMOD_strncpy( name, mDescription.name, 32 );
    }
    if ( version ) {
        *version = mDescription.version;
    }
    if ( channels ) {
        *channels = mDescription.channels;
    }
    if ( configwidth ) {
        *configwidth = mDescription.configwidth;
    }
    if ( configheight ) {
        *configheight = mDescription.configheight;
    }

    return FMOD_OK;
} // 0x804934BC

/*
====================
DSPI::getType
====================
*/
FMOD_RESULT DSPI::getType( FMOD_DSP_TYPE *type ) {
    if ( type ) {
        *type = mDescription.mType;
    }

    return FMOD_OK;
} // 0x80493550

/*
====================
DSPI::setDefaults
====================
*/
FMOD_RESULT DSPI::setDefaults( float frequency, float volume, float pan, int priority ) {
    if ( volume > 1.0f ) {
        volume = 1.0f;
    }
    if ( volume < 0.0f ) {
        volume = 0.0f;
    }

    if ( pan < -1.0f ) {
        pan = -1.0f;
    }
    if ( pan > 1.0f ) {
        pan = 1.0f;
    }

    if ( priority < 0 ) {
        priority = 0;
    }
    if ( priority > 256 ) {
        priority = 256;
    }

    mDefaultFrequency = frequency;
    mDefaultVolume    = volume;
    mDefaultPan       = pan;
    mDefaultPriority  = priority;

    return FMOD_OK;
} // 0x80493568

/*
====================
DSPI::getDefaults
====================
*/
FMOD_RESULT DSPI::getDefaults( float *frequency, float *volume, float *pan, int *priority ) {
    if ( frequency ) {
        *frequency = mDefaultFrequency;
    }
    if ( volume ) {
        *volume = mDefaultVolume;
    }
    if ( pan ) {
        *pan = mDefaultPan;
    }
    if ( priority ) {
        *priority = mDefaultPriority;
    }

    return FMOD_OK;
} // 0x804935D8

/*
====================
DSPI::setUserData
====================
*/
FMOD_RESULT DSPI::setUserData( void *userdata ) {
    mDescription.userdata = userdata;
    return FMOD_OK;
} // 0x80493620

/*
====================
DSPI::setTargetFrequency
====================
*/
FMOD_RESULT DSPI::setTargetFrequency( int frequency ) {
    mTargetFrequency = frequency;
    return FMOD_OK;
} // 0x8049362C

/*
====================
DSPI::getTargetFrequency
====================
*/
FMOD_RESULT DSPI::getTargetFrequency( int *frequency ) {
    if ( !frequency ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *frequency = mTargetFrequency;
    return FMOD_OK;
} // 0x80493638

/*
====================
DSPI::stopBuffering
====================
*/
FMOD_RESULT DSPI::stopBuffering() {
    return FMOD_OK;
} // 0x80493658

} // namespace FMOD
