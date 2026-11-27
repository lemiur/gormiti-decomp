/*
 * fmod_dsp_resampler_multiinput.cpp: FMOD::DSPResamplerMultiInput, the resampler that reads its sound from the
 * DSP units connected to its inputs instead of a read callback.
 * Names and layout: Gormiti link map and DWARF (fmodex.a fmod_dsp_resampler_multiinput.obj).
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_dsp_resampler_multiinput.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_dsp_resampler.h>
#include <libs/FMOD/src/fmod_dsp_resampler_multiinput.h>
#include <libs/FMOD/src/fmod_dspi.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <string.h>

namespace FMOD {

/*
====================
DSPResamplerMultiInput::execute

Fills the output with the mix of the unit's inputs, resampled. The resample buffer is topped up block by
block by running the inputs (DSPFilter::execute) one tick back, silence where they fail, and the resampler
then steps through it at the unit's speed. Unlike DSPResampler::execute the sound position is not advanced
here and the buffer channel count follows what the inputs produced.

The local remainder is not in the Final's DWARF (it lives in the register pair r30:r31); it is the local
DSPResampler::execute uses for the same rounding.
====================
*/
FMOD_RESULT DSPResamplerMultiInput::execute( float *inbuffer, float **outbuffer, unsigned int *length, int inchannels,
                                             int *outchannels, FMOD_SPEAKERMODE speakermode, unsigned int tick ) {
    FMOD_RESULT result = FMOD_OK;

    if ( tick >= mNoDMA->mDSPFinishTick ) {
        return FMOD_OK;
    }

    *outbuffer   = inbuffer;
    *outchannels = inchannels;

    mFlags |= DSPI_FLAG_0x10;

    if ( mDSPTick != tick ) {
        float       *readbuffer        = mBuffer;
        int          inlength          = *length;
        int          readoffset        = 0;
        int          inputworkbuffused = mSystem->mDSPReadBuffIndex;
        FMOD_SINT64P speed;

        speed.mValue = mSpeed.mValue;

        if ( !readbuffer ) {
            return FMOD_ERR_INTERNAL;
        }

        do {
            unsigned int       rlength;
            FMOD_RESAMPLER_END endflag = FMOD_RESAMPLER_END_MIXBUFFER;

            while ( mFill ) {
                unsigned int oldresamplebufferpos, readlen;

                oldresamplebufferpos = mResampleBufferPos;
                readlen              = mResampleBlockLength;

                {   // the Final's DWARF scopes these three locals in a block of their own
                    float *resamplebuff =(float *)mResampleBuffer + oldresamplebufferpos * mResampleBufferChannels;
                    float *outbuff;
                    int    outch;

                    mSystem->mDSPReadBuffIndex = inputworkbuffused;

                    updateDSPTick( tick - 1 );

                    result = DSPFilter::execute( resamplebuff, &outbuff, &readlen, inchannels, &outch, speakermode, tick );
                    if ( result != FMOD_OK ) {
                        outbuff = resamplebuff;
                        memset( resamplebuff, 0, readlen * mResampleBufferChannels * sizeof( float ) );
                        mResampleFinishPos = mResampleBufferPos;
                    }

                    mResampleBufferChannels = outch;
                    if ( outbuff != resamplebuff ) {
                        memcpy( resamplebuff, outbuff, readlen * mResampleBufferChannels * sizeof( float ) );
                    }
                }

                mResampleBufferPos += readlen;
                if ( mResampleBufferPos >= mResampleBufferLength ) {
                    mResampleBufferPos = 0;
                }

                // The first block is copied past the end of the buffer, so that the resampler can read over the
                // wrap.
                if ( oldresamplebufferpos == 0 ) {
                    unsigned int count;

                    for ( count = 0; count < mResampleBufferChannels * mOverflowLength * 2; count++ ) {
                        ( (float *)mResampleBuffer )[count + mResampleBufferLength * mResampleBufferChannels] = ( (float *)mResampleBuffer )[count];
                    }
                }

                mFill--;
            }

            rlength = inlength;

            if ( speed.mValue > 0x100 ) {
                FMOD_UINT64P mixesleft;
                int          nextpos;

                nextpos = mResamplePosition.mHi - mOverflowLength;
                nextpos = nextpos / (int)mResampleBlockLength;
                nextpos++;
                nextpos *= mResampleBlockLength;
                nextpos += mOverflowLength;

                mixesleft.mHi = nextpos;
                mixesleft.mLo = 0;
                mixesleft.mValue -= mResamplePosition.mValue;

                // Output samples until then, rounded up.
                unsigned long long remainder = mixesleft.mValue % speed.mValue;

                mixesleft.mValue = mixesleft.mValue / speed.mValue;
                if ( remainder ) {
                    mixesleft.mValue++;
                }

                if ( mixesleft.mValue <= (unsigned int)inlength ) {
                    endflag = FMOD_RESAMPLER_END_RESAMPLEBUFFER;
                    rlength = mixesleft.mLo;
                }
            }

            if ( speed.mHi == 1 && speed.mLo == 0 ) {
                memcpy( readbuffer + readoffset * mResampleBufferChannels,
                        (float *)mResampleBuffer + mResamplePosition.mHi * mResampleBufferChannels,
                        rlength * sizeof( float ) * mResampleBufferChannels );

                mResamplePosition.mValue += speed.mValue * rlength;
            } else {
                switch ( mSystem->mResampleMethod ) {
                    case FMOD_DSP_RESAMPLER_NOINTERP:
                        FMOD_Resampler_NoInterp( readbuffer + readoffset * mResampleBufferChannels, rlength, mResampleBuffer,
                                                 FMOD_SOUND_FORMAT_PCMFLOAT, &mResamplePosition, &speed, mResampleBufferChannels );
                        break;
                    case FMOD_DSP_RESAMPLER_LINEAR:
                        FMOD_Resampler_Linear( readbuffer + readoffset * mResampleBufferChannels, rlength, mResampleBuffer,
                                               FMOD_SOUND_FORMAT_PCMFLOAT, &mResamplePosition, &speed, mResampleBufferChannels );
                        break;
                    default:
                        FMOD_Resampler_Linear( readbuffer + readoffset * mResampleBufferChannels, rlength, mResampleBuffer,
                                               FMOD_SOUND_FORMAT_PCMFLOAT, &mResamplePosition, &speed, mResampleBufferChannels );
                        break;
                }
            }

            if ( mResamplePosition.mHi >= mResampleBufferLength + mOverflowLength ) {
                mResamplePosition.mHi -= mResampleBufferLength;
            }

            inlength -= rlength;
            readoffset += rlength;

            mFlags &= ~DSPI_FLAG_0x10;

            if ( endflag == FMOD_RESAMPLER_END_SOUND ) {
                mNoDMA->mDSPFinishTick = tick;
                break;
            } else if ( endflag == FMOD_RESAMPLER_END_RESAMPLEBUFFER ) {
                mFill++;
            }
        } while ( inlength > 0 );

        *outbuffer   = readbuffer;
        *outchannels = mResampleBufferChannels;
    } else {
        *outbuffer   = mBuffer;
        *outchannels = mResampleBufferChannels;
        mFlags &= ~DSPI_FLAG_0x10;
    }

    mLastChannels = *outchannels;

    return result;
} // 0x8048CC64

/*
====================
DSPResamplerMultiInput::addInput

Connects the input and restarts the resampling from the start of an empty buffer.
====================
*/
FMOD_RESULT DSPResamplerMultiInput::addInput( DSPI *target ) {
    FMOD_RESULT result;

    result = DSPI::addInput( target, NULL );
    if ( result != FMOD_OK ) {
        return result;
    }

    mResampleBufferPos       = 0;
    mFill                    = 2;
    mPosition.mValue         = 0;
    mResamplePosition.mValue = 0;

    return FMOD_OK;
} // 0x8048D0FC

} // namespace FMOD
