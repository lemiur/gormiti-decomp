// Unit name and boundary: Gormiti link map (fmodex.a fmod_channel_stream.obj) and DWARF
/*
 * fmod_channel_stream.cpp: FMOD::ChannelStream, the real channel of a stream. It owns the real channels
 * that play the stream's sample (one per subchannel), forwards each channel call to them, and is
 * updated from the stream thread to decode the stream into the sample ahead of the play cursor.
 * Reconstructed from retail with the names, locals and line table of the Gormiti DWARF
 * (fmod_channel_stream.cpp).
 */

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_async.h>
#include <libs/FMOD/src/fmod_channel_stream.h>
#include <libs/FMOD/src/fmod_channeli.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_file.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <stddef.h>

namespace FMOD {

/*
====================
ChannelStream::ChannelStream

Starts with one real channel slot and no real channels.
====================
*/
ChannelStream::ChannelStream() {
    int count;

    for ( count = 0; count < 16; count++ ) {
        mRealChannel[count] = NULL;
    }

    mSamplesPlayed = mSamplesWritten = 0;
    mNumRealChannels = 1;
} // 0x8045C870

/*
====================
ChannelStream::set2DFreqVolumePanFor3D
====================
*/
FMOD_RESULT ChannelStream::set2DFreqVolumePanFor3D() {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->set2DFreqVolumePanFor3D();
    }

    return result;
} // 0x8045C920

/*
====================
ChannelStream::moveChannelGroup
====================
*/
FMOD_RESULT ChannelStream::moveChannelGroup( ChannelGroupI *oldchannelgroup, ChannelGroupI *newchannelgroup,
                                             bool forcedspreconnect ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->moveChannelGroup( oldchannelgroup, newchannelgroup, forcedspreconnect );
    }

    return result;
} // 0x8045C990

/*
====================
ChannelStream::alloc

Binds the real channels to the stream's sample (or its subsamples) and adds the channel to the
system's list of streams to update.
====================
*/
FMOD_RESULT ChannelStream::alloc() {
    FMOD_RESULT result;
    Stream     *stream = static_cast< Stream * >( mSound );
    int         count;

    mFlags &= ~CHANNELREAL_FLAG_0x80;

    mSystem         = stream->mSystem;
    mFinished       = false;
    mLastPCM        = 0;
    mDecodeOffset   = 0;
    if ( stream->mSubSoundParent ) {
        mPosition = static_cast< Stream * >( stream->mSubSoundParent )->mInitialPosition;
    } else {
        mPosition = stream->mInitialPosition;
    }

    mSamplesPlayed  = 0;
    mSamplesWritten = 0;

    mMinFrequency = mRealChannel[0]->mMinFrequency;
    if ( mMinFrequency < 100.0f ) {
        mMinFrequency = 100.0f;
    }
    mMaxFrequency = mRealChannel[0]->mMaxFrequency;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        Sample *sample;

        sample = stream->mSample;
        if ( sample ) {
            // A stream that fits its sample whole is played straight from the sample.
            if ( !( stream->mMode & FMOD_OPENUSER ) && stream->mLength <= sample->mLength && !stream->mSubSoundList &&
                 ( sample->mMode & FMOD_SOFTWARE ) ) {
                stream->mFlags |= SOUNDI_FLAG_EOF;
                stream->mFlags |= SOUNDI_FLAG_0x80;

                if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) ) {
                    sample->setMode( FMOD_LOOP_NORMAL );
                    sample->setLoopPoints( stream->mLoopStart, FMOD_TIMEUNIT_PCM,
                                           stream->mLoopStart + stream->mLoopLength - 1, FMOD_TIMEUNIT_PCM );
                } else {
                    sample->setMode( FMOD_LOOP_OFF );
                    sample->setLoopPoints( 0, FMOD_TIMEUNIT_PCM, sample->mLength - 1, FMOD_TIMEUNIT_PCM );
                }
            } else {
                stream->mFlags &= ~SOUNDI_FLAG_0x80;

                sample->setMode( FMOD_LOOP_NORMAL );
                sample->setLoopPoints( 0, FMOD_TIMEUNIT_PCM, sample->mLength - 1, FMOD_TIMEUNIT_PCM );
            }

            if ( sample->mNumSubSamples ) {
                sample = static_cast< Sample * >( sample->mSubSample[count] );
            }

            sample->mSubSoundParent = stream;

            mRealChannel[count]->mMode       = sample->mMode;
            mRealChannel[count]->mLoopStart  = sample->mLoopStart;
            mRealChannel[count]->mLoopLength = sample->mLoopLength;
            mRealChannel[count]->mLength     = sample->mLength;
        }

        mRealChannel[count]->mSound           = sample;
        mRealChannel[count]->mSubChannelIndex = count;
        mRealChannel[count]->mDSP             = NULL;
        mRealChannel[count]->mLoopCount       = -1;
        mRealChannel[count]->mParent          = mParent;

        result = mRealChannel[count]->alloc();
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    FMOD_OS_CriticalSection_Enter( mSystem->mStreamListCrit );
    mStreamNode.setData( this );
    mStreamNode.addBefore( &mSystem->mStreamListChannelHead );
    FMOD_OS_CriticalSection_Leave( mSystem->mStreamListCrit );

    return FMOD_OK;
} // 0x8045CA08

/*
====================
ChannelStream::start

Starts every real channel playing.
====================
*/
FMOD_RESULT ChannelStream::start() {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    if ( !mRealChannel[0] ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->start();
        if ( result != FMOD_OK ) {
            return result;
        }

        mRealChannel[count]->mFlags &= ~CHANNELREAL_FLAG_0x80;
        mRealChannel[count]->mFlags &= ~CHANNELREAL_FLAG_0x10;
        mRealChannel[count]->mFlags |= CHANNELREAL_FLAG_PLAYING;
    }

    return result;
} // 0x8045CCF8

/*
====================
ChannelStream::update
====================
*/
FMOD_RESULT ChannelStream::update( int delta ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->update( delta );
    }

    return result;
} // 0x8045CDB8

/*
====================
ChannelStream::updateStream

Called from the stream thread: decodes the stream into its sample block by block while the play
cursor allows, then advances the stream's position by what the real channel played, looping or
ending it at the loop end.
====================
*/
FMOD_RESULT ChannelStream::updateStream() {
    FMOD_RESULT          result;
    Sample              *sample;
    Stream              *stream;
    unsigned int         pcm = 0;
    int                  delta;
    LocalCriticalSection crit( mSystem->mStreamRealchanCrit );

    crit.enter();

    stream = static_cast< Stream * >( mSound );
    if ( !stream ) {
        return FMOD_OK;
    }

    sample = stream->mSample;

    if ( stream->mOpenState != FMOD_OPENSTATE_READY ) {
        if ( stream->mOpenState == FMOD_OPENSTATE_SETPOSITION ) {
            stream->mFlags |= SOUNDI_FLAG_0x400;
        }
        return FMOD_ERR_NOTREADY;
    }

    stream->mFlags &= ~SOUNDI_FLAG_0x400;

    if ( mFlags & CHANNELREAL_FLAG_0x80 ) {
        return FMOD_OK;
    }

    if ( mRealChannel[0] ) {
        bool isplaying;

        result = mRealChannel[0]->isPlaying( &isplaying, false );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( !isplaying ) {
            mFinished = true;
        }
    }

    if ( mFinished ) {
        stream->mFlags |= SOUNDI_FLAG_EOF;
        return FMOD_OK;
    }

    if ( mRealChannel[0] ) {
        result = mRealChannel[0]->updateStream();
        if ( result != FMOD_OK ) {
            return result;
        }

        result = mRealChannel[0]->getPosition( &pcm, FMOD_TIMEUNIT_PCM );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    crit.leave();

    // Decode a block at a time while the play cursor is at least a block away from the decode cursor.
    while ( ( mSamplesPlayed > mSamplesWritten && mSamplesPlayed - mSamplesWritten >= stream->mBlockSize ) ||
            ( mSamplesPlayed && mSamplesPlayed < mSamplesWritten &&
              mSamplesWritten - mSamplesPlayed >= stream->mBlockSize ) ) {
        unsigned int len;

        crit.enter();

        if ( ( mFlags & CHANNELREAL_FLAG_0x80 ) || ( stream->mFlags & SOUNDI_FLAG_0x80 ) ) {
            break;
        }

        len = stream->mBlockSize;
        if ( mDecodeOffset > sample->mLength ) {
            len = 0;
        } else if ( mDecodeOffset + len > sample->mLength ) {
            len = sample->mLength - mDecodeOffset;
        }

        crit.leave();

        result = stream->fill( mDecodeOffset, len, NULL, false );

        crit.enter();

        if ( result != FMOD_OK && result != FMOD_ERR_FILE_EOF && result != FMOD_ERR_FILE_DISKEJECTED ) {
            int count;

            for ( count = 0; count < mNumRealChannels; count++ ) {
                if ( mRealChannel[count] ) {
                    mRealChannel[count]->setPaused( true );
                }
            }

            stream->mOpenState = FMOD_OPENSTATE_ERROR;
            if ( stream->mAsyncData ) {
                stream->mAsyncData->mResult = result;
            }

            mFinished = true;
            return result;
        }

        stream->mFlags |= SOUNDI_FLAG_0x10;

        mDecodeOffset += len;
        if ( mDecodeOffset >= sample->mLength ) {
            mDecodeOffset -= sample->mLength;
        }

        mSamplesWritten += len;

        crit.leave();
    }

    // What the real channel played since the last update, across the sample's wrap.
    delta = pcm - mLastPCM;
    if ( delta < 0 ) {
        delta += sample->mLoopLength;
    }
    if ( delta < 0 ) {
        delta = 0;
    }

    // The Gormiti DWARF scopes endpoint and len to a lexical block over the loop-end handling.
    {
        unsigned int endpoint;
        unsigned int len;

        len = mLoopStart + mLoopLength;

        if ( stream->mLength < len ) {
            mLoopLength = stream->mLength - mLoopStart;
        }

        if ( ( mMode & FMOD_LOOP_NORMAL ) && mLoopCount ) {
            endpoint = mLoopStart + mLoopLength - 1;
        } else {
            endpoint = stream->mLength - 1;
        }

        mPosition += delta;
        if ( mPosition > endpoint ) {
            if ( ( ( mMode & FMOD_LOOP_NORMAL ) && mLoopCount ) || stream->mLength == (unsigned int)-1 ) {
                mPosition -= mLoopLength;
                if ( mLoopCount > 0 ) {
                    mLoopCount--;
                }
            } else if ( stream->mFlags & SOUNDI_FLAG_EOF ) {
                int count;

                mPosition = stream->mLength;

                for ( count = 0; count < mNumRealChannels; count++ ) {
                    if ( mRealChannel[count] ) {
                        mRealChannel[count]->setPaused( true );
                    }
                }

                mFinished = true;
            }
        }
    }

    mSamplesPlayed += delta;
    mLastPCM = pcm;

    return FMOD_OK;
} // 0x8045CE38

/*
====================
ChannelStream::setMode

Sets the mode on the channel and the stream; the real channels play the sample without the stream's
loop mode.
====================
*/
FMOD_RESULT ChannelStream::setMode( FMOD_MODE mode ) {
    FMOD_RESULT result;
    int         count;

    result = ChannelReal::setMode( mode );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = mSound->setMode( mode );
    if ( result != FMOD_OK ) {
        return result;
    }

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setMode( mode & ~( FMOD_LOOP_OFF | FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) );
    }

    return result;
} // 0x8045D378

/*
====================
ChannelStream::stop

Stops and releases the real channels and takes the channel off the system's stream list. The stream
thread's own update lock is not taken when the stream thread itself stops a non-blocking stream.
====================
*/
FMOD_RESULT ChannelStream::stop() {
    FMOD_RESULT  result = FMOD_OK;
    unsigned int id;

    mFinished = true;

    FMOD_OS_Thread_GetCurrentID( &id );

    if ( !( mMode & FMOD_NONBLOCKING ) || id != mSystem->mMainThreadID ) {
        if ( mSound && mSound->mCodec && mSound->mCodec->mFile ) {
            mSound->mCodec->mFile->cancel();
        }

        FMOD_OS_CriticalSection_Enter( mSystem->mStreamUpdateCrit );
    }

    FMOD_OS_CriticalSection_Enter( mSystem->mStreamRealchanCrit );
    // The Gormiti DWARF scopes count to a lexical block over the loop.
    {
        int count;

        for ( count = 0; count < mNumRealChannels; count++ ) {
            if ( mRealChannel[count] ) {
                mRealChannel[count]->mFlags &= ~CHANNELREAL_FLAG_0x100;
                mRealChannel[count]->mFlags &= ~CHANNELREAL_FLAG_0x10;
                mRealChannel[count]->mFlags &= ~CHANNELREAL_FLAG_PLAYING;
                mRealChannel[count]->mFlags &= ~CHANNELREAL_FLAG_PAUSED;
                mRealChannel[count]->mFlags |= CHANNELREAL_FLAG_0x80;

                result = mRealChannel[count]->stop();

                mRealChannel[count]->mSound  = NULL;
                mRealChannel[count]->mDSP    = NULL;
                mRealChannel[count]->mParent = NULL;
                mRealChannel[count]          = NULL;
            }
        }
    }
    FMOD_OS_CriticalSection_Leave( mSystem->mStreamRealchanCrit );

    if ( !( mMode & FMOD_NONBLOCKING ) || id != mSystem->mMainThreadID ) {
        FMOD_OS_CriticalSection_Leave( mSystem->mStreamUpdateCrit );
    }

    FMOD_OS_CriticalSection_Enter( mSystem->mStreamListCrit );
    if ( mSystem->mStreamListChannelNext == &mStreamNode ) {
        mSystem->mStreamListChannelNext = mStreamNode.getNext();
    }
    mStreamNode.removeNode();
    mStreamNode.setData( NULL );
    FMOD_OS_CriticalSection_Leave( mSystem->mStreamListCrit );

    return result;
} // 0x8045D42C

/*
====================
ChannelStream::setPaused
====================
*/
FMOD_RESULT ChannelStream::setPaused( bool paused ) {
    FMOD_RESULT          result = FMOD_OK;
    int                  count;
    LocalCriticalSection crit( mSystem->mStreamRealchanCrit );

    if ( mFlags & CHANNELREAL_FLAG_0x4000 ) {
        return FMOD_OK;
    }

    crit.enter();

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setPaused( paused );
    }

    return result;
} // 0x8045D630

/*
====================
ChannelStream::setVolume

Applies the volume through the parent's speaker levels or speaker mix when the stream has more than one
subchannel and was last panned that way.
====================
*/
FMOD_RESULT ChannelStream::setVolume( float volume ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    if ( mNumRealChannels > 1 && mParent->mLevels && mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_SPEAKERLEVELS ) {
        for ( count = 0; count < mNumRealChannels; count++ ) {
            result = mRealChannel[count]->updateSpeakerLevels( volume );
        }
    } else if ( mNumRealChannels > 1 && mParent->mLastPanMode == FMOD_CHANNEL_PANMODE_SPEAKERMIX ) {
        for ( count = 0; count < mNumRealChannels; count++ ) {
            result = mRealChannel[count]->setSpeakerMix( mParent->mSpeakerFL, mParent->mSpeakerFR, mParent->mSpeakerC,
                                                         mParent->mSpeakerLFE, mParent->mSpeakerBL,
                                                         mParent->mSpeakerBR, mParent->mSpeakerSL,
                                                         mParent->mSpeakerSR );
        }
    } else {
        for ( count = 0; count < mNumRealChannels; count++ ) {
            result = mRealChannel[count]->setVolume( volume );
        }
    }

    return result;
} // 0x8045D6FC

/*
====================
ChannelStream::setFrequency
====================
*/
FMOD_RESULT ChannelStream::setFrequency( float frequency ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setFrequency( frequency );
    }

    return result;
} // 0x8045D86C

/*
====================
ChannelStream::setPan

A stereo stream pans its two subchannels hard left and right.
====================
*/
FMOD_RESULT ChannelStream::setPan( float pan, float fbpan ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        if ( mNumRealChannels > 1 ) {
            if ( mNumRealChannels == 2 || ( mSound && mSound->mDefaultChannelMask == SOUNDI_CHANNELMASK_ALLSTEREO ) ) {
                pan = ( count & 1 ) ? 1.0f : -1.0f;
            }
        }

        result = mRealChannel[count]->setPan( pan, fbpan );
    }

    return result;
} // 0x8045D8EC

/*
====================
ChannelStream::setDSPClockDelay
====================
*/
FMOD_RESULT ChannelStream::setDSPClockDelay() {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setDSPClockDelay();
    }

    return result;
} // 0x8045D9CC

/*
====================
ChannelStream::setSpeakerMix
====================
*/
FMOD_RESULT ChannelStream::setSpeakerMix( float frontleft, float frontright, float center, float lfe,
                                          float backleft, float backright, float sideleft, float sideright ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setSpeakerMix( frontleft, frontright, center, lfe, backleft, backright,
                                                     sideleft, sideright );
    }

    return result;
} // 0x8045DA3C

/*
====================
ChannelStream::setSpeakerLevels
====================
*/
FMOD_RESULT ChannelStream::setSpeakerLevels( int speaker, float *levels, int numlevels ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setSpeakerLevels( speaker, levels, numlevels );
    }

    return result;
} // 0x8045DAFC

/*
====================
ChannelStream::setPositionEx

Moves the stream. A stream played whole from its sample moves the real channels only; otherwise the
real channels are paused (unless called from the async thread), the stream is seeked and flushed, and
the real channels restart from the start of the sample.
====================
*/
FMOD_RESULT ChannelStream::setPositionEx( unsigned int position, unsigned int postype, bool fromasync ) {
    FMOD_RESULT result = FMOD_OK;
    bool        paused;
    Stream     *stream;

    if ( mFlags & CHANNELREAL_FLAG_0x80 ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    stream = static_cast< Stream * >( mSound );
    if ( !stream ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( postype == FMOD_TIMEUNIT_MS || postype == FMOD_TIMEUNIT_PCM || postype == FMOD_TIMEUNIT_PCMBYTES ) {
        switch ( postype ) {
            case FMOD_TIMEUNIT_MS: {
                position = (unsigned int)( (float)position / 1000.0f * stream->mDefaultFrequency );
                postype  = FMOD_TIMEUNIT_PCM;
                break;
            }
            case FMOD_TIMEUNIT_PCMBYTES: {
                stream->getSamplesFromBytes( position, &position );
                postype = FMOD_TIMEUNIT_PCM;
                break;
            }
        }
    }

    if ( postype == FMOD_TIMEUNIT_SENTENCE_SOUND ) {
        stream->mSubSoundIndex = stream->mSubSoundList[position].mIndex;
        postype                = FMOD_TIMEUNIT_MS;
        position               = 0;
    }

    if ( stream->mFlags & SOUNDI_FLAG_0x80 ) {
        int count;

        for ( count = 0; count < mNumRealChannels; count++ ) {
            mRealChannel[count]->setPosition( position, FMOD_TIMEUNIT_PCM );
        }

        mLastPCM        = position;
        mDecodeOffset   = 0;
        mPosition       = position;
        mSamplesWritten = 0;
        mSamplesPlayed  = 0;
    } else if ( postype != FMOD_TIMEUNIT_PCM || stream->mSubSoundIndex != stream->mCodec->mSubSoundIndex ||
                ( stream->mFlags & SOUNDI_FLAG_0x10 ) ||
                ( ( mFlags & CHANNELREAL_FLAG_PLAYING ) && !( mParent->mFlags & CHANNELI_FLAG_PAUSED ) ) ) {
        unsigned int threadid;
        int          count;

        FMOD_OS_Thread_GetCurrentID( &threadid );

        mRealChannel[0]->getPaused( &paused );

        if ( !fromasync ) {
            FMOD_OS_CriticalSection_Enter( mSystem->mStreamUpdateCrit );

            for ( count = 0; count < mNumRealChannels; count++ ) {
                mRealChannel[count]->setPaused( true );
            }
        }

        result = stream->setPosition( position, postype );
        if ( result == FMOD_OK ) {
            for ( count = 0; count < mNumRealChannels; count++ ) {
                mRealChannel[count]->setPosition( 0, FMOD_TIMEUNIT_PCM );
            }

            mLastPCM        = 0;
            mDecodeOffset   = 0;
            mPosition       = position;
            mSamplesWritten = 0;
            mSamplesPlayed  = 0;

            result = stream->flush();
        }

        if ( !fromasync ) {
            for ( count = 0; count < mNumRealChannels; count++ ) {
                mRealChannel[count]->setPaused( paused );
            }

            FMOD_OS_CriticalSection_Leave( mSystem->mStreamUpdateCrit );
        }
    } else if ( stream->mSubSoundList && stream->mSubSoundShared &&
                stream->mSubSoundIndex != stream->mSubSoundShared->mSubSoundIndex ) {
        stream->mSubSoundShared->updateSubSound( stream->mSubSoundIndex, true );
    }

    return result;
} // 0x8045DB74

/*
====================
ChannelStream::getPosition

The channel's own position for the time units it tracks, summed over the sentence's subsounds for the
sentence units; any other unit is the stream's.
====================
*/
FMOD_RESULT ChannelStream::getPosition( unsigned int *position, unsigned int postype ) {
    Stream *stream;
    bool    getsubsoundtime = false;

    if ( !position ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    stream = static_cast< Stream * >( mSound );
    if ( !stream ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( postype == FMOD_TIMEUNIT_SENTENCE_MS ) {
        postype         = FMOD_TIMEUNIT_MS;
        getsubsoundtime = true;
    } else if ( postype == FMOD_TIMEUNIT_SENTENCE_PCM ) {
        postype         = FMOD_TIMEUNIT_PCM;
        getsubsoundtime = true;
    } else if ( postype == FMOD_TIMEUNIT_SENTENCE_PCMBYTES ) {
        postype         = FMOD_TIMEUNIT_PCMBYTES;
        getsubsoundtime = true;
    } else if ( postype == FMOD_TIMEUNIT_SENTENCE_SOUND || postype == FMOD_TIMEUNIT_SENTENCE_SUBSOUND ) {
        getsubsoundtime = true;
    }

    if ( getsubsoundtime && !stream->mSubSoundList ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( postype == FMOD_TIMEUNIT_MS || postype == FMOD_TIMEUNIT_PCM || postype == FMOD_TIMEUNIT_PCMBYTES ||
         postype == FMOD_TIMEUNIT_SENTENCE_SOUND || postype == FMOD_TIMEUNIT_SENTENCE_SUBSOUND ) {
        unsigned int pos;
        int          currentsubsoundid;
        int          currentsentenceid;

        pos               = mPosition;
        currentsentenceid = 0;

        if ( getsubsoundtime ) {
            for ( currentsubsoundid = 0; currentsubsoundid < mSound->mSubSoundListNum; currentsubsoundid++ ) {
                SoundI      *sound;
                unsigned int lengthpcm = 0;

                sound = mSound->mSubSound[mSound->mSubSoundList[currentsubsoundid].mIndex];
                if ( sound ) {
                    if ( mSound->mSubSoundShared ) {
                        FMOD_CODEC_WAVEFORMAT waveformat;
                        FMOD_RESULT           result;

                        result = stream->mCodec->mDescription.getwaveformat(
                            stream->mCodec, stream->mSubSoundList[currentsubsoundid].mIndex, &waveformat );
                        if ( result != FMOD_OK ) {
                            return result;
                        }

                        lengthpcm = waveformat.lengthpcm;
                    } else {
                        lengthpcm = sound->mLength;
                    }
                }

                if ( pos < lengthpcm ) {
                    break;
                }

                pos -= lengthpcm;
                currentsentenceid++;
            }
        }

        if ( postype == FMOD_TIMEUNIT_SENTENCE_SOUND ) {
            *position = currentsentenceid;
        } else if ( postype == FMOD_TIMEUNIT_SENTENCE_SUBSOUND ) {
            *position = mSound->mSubSoundList[currentsentenceid].mIndex;
        } else if ( postype == FMOD_TIMEUNIT_PCM ) {
            *position = pos;
        } else if ( postype == FMOD_TIMEUNIT_PCMBYTES ) {
            SoundI::getBytesFromSamples( pos, position, mSound->mChannels, mSound->mFormat );
        } else if ( postype == FMOD_TIMEUNIT_MS ) {
            *position = (unsigned int)( (float)pos / mSound->mDefaultFrequency * 1000.0f );
        }
    } else {
        return stream->getPosition( position, postype );
    }

    return FMOD_OK;
} // 0x8045DF94

/*
====================
ChannelStream::setLoopPoints

Sets the loop on the channel and the stream. A failure of the channel's own check is not reported.
====================
*/
FMOD_RESULT ChannelStream::setLoopPoints( unsigned int loopstart, unsigned int looplength ) {
    FMOD_RESULT result;

    result = ChannelReal::setLoopPoints( loopstart, looplength );
    if ( result != FMOD_OK ) {
        return FMOD_OK;
    }

    mSound->setLoopPoints( loopstart, FMOD_TIMEUNIT_PCM, loopstart + looplength - 1, FMOD_TIMEUNIT_PCM );

    return FMOD_OK;
} // 0x8045E374

/*
====================
ChannelStream::setLoopCount

Sets the loop count on the channel and the stream. A failure of the channel's own check is not reported.
====================
*/
FMOD_RESULT ChannelStream::setLoopCount( int loopcount ) {
    FMOD_RESULT result;

    result = ChannelReal::setLoopCount( loopcount );
    if ( result != FMOD_OK ) {
        return FMOD_OK;
    }

    mSound->setLoopCount( loopcount );

    return FMOD_OK;
} // 0x8045E3F4

/*
====================
ChannelStream::set3DAttributes
====================
*/
FMOD_RESULT ChannelStream::set3DAttributes() {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->set3DAttributes();
    }

    return result;
} // 0x8045E458

/*
====================
ChannelStream::setLowPassGain
====================
*/
FMOD_RESULT ChannelStream::setLowPassGain( float gain ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setLowPassGain( gain );
    }

    return result;
} // 0x8045E4C8

/*
====================
ChannelStream::set3DMinMaxDistance
====================
*/
FMOD_RESULT ChannelStream::set3DMinMaxDistance() {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->set3DMinMaxDistance();
    }

    return result;
} // 0x8045E548

/*
====================
ChannelStream::set3DOcclusion
====================
*/
FMOD_RESULT ChannelStream::set3DOcclusion( float directocclusion, float reverbocclusion ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->set3DOcclusion( directocclusion, reverbocclusion );
    }

    return result;
} // 0x8045E5B8

/*
====================
ChannelStream::setReverbProperties
====================
*/
FMOD_RESULT ChannelStream::setReverbProperties( const FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        result = mRealChannel[count]->setReverbProperties( prop );
    }

    return result;
} // 0x8045E648

/*
====================
ChannelStream::getReverbProperties

Reads the first real channel's properties.
====================
*/
FMOD_RESULT ChannelStream::getReverbProperties( FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels && count < 1; count++ ) {
        result = mRealChannel[count]->getReverbProperties( prop );
    }

    return result;
} // 0x8045E6C8

/*
====================
ChannelStream::isPlaying
====================
*/
FMOD_RESULT ChannelStream::isPlaying( bool *isplaying, bool includethreadlatency ) {
    *isplaying = !mFinished;

    return FMOD_OK;
} // 0x8045E750

/*
====================
ChannelStream::getSpectrum
====================
*/
FMOD_RESULT ChannelStream::getSpectrum( float *spectrumarray, int numvalues, int channeloffset,
                                        FMOD_DSP_FFT_WINDOW windowtype ) {
    return mRealChannel[0]->getSpectrum( spectrumarray, numvalues, channeloffset, windowtype );
} // 0x8045E768

/*
====================
ChannelStream::getWaveData
====================
*/
FMOD_RESULT ChannelStream::getWaveData( float *wavearray, int numvalues, int channeloffset ) {
    return mRealChannel[0]->getWaveData( wavearray, numvalues, channeloffset );
} // 0x8045E77C

/*
====================
ChannelStream::getDSPHead
====================
*/
FMOD_RESULT ChannelStream::getDSPHead( DSPI **dsp ) {
    return mRealChannel[0]->getDSPHead( dsp );
} // 0x8045E790

/*
====================
ChannelStream::setLowPassFilter

Returns the first failure of the real channels.
====================
*/
FMOD_RESULT ChannelStream::setLowPassFilter( int cutoff ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        FMOD_RESULT result2;

        result2 = mRealChannel[count]->setLowPassFilter( cutoff );
        if ( result == FMOD_OK ) {
            result = result2;
        }
    }

    return result;
} // 0x8045E7A4

/*
====================
ChannelStream::getLowPassFilter
====================
*/
FMOD_RESULT ChannelStream::getLowPassFilter( int *cutoff ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        FMOD_RESULT result2;

        result2 = mRealChannel[count]->getLowPassFilter( cutoff );
        if ( result == FMOD_OK ) {
            result = result2;
        }
    }

    return result;
} // 0x8045E81C

/*
====================
ChannelStream::setBiquadFilter
====================
*/
FMOD_RESULT ChannelStream::setBiquadFilter( bool active, unsigned short b0, unsigned short b1, unsigned short b2,
                                            unsigned short a1, unsigned short a2 ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        FMOD_RESULT result2;

        result2 = mRealChannel[count]->setBiquadFilter( active, b0, b1, b2, a1, a2 );
        if ( result == FMOD_OK ) {
            result = result2;
        }
    }

    return result;
} // 0x8045E894

/*
====================
ChannelStream::getBiquadFilter
====================
*/
FMOD_RESULT ChannelStream::getBiquadFilter( bool *active, unsigned short *b0, unsigned short *b1,
                                            unsigned short *b2, unsigned short *a1, unsigned short *a2 ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        FMOD_RESULT result2;

        result2 = mRealChannel[count]->getBiquadFilter( active, b0, b1, b2, a1, a2 );
        if ( result == FMOD_OK ) {
            result = result2;
        }
    }

    return result;
} // 0x8045E934

/*
====================
ChannelStream::setControllerSpeaker

Sets the controller speaker on one subchannel, or on all of them when subchannel is negative.
====================
*/
FMOD_RESULT ChannelStream::setControllerSpeaker( unsigned int controllerspeaker, int subchannel ) {
    FMOD_RESULT result = FMOD_OK;
    int         count;

    for ( count = 0; count < mNumRealChannels; count++ ) {
        FMOD_RESULT result2;

        if ( subchannel == count || subchannel < 0 ) {
            result2 = mRealChannel[count]->setControllerSpeaker( controllerspeaker, -1 );
            if ( result == FMOD_OK ) {
                result = result2;
            }
        }
    }

    return result;
} // 0x8045E9D4

/*
====================
ChannelStream::getControllerSpeaker
====================
*/
FMOD_RESULT ChannelStream::getControllerSpeaker( unsigned int *speaker ) {
    *speaker = mControllerSpeaker;

    return FMOD_OK;
} // 0x8045EA64

} // namespace FMOD
