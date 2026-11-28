// Unit name and boundary: Gormiti link map (fmodex.a fmod_channel_software.obj) and DWARF
/*
 * fmod_channel_software.cpp: FMOD::ChannelSoftware, the real channel of a software-mixed voice.
 */

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_channel_software.h>
#include <libs/FMOD/src/fmod_channelgroupi.h>
#include <libs/FMOD/src/fmod_channeli.h>
#include <libs/FMOD/src/fmod_codec_fsb.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_dsp_codec.h>
#include <libs/FMOD/src/fmod_dsp_codecpool.h>
#include <libs/FMOD/src/fmod_dsp_connectioni.h>
#include <libs/FMOD/src/fmod_dsp_resampler.h>
#include <libs/FMOD/src/fmod_dsp_wavetable.h>
#include <libs/FMOD/src/fmod_dspi.h>
#include <libs/FMOD/src/fmod_reverbi.h>
#include <libs/FMOD/src/fmod_sample_software.h>
#include <libs/FMOD/src/fmod_soundgroupi.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <libs/FMOD/src/fmod_string.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <libs/FMOD/src/fmod_types.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

namespace FMOD {

inline FMOD_RESULT ChannelSoftware::connectReverb( DSPI *dsp ) {
    FMOD_RESULT result;
    int instance;

    mDSPReverb = dsp;
    if ( !mDSPReverb ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
        if ( mSystem->mReverbGlobal.mInstance[instance].mDSP ) {
            DSPConnectionI *connection;
            CHECK_RESULT( mSystem->mReverbGlobal.mInstance[instance].mDSP->addInputQueued( dsp, false, NULL, &connection ) );
            mSystem->mReverbGlobal.setChanProperties( instance, mParent->mIndex, NULL, connection );
            mSystem->mReverbGlobal.setPresenceGain( instance, mParent->mIndex, 1.0f );
        }
    }

    return FMOD_OK;
}

// 0x80459494
ChannelSoftware::ChannelSoftware() {
    mDSPWaveTable  = NULL;
    mDSPHead       = NULL;
    mDSPResampler  = NULL;
    mDSPCodec      = NULL;
    mDSPLowPass    = NULL;
    mDSP           = NULL;
    mDSPConnection = NULL;
    mDSPReverb     = NULL;
}

// 0x8045951C
FMOD_RESULT ChannelSoftware::init( int index, SystemI *system, Output *output, DSPI *dspmixtarget ) {
    FMOD_RESULT result;
    FMOD_DSP_DESCRIPTION_EX descriptionex;

    ChannelReal::init( index, system, output, dspmixtarget );

    memset( &descriptionex, 0, sizeof( FMOD_DSP_DESCRIPTION_EX ) );
    FMOD_strcpy( descriptionex.name, "FMOD Channel DSPHead Unit" );
    descriptionex.version   = 0x00010100;
    descriptionex.mCategory = FMOD_DSP_CATEGORY_FILTER;
    descriptionex.mFormat   = FMOD_SOUND_FORMAT_PCMFLOAT;

    mDSPHead = &mDSPHeadMemory;
    CHECK_RESULT( mSystem->createDSP( &descriptionex, &mDSPHead, false ) );

    if ( ( mSystem->mFlags & FMOD_INIT_SOFTWARE_OCCLUSION ) ||
         ( mSystem->mFlags & FMOD_INIT_SOFTWARE_HRTF ) ) {
        CHECK_RESULT( mSystem->createDSPByType( FMOD_DSP_TYPE_LOWPASS_SIMPLE, &mDSPLowPass ) );
    }

    memset( &descriptionex, 0, sizeof( FMOD_DSP_DESCRIPTION_EX ) );
    FMOD_strcpy( descriptionex.name, "FMOD WaveTable Unit" );
    descriptionex.version       = 0x00010100;
    descriptionex.channels      = dspmixtarget->mDescription.channels;
    descriptionex.read          = NULL;
    descriptionex.setparameter  = DSPWaveTable::setParameterCallback;
    descriptionex.getparameter  = DSPWaveTable::getParameterCallback;
    descriptionex.setposition   = DSPWaveTable::setPositionCallback;
    descriptionex.reset         = DSPWaveTable::resetCallback;
    descriptionex.mCategory     = FMOD_DSP_CATEGORY_WAVETABLE;
    descriptionex.mFormat       = dspmixtarget->mDescription.mFormat;
    descriptionex.mDSPSoundCard = dspmixtarget;

    mDSPWaveTable = &mDSPWaveTableMemory;
    CHECK_RESULT( mSystem->createDSP( &descriptionex, (DSPI **)&mDSPWaveTable, false ) );

    mDSPWaveTable->setFinished( true, true );
    CHECK_RESULT( mDSPWaveTable->setUserData( this ) );
    CHECK_RESULT( mDSPWaveTable->setTargetFrequency( (int)dspmixtarget->mDefaultFrequency ) );

    mMinFrequency = -mMaxFrequency;

    return FMOD_OK;
}

// 0x80459710
FMOD_RESULT ChannelSoftware::close() {
    FMOD_RESULT result;

    if ( mDSPWaveTable ) {
        mDSPWaveTable->mDSPSoundCard = NULL;
    }
    if ( mDSPResampler ) {
        mDSPResampler->mDSPSoundCard = NULL;
    }

    CHECK_RESULT( ChannelReal::close() );

    if ( mDSPWaveTable ) {
        mDSPWaveTable->release( false );
        mDSPWaveTable = NULL;
    }
    if ( mDSPHead ) {
        mDSPHead->release( false );
        mDSPHead = NULL;
    }
    if ( mDSPResampler ) {
        mDSPResampler->release( true );
        mDSPResampler = NULL;
    }
    if ( mDSPLowPass ) {
        mDSPLowPass->release( true );
        mDSPLowPass = NULL;
    }

    mDSPCodec = NULL;

    return FMOD_OK;
}

// Sets up a DSPCodec (from the codec pool) to decode the channel's sample: its codec takes the sample's
// wave format and reads the sample's memory through the DSP's memory file.
// The locals follow Gormiti's DWARF (result, dspcodec, codec, sample, and fsb in the FSB block; the Final
// keeps dspcodec and fsb in no register). The FSB block's other lines (334 to 371) emit no code here.
// Open: soundcodec, the sample's codec (or its parent's), is not in the DWARF; retail holds the value in r27
// with no variable recorded, and the original's spelling of it is unknown.
// 0x80459820
FMOD_RESULT ChannelSoftware::setupDSPCodec( DSPI *dsp ) {
    FMOD_RESULT result;
    DSPCodec *dspcodec;
    Codec *codec;
    SampleSoftware *sample;
    Codec *soundcodec;

    sample = (SampleSoftware *)mSound;
    if ( sample->mSubSoundList ) {
        sample = (SampleSoftware *)sample->mSubSound[sample->mSubSoundList[mSubSoundListCurrent].mIndex];
    }

    soundcodec = sample->mCodec;
    dspcodec   = (DSPCodec *)dsp;
    codec      = dspcodec->mCodec;
    soundcodec = soundcodec ? soundcodec : sample->mSubSoundParent->mCodec;
    if ( !soundcodec ) {
        return FMOD_ERR_INTERNAL;
    }

    codec->mPCMBufferLength      = soundcodec->mPCMBufferLength;
    codec->mPCMBufferLengthBytes = dsp->mDescription.channels * ( soundcodec->mPCMBufferLength * 2 );

    if ( !codec->waveformat ) {
        return FMOD_ERR_INTERNAL;
    }

    soundcodec->mDescription.getwaveformat( static_cast<FMOD_CODEC_STATE *>( soundcodec ),
                                            sample->mSubSoundIndex, codec->waveformat );
    codec->mFlags = soundcodec->mFlags;

    dspcodec->mNoDMA->mNewPosition = -1;
    dspcodec->mCodec->mFile = &dspcodec->mMemoryFile;
    dspcodec->mMemoryFile.init( sample->mLengthBytes, 0 );
    dspcodec->mMemoryFile.mPosition = 0;
    dspcodec->mMemoryFile.mMem      = sample->mBuffer;

    if ( sample->mType == FMOD_SOUND_TYPE_FSB ) {
        CodecFSB *fsb = (CodecFSB *)soundcodec;
        fsb->mDescription.getwaveformat( static_cast<FMOD_CODEC_STATE *>( fsb ), sample->mSubSoundIndex,
                                         codec->waveformat );
    }

    if ( sample->mFormat == FMOD_SOUND_FORMAT_PCM16 ) {
        dspcodec->mWaveFormat.blockalign = dspcodec->mWaveFormat.channels * 2;
        dspcodec->mWaveFormat.lengthbytes =
            dspcodec->mWaveFormat.lengthpcm * dspcodec->mWaveFormat.blockalign;
    }

    dsp->mDescription.channels = sample->mChannels;

    CHECK_RESULT( dsp->setTargetFrequency( (int)mParent->mChannelGroup->mDSPMixTarget->mDefaultFrequency ) );

    mMinFrequency = 0.0f;

    mDSPCodec = dspcodec;
    mDSPCodec->mLength           = mSound->mLength;
    mDSPCodec->mDefaultFrequency = sample->mDefaultFrequency;
    mDSPCodec->mLoopCount        = mLoopCount;
    mDSPCodec->mPosition         = 0;
    ((DSPResampler *)mDSPCodec)->mPosition.mHi = 0;
    ((DSPResampler *)mDSPCodec)->mPosition.mLo = 0;
    mDSPCodec->mNoDMA->mLoopStart    = mLoopStart;
    mDSPCodec->mNoDMA->mLoopLength   = mLoopLength;
    mDSPCodec->mNoDMA->mMode         = mMode;
    mDSPCodec->mNoDMA->mDSPClockStart.mHi = 0;
    mDSPCodec->mNoDMA->mDSPClockStart.mLo = 0;
    mDSPCodec->mNoDMA->mDSPClockEnd.mHi   = 0;
    mDSPCodec->mNoDMA->mDSPClockEnd.mLo   = 0;
    mDSPCodec->mNoDMA->mDSPClockPause.mHi = 0;
    mDSPCodec->mNoDMA->mDSPClockPause.mLo = 0;
    mDSPCodec->mNoDMA->mNewLoopCount      = -2;

    if ( mSound->mSubSoundList ) {
        CHECK_RESULT( mDSPCodec->setUserData( mSound ) );
        mDSPCodec->mSubSoundListCurrent = 0;
        mDSPCodec->mSubSoundListNum     = mSound->mSubSoundListNum;
    }

    return FMOD_OK;
}

// 0x80459ADC
FMOD_RESULT ChannelSoftware::alloc() {
    FMOD_RESULT result;

    CHECK_RESULT( ChannelRealManual3D::alloc() );

    if ( !( mMode & FMOD_CREATECOMPRESSEDSAMPLE ) ) {
        DSPWaveTable *dspwave = mDSPWaveTable;
        if ( !dspwave ) {
            return FMOD_ERR_INTERNAL;
        }

        mDSPCodec = NULL;

        CHECK_RESULT( mDSPHead->disconnectFrom( NULL, NULL ) );
        if ( mDSPLowPass ) {
            CHECK_RESULT( mDSPLowPass->disconnectFrom( NULL, NULL ) );
        }
        CHECK_RESULT( mDSPWaveTable->disconnectFrom( NULL, NULL ) );

        if ( mDSPLowPass ) {
            CHECK_RESULT( mParent->mChannelGroup->mDSPMixTarget->addInputQueued( mDSPHead, false, NULL, &mDSPConnection ) );
            CHECK_RESULT( mDSPHead->addInputQueued( mDSPLowPass, false, NULL, NULL ) );
            CHECK_RESULT( mDSPLowPass->addInputQueued( mDSPWaveTable, false, NULL, NULL ) );
        } else {
            CHECK_RESULT( mParent->mChannelGroup->mDSPMixTarget->addInputQueued( mDSPHead, false, NULL, &mDSPConnection ) );
            CHECK_RESULT( mDSPHead->addInputQueued( mDSPWaveTable, false, NULL, NULL ) );
        }

        if ( !( mFlags & CHANNELREAL_FLAG_0x800 ) ) {
            CHECK_RESULT( connectReverb( mDSPWaveTable ) );
        }

        CHECK_RESULT( setLoopPoints( mSound->mLoopStart, mSound->mLoopLength ) );

        mMinFrequency = -mMaxFrequency;

        dspwave->mSpeed.mHi         = 0;
        dspwave->mSpeed.mLo         = 0;
        dspwave->mPosition.mHi      = 0;
        dspwave->mPosition.mLo      = 0;
        dspwave->mDSPClockStart.mHi = 0;
        dspwave->mDSPClockStart.mLo = 0;
        dspwave->mDSPClockEnd.mHi   = 0;
        dspwave->mDSPClockEnd.mLo   = 0;
        dspwave->mDSPClockPause.mHi = 0;
        dspwave->mDSPClockPause.mLo = 0;
        dspwave->mChannel           = this;
        dspwave->mSound             = mSound;
        dspwave->mDirection         = DSPWAVETABLE_SPEEDDIR_FORWARDS;

        mDSPHead->mFlags &= ~DSPI_FLAG_ACTIVE;
        if ( mDSPLowPass ) {
            mDSPLowPass->mFlags &= ~DSPI_FLAG_ACTIVE;
        }
        mDSPWaveTable->setFinished( false, false );
        mDSPWaveTable->mFlags &= ~DSPI_FLAG_ACTIVE;
    } else {
        DSPCodec *dsp;

        CHECK_RESULT( mDSPHead->disconnectFrom( NULL, NULL ) );
        if ( mDSPLowPass ) {
            CHECK_RESULT( mDSPLowPass->disconnectFrom( NULL, NULL ) );
        }
        if ( mDSPWaveTable ) {
            CHECK_RESULT( mDSPWaveTable->disconnectFrom( NULL, NULL ) );
        }

        CHECK_RESULT( mSystem->allocateDSPCodec( mSound->mFormat, &dsp ) );
        CHECK_RESULT( setupDSPCodec( dsp ) );

        mDSPHead->mFlags &= ~DSPI_FLAG_ACTIVE;
        dsp->setFinished( false, false );
        dsp->mFlags &= ~DSPI_FLAG_ACTIVE;

        if ( mDSPLowPass ) {
            CHECK_RESULT( mParent->mChannelGroup->mDSPMixTarget->addInputQueued( mDSPHead, false, NULL, &mDSPConnection ) );
            CHECK_RESULT( mDSPHead->addInputQueued( mDSPLowPass, false, NULL, NULL ) );
            CHECK_RESULT( mDSPLowPass->addInputQueued( dsp, false, NULL, NULL ) );
        } else {
            CHECK_RESULT( mParent->mChannelGroup->mDSPMixTarget->addInputQueued( mDSPHead, false, NULL, &mDSPConnection ) );
            CHECK_RESULT( mDSPHead->addInputQueued( dsp, false, NULL, NULL ) );
        }

        if ( !( mFlags & CHANNELREAL_FLAG_0x800 ) ) {
            CHECK_RESULT( connectReverb( dsp ) );
        }
    }

    return FMOD_OK;
}

// 0x8045A060
FMOD_RESULT ChannelSoftware::alloc( DSPI *dsp ) {
    FMOD_RESULT result;

    CHECK_RESULT( ChannelReal::alloc() );

    mDSPCodec = NULL;

    {
        FMOD_DSP_DESCRIPTION_EX descriptionex;

        memset( &descriptionex, 0, sizeof( FMOD_DSP_DESCRIPTION_EX ) );
        FMOD_strcpy( descriptionex.name, "FMOD Resampler Unit" );
        descriptionex.version   = 0x00010100;
        descriptionex.channels  = 0;
        descriptionex.mCategory = FMOD_DSP_CATEGORY_RESAMPLER;

        CHECK_RESULT( mSystem->createDSP( &descriptionex, (DSPI **)&mDSPResampler, true ) );
        CHECK_RESULT( mDSPResampler->setUserData( this ) );
        CHECK_RESULT( mDSPResampler->setTargetFrequency( (int)mParent->mChannelGroup->mDSPMixTarget->mDefaultFrequency ) );
    }

    mMinFrequency = 0.0f;

    CHECK_RESULT( mDSPHead->disconnectFrom( NULL, NULL ) );
    if ( mDSPLowPass ) {
        CHECK_RESULT( mDSPLowPass->disconnectFrom( NULL, NULL ) );
    }
    if ( mDSPWaveTable ) {
        CHECK_RESULT( mDSPWaveTable->disconnectFrom( NULL, NULL ) );
    }

    CHECK_RESULT( mDSPHead->addInputQueued( mDSPResampler, false, NULL, NULL ) );
    CHECK_RESULT( mDSPResampler->addInputQueued( dsp, false, NULL, NULL ) );
    CHECK_RESULT( mParent->mChannelGroup->mDSPMixTarget->addInputQueued( mDSPHead, false, NULL, &mDSPConnection ) );

    CHECK_RESULT( connectReverb( mDSPResampler ) );

    {
        DSPResampler *resampler = mDSPResampler;

        resampler->mLength               = mLength;
        resampler->mLoopCount            = mLoopCount;
        resampler->mNoDMA->mLoopStart    = mLoopStart;
        resampler->mNoDMA->mLoopLength   = mLoopLength;
        resampler->mNoDMA->mMode         = mMode;
        resampler->mNoDMA->mDSPClockStart.mHi = 0;
        resampler->mNoDMA->mDSPClockStart.mLo = 0;
        resampler->mNoDMA->mDSPClockEnd.mHi   = 0;
        resampler->mNoDMA->mDSPClockEnd.mLo   = 0;
        resampler->mNoDMA->mDSPClockPause.mHi = 0;
        resampler->mNoDMA->mDSPClockPause.mLo = 0;
        resampler->mNoDMA->mNewLoopCount      = -2;

        if ( mDSPWaveTable ) {
            DSPWaveTable *dspwave = mDSPWaveTable;
            dspwave->mSound = NULL;
        }
    }

    mDSPHead->mFlags &= ~DSPI_FLAG_ACTIVE;
    mDSPResampler->setFinished( false, false );
    mDSPResampler->mFlags &= ~DSPI_FLAG_ACTIVE;
    dsp->mFlags &= ~DSPI_FLAG_ACTIVE;

    return FMOD_OK;
}

// 0x8045A3CC
FMOD_RESULT ChannelSoftware::start() {
    if ( !( mFlags & CHANNELREAL_FLAG_PAUSED ) ) {
        mDSPHead->mFlags |= DSPI_FLAG_ACTIVE;
        if ( mSound && mDSPWaveTable ) {
            mDSPWaveTable->mFlags |= DSPI_FLAG_ACTIVE;
        }
        if ( mDSPResampler ) {
            mDSPResampler->mFlags |= DSPI_FLAG_ACTIVE;
        }
        if ( mDSPLowPass ) {
            mDSPLowPass->mFlags |= DSPI_FLAG_ACTIVE;
        }
        if ( mDSPCodec ) {
            mDSPCodec->mFlags |= DSPI_FLAG_ACTIVE;
        }
        if ( mDSP ) {
            mDSP->mFlags |= DSPI_FLAG_ACTIVE;
        }
    }

    return FMOD_OK;
}

// 0x8045A474
FMOD_RESULT ChannelSoftware::stop() {
    FMOD_RESULT result;
    int count;

    if ( mDSPHead ) {
        mDSPHead->mFlags &= ~DSPI_FLAG_ACTIVE;
        mDSPHead->disconnectAll( false, true );
        mDSPHead->stopBuffering();
    }

    if ( mDSPCodec ) {
        mDSPCodec->setFinished( true, false );
        mDSPCodec->mFlags &= ~DSPI_FLAG_ACTIVE;
        mDSPCodec->disconnectAll( false, true );
        mDSPCodec->mPool->mAllocated[mDSPCodec->mPoolIndex] = false;
        mDSPCodec = NULL;
    }

    if ( mParent && !( mParent->mFlags & CHANNELI_FLAG_0x800 ) && mDSPReverb ) {
        int instance;
        for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
            if ( mSystem->mReverbGlobal.mInstance[instance].mDSP ) {
                DSPConnectionI *connection = NULL;
                mSystem->mReverbGlobal.getChanProperties( instance, mParent->mIndex, NULL, &connection );
                mSystem->mReverbGlobal.mInstance[instance].mDSP->disconnectFrom( mDSPReverb, connection );
            }
            mSystem->mReverbGlobal.resetConnectionPointer( instance, mParent->mIndex );
        }
        mDSPReverb = NULL;
    }

    if ( mDSPResampler ) {
        mDSPResampler->setFinished( true, false );
        mDSPResampler->mFlags &= ~DSPI_FLAG_ACTIVE;
        mDSPResampler->release( true );
        mDSPResampler = NULL;
    }

    if ( mDSPWaveTable ) {
        mDSPWaveTable->reset();
        mDSPWaveTable->setFinished( true, false );
        mDSPWaveTable->mFlags &= ~DSPI_FLAG_ACTIVE;
        mDSPWaveTable->disconnectAll( false, true );
    }

    if ( mDSP ) {
        DSPI *prev;
        int numoutputs;

        CHECK_RESULT( mDSP->getNumOutputs( &numoutputs, true ) );
        for ( count = 0; count < numoutputs; count++ ) {
            if ( mDSP->getOutput( count, &prev, NULL, true ) == FMOD_OK ) {
                CHECK_RESULT( prev->disconnectFrom( mDSP, NULL ) );
            }
        }
    }

    ChannelReal::stop();

    return FMOD_OK;
}

// 0x8045A718
FMOD_RESULT ChannelSoftware::setPaused( bool paused ) {
    FMOD_RESULT result;

    mDSPHead->setActive( !paused );
    if ( mSound && mDSPWaveTable ) {
        mDSPWaveTable->setActive( !paused );
    }
    if ( mDSPResampler ) {
        mDSPResampler->setActive( !paused );
    }
    if ( mDSPLowPass ) {
        mDSPLowPass->setActive( !paused );
    }
    if ( mDSPCodec ) {
        mDSPCodec->setActive( !paused );
    }
    if ( mDSP ) {
        mDSP->setActive( !paused );
    }

    return ChannelReal::setPaused( paused );
}

// 0x8045A844
FMOD_RESULT ChannelSoftware::getPaused( bool *paused ) {
    FMOD_RESULT result;
    bool active;

    result = mDSPHead->getActive( &active );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( !active ) {
        *paused = true;
        return FMOD_OK;
    }
    if ( mSound && mDSPWaveTable ) {
        mDSPWaveTable->getActive( &active );
        if ( !active ) {
            *paused = true;
            return FMOD_OK;
        }
    }
    if ( mDSPResampler ) {
        mDSPResampler->getActive( &active );
        if ( !active ) {
            *paused = true;
            return FMOD_OK;
        }
    }
    if ( mDSPCodec ) {
        mDSPCodec->getActive( &active );
        if ( !active ) {
            *paused = true;
            return FMOD_OK;
        }
    }
    if ( mDSP ) {
        mDSP->getActive( &active );
        if ( !active ) {
            *paused = true;
            return FMOD_OK;
        }
    }

    return ChannelReal::getPaused( paused );
}

// 0x8045A91C
FMOD_RESULT ChannelSoftware::setReverbProperties( const FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    FMOD_RESULT result;
    DSPConnectionI *connection;
    float lindirect;
    int instance;
    int numinstances;

    if ( !prop ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( prop->ConnectionPoint && mDSPReverb != (DSPI *)prop->ConnectionPoint ) {
        FMOD_RESULT result;
        int instance;
        for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
            if ( mSystem->mReverbGlobal.mInstance[instance].mDSP ) {
                DSPConnectionI *connection = NULL;
                mSystem->mReverbGlobal.getChanProperties( instance, mParent->mIndex, NULL, &connection );
                CHECK_RESULT( mSystem->mReverbGlobal.mInstance[instance].mDSP->disconnectFrom( mDSPReverb, connection ) );
            }
        }

        CHECK_RESULT( connectReverb( (DSPI *)prop->ConnectionPoint ) );
    }

    lindirect = (float)pow( 10.0, (double)( prop->Direct / 2000.0f ) );
    if ( lindirect != mParent->mReverbDryVolume ) {
        mParent->mReverbDryVolume = lindirect;
        updateDirectMix( mParent->mVolume );
    }

    numinstances = 0;
    for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
        if ( prop->Flags & ( FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance ) ) {
            numinstances++;
        }
    }

    for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
        if ( ( prop->Flags & ( FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance ) ) ||
             ( !numinstances && instance == 0 ) ) {
            result = mSystem->mReverbGlobal.setChanProperties( instance, mParent->mIndex, prop, NULL );
            if ( numinstances <= 1 && result != FMOD_OK ) {
                return result;
            }
            if ( mSystem->mReverbGlobal.mInstance[instance].mDSP ) {
                mSystem->mReverbGlobal.getChanProperties( instance, mParent->mIndex, NULL, &connection );
                if ( !connection ) {
                    if ( !mDSPReverb ) {
                        if ( mDSPCodec ) {
                            mDSPReverb = mDSPCodec;
                        } else if ( mDSPResampler ) {
                            mDSPReverb = mDSPResampler;
                        } else {
                            mDSPReverb = mDSPWaveTable;
                        }
                    }
                    connectReverb( mDSPReverb );
                }
                CHECK_RESULT( updateReverbMix( &mSystem->mReverbGlobal, mParent->mVolume ) );
            }
        } else {
            FMOD_REVERB_CHANNELPROPERTIES cprop;
            mSystem->mReverbGlobal.getChanProperties( instance, mParent->mIndex, &cprop, NULL );
            cprop.Direct = prop->Direct;
            mSystem->mReverbGlobal.setChanProperties( instance, mParent->mIndex, &cprop, NULL );
        }
    }

    return FMOD_OK;
}

// 0x8045AD70
FMOD_RESULT ChannelSoftware::updateDirectMix( float volume ) {
    FMOD_RESULT result;
    float gainlin;
    float transmission;

    gainlin = volume * mParent->mFadeVolume;
    gainlin *= mParent->mReverbDryVolume;
    gainlin *= ( ( 1.0f - mParent->m3DPanLevel ) + mParent->mVolume3D * mParent->m3DPanLevel );
    gainlin *= mParent->mChannelGroup->mRealVolume;
    gainlin *= ( ( 1.0f - mParent->m3DPanLevel ) + mParent->mConeVolume3D * mParent->m3DPanLevel );

    if ( mSound && mSound->mSoundGroup ) {
        gainlin *= mSound->mSoundGroup->mVolume;
    }

    transmission = mParent->mChannelGroup->mRealDirectOcclusionVolume
                 * ( ( 1.0f - mParent->mDirectOcclusion ) * ( 1.0f - mParent->mUserDirectOcclusion ) );

    if ( mDSPLowPass ) {
        float hrtf_cutoff = 22050.0f;

        transmission *= mParent->mLowPassGain;
        if ( mSystem->mFlags & FMOD_INIT_SOFTWARE_HRTF ) {
            float hrtf_min_angle = mSystem->mAdvancedSettings.HRTFMinAngle * 0.5f;
            float hrtf_max_angle = mSystem->mAdvancedSettings.HRTFMaxAngle * 0.5f;
            float abs_angle      = ( mAngleToListener <= 180.0f ) ? mAngleToListener : ( 360.0f - mAngleToListener );

            if ( abs_angle <= hrtf_min_angle ) {
                hrtf_cutoff = 22050.0f;
            } else if ( abs_angle >= hrtf_max_angle ) {
                hrtf_cutoff = mSystem->mAdvancedSettings.HRTFFreq;
            } else {
                float filter_strength = ( abs_angle - hrtf_min_angle ) / ( hrtf_max_angle - hrtf_min_angle );
                float range = 22050.0f - mSystem->mAdvancedSettings.HRTFFreq;
                hrtf_cutoff = mSystem->mAdvancedSettings.HRTFFreq + range * ( 1.0f - filter_strength );
            }
        }
        hrtf_cutoff = ( 22050.0f * ( 1.0f - mParent->m3DPanLevel ) ) + ( hrtf_cutoff * mParent->m3DPanLevel );

        if ( transmission < 1.0f || hrtf_cutoff < 22050.0f ) {
            float cutoff = 22050.0f * transmission * transmission;
            mDSPLowPass->mFlags &= ~DSPI_FLAG_BYPASS;
            if ( hrtf_cutoff < cutoff ) {
                cutoff = hrtf_cutoff;
            }
            mDSPLowPass->setParameter( 0, cutoff );
        } else {
            mDSPLowPass->mFlags |= DSPI_FLAG_BYPASS;
        }
    } else {
        gainlin *= transmission;
    }

    result = mDSPConnection->setMix( gainlin );
    return ( result != FMOD_OK ) ? result : FMOD_OK;
}

// 0x8045AF98
FMOD_RESULT ChannelSoftware::updateReverbMix( ReverbI *reverb, float volume ) {
    int instance;

    if ( !reverb ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
        if ( reverb->mInstance[instance].mDSP ) {
            FMOD_RESULT result;
            FMOD_REVERB_CHANNELPROPERTIES props;
            DSPConnectionI *connection;
            float gainlin = 0.0f;
            float transmission;

            CHECK_RESULT( reverb->getChanProperties( instance, mParent->mIndex, &props, &connection ) );
            if ( !connection ) {
                return FMOD_OK;
            }

            transmission = mParent->mChannelGroup->mRealReverbOcclusionVolume
                         * ( ( 1.0f - mParent->mReverbOcclusion ) * ( 1.0f - mParent->mUserReverbOcclusion ) );

            if ( reverb == &mSystem->mReverbGlobal ) {
                if ( mMode & FMOD_3D ) {
                    gainlin = (float)pow( 10.0, (double)( props.Room / 2000.0f ) );
                    if ( !props.ConnectionPoint ) {
                        gainlin *= transmission;
                        gainlin *= mParent->mFadeVolume;
                        gainlin *= mParent->mVolume3D;
                        gainlin *= mParent->mChannelGroup->mRealVolume;
                        if ( mSound && mSound->mSoundGroup ) {
                            gainlin *= mSound->mSoundGroup->mVolume;
                        }
                        gainlin *= volume;
                    }
                } else {
                    gainlin = (float)pow( 10.0, (double)( props.Room / 2000.0f ) );
                    if ( !props.ConnectionPoint ) {
                        gainlin *= mParent->mChannelGroup->mRealVolume;
                        gainlin *= volume;
                    }
                }
            }

            CHECK_RESULT( connection->setMix( gainlin ) );
        }
    }

    return FMOD_OK;
}

// 0x8045B1D0
FMOD_RESULT ChannelSoftware::getReverbProperties( FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    FMOD_RESULT result;
    int instance;

    if ( !prop ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    instance = ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE0 ) ? 0 :
               ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE1 ) ? 1 :
               ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE2 ) ? 2 :
               ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE3 ) ? 3 : 0;

    CHECK_RESULT( mSystem->mReverbGlobal.getChanProperties( instance, mParent->mIndex, prop, NULL ) );

    return FMOD_OK;
}

// 0x8045B270
FMOD_RESULT ChannelSoftware::setLowPassGain( float gain ) {
    return setVolume( mParent->mVolume );
}

// 0x8045B288
FMOD_RESULT ChannelSoftware::set3DOcclusion( float directocclusion, float reverbocclusion ) {
    FMOD_RESULT result;

    if ( mSubChannelIndex > 0 ) {
        return FMOD_OK;
    }

    mParent->mReverbOcclusion = reverbocclusion;
    mParent->mDirectOcclusion = directocclusion;

    result = updateDirectMix( mParent->mVolume );
    return ( result != FMOD_OK ) ? result : FMOD_OK;
}

// 0x8045B2E8
FMOD_RESULT ChannelSoftware::setVolume( float volume ) {
    FMOD_RESULT result;

    if ( mSubChannelIndex > 0 ) {
        return FMOD_OK;
    }

    CHECK_RESULT( updateDirectMix( volume ) );

    if ( !( mFlags & CHANNELREAL_FLAG_0x800 ) ) {
        CHECK_RESULT( updateReverbMix( &mSystem->mReverbGlobal, volume ) );
    }

    return FMOD_OK;
}

// 0x8045B374
FMOD_RESULT ChannelSoftware::setFrequency( float frequency ) {
    if ( mDSPResampler || mDSPCodec ) {
        DSPResampler *dspresampler = mDSPCodec ? (DSPResampler *)mDSPCodec : mDSPResampler;
        if ( !dspresampler ) {
            return FMOD_ERR_INVALID_PARAM;
        }

        frequency *= ( 1.0f - mParent->m3DPanLevel ) + mParent->mPitch3D * mParent->m3DPanLevel;
        frequency *= mParent->mChannelGroup->mRealPitch;
        if ( frequency > mMaxFrequency ) {
            frequency = mMaxFrequency;
        }
        if ( frequency < mMinFrequency ) {
            frequency = mMinFrequency;
        }

        return dspresampler->setFrequency( frequency );
    } else if ( mDSPWaveTable ) {
        if ( !mDSPWaveTable ) {
            return FMOD_ERR_INTERNAL;
        }

        frequency *= ( 1.0f - mParent->m3DPanLevel ) + mParent->mPitch3D * mParent->m3DPanLevel;
        frequency *= mParent->mChannelGroup->mRealPitch;
        if ( frequency > mMaxFrequency ) {
            frequency = mMaxFrequency;
        }
        if ( frequency < mMinFrequency ) {
            frequency = mMinFrequency;
        }

        return mDSPWaveTable->setFrequency( frequency );
    }

    return FMOD_OK;
}

// 0x8045B478
FMOD_RESULT ChannelSoftware::setPan( float panval, float fbpan ) {
    int numchannels;
    float pan = ( 1.0f + panval ) / 2.0f;
    float l, r;
    unsigned int channelmask = 0;

    if ( mSound ) {
        numchannels = mSound->mChannels;
        channelmask = mSound->mDefaultChannelMask;
    } else if ( mDSP ) {
        numchannels = mDSP->mDescription.channels;
    } else {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ( numchannels == 1 ) {
        l = (float)sqrt( 1.0f - pan );
        r = (float)sqrt( pan );
        return setSpeakerMix( l, r, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f );
    } else {
        if ( pan <= 0.5f ) {
            r = 2.0f * pan;
            l = 1.0f;
        } else {
            l = 2.0f * ( 1.0f - pan );
            r = 1.0f;
        }

        if ( numchannels == 2 && !( channelmask & SOUNDI_CHANNELMASK_ALLMONO ) ) {
            return setSpeakerMix( l, r, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f );
        } else {
            return setSpeakerMix( l, r, 1.0f, 1.0f, l, r, l, r );
        }
    }
}

// 0x8045B5FC
FMOD_RESULT ChannelSoftware::setDSPClockDelay() {
    if ( mDSPWaveTable ) {
        DSPWaveTable *dspwave = mDSPWaveTable;
        dspwave->mDSPClockStart.mHi = mParent->mDSPClockDelay.mHi;
        dspwave->mDSPClockStart.mLo = mParent->mDSPClockDelay.mLo;
        dspwave->mDSPClockEnd.mHi   = mParent->mDSPClockEnd.mHi;
        dspwave->mDSPClockEnd.mLo   = mParent->mDSPClockEnd.mLo;
        dspwave->mDSPClockPause.mHi = mParent->mDSPClockPause.mHi;
        dspwave->mDSPClockPause.mLo = mParent->mDSPClockPause.mLo;
    }

    if ( mDSPCodec || mDSPResampler ) {
        DSPResampler *r = mDSPCodec ? (DSPResampler *)mDSPCodec : mDSPResampler;
        r->mNoDMA->mDSPClockStart.mHi = mParent->mDSPClockDelay.mHi;
        r->mNoDMA->mDSPClockStart.mLo = mParent->mDSPClockDelay.mLo;
        r->mNoDMA->mDSPClockEnd.mHi   = mParent->mDSPClockEnd.mHi;
        r->mNoDMA->mDSPClockEnd.mLo   = mParent->mDSPClockEnd.mLo;
        r->mNoDMA->mDSPClockPause.mHi = mParent->mDSPClockPause.mHi;
        r->mNoDMA->mDSPClockPause.mLo = mParent->mDSPClockPause.mLo;
    }

    return FMOD_OK;
}

// 0x8045B6E0
FMOD_RESULT ChannelSoftware::setSpeakerMix( float frontleft, float frontright, float center, float lfe,
                                            float backleft, float backright, float sideleft, float sideright ) {
    FMOD_RESULT result;
    int numinputlevels;
    float levels[96];
    int numchannels;
    int count;
    int count2;
    FMOD_SPEAKERMAPTYPE speakermap = FMOD_SPEAKERMAPTYPE_DEFAULT;
    int instance;
    FMOD_REVERB_CHANNELPROPERTIES props;

    if ( mSubChannelIndex > 0 ) {
        return FMOD_OK;
    }

    if ( mSound ) {
        unsigned int mask = mSound->mDefaultChannelMask;
        numchannels = mSound->mChannels;
        if ( mask & SOUNDI_CHANNELMASK_ALLMONO ) {
            speakermap = FMOD_SPEAKERMAPTYPE_ALLMONO;
        } else if ( mask & SOUNDI_CHANNELMASK_ALLSTEREO ) {
            speakermap = FMOD_SPEAKERMAPTYPE_ALLSTEREO;
        } else if ( mask & SOUNDI_CHANNELMASK_51_PROTOOLS ) {
            speakermap = FMOD_SPEAKERMAPTYPE_51_PROTOOLS;
        }
    } else if ( mDSP ) {
        numchannels = mDSP->mDescription.channels;
    } else {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ( mSound && ( mSound->mMode & FMOD_3D ) && mSystem->mSpeakerMode == FMOD_SPEAKERMODE_PROLOGIC ) {
        result = DSPI::calculateSpeakerLevels( frontleft, frontright, center, lfe,
                                               backleft, backright, sideleft, sideright,
                                               FMOD_SPEAKERMODE_STEREO, numchannels, speakermap,
                                               levels, &numinputlevels );
    } else {
        result = DSPI::calculateSpeakerLevels( frontleft, frontright, center, lfe,
                                               backleft, backright, sideleft, sideright,
                                               mSystem->mSpeakerMode, numchannels, speakermap,
                                               levels, &numinputlevels );
    }
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( mParent->mFlags & CHANNELI_FLAG_0x80 ) {
        for ( count = 0; count < mSystem->mMaxOutputChannels; count++ ) {
            for ( count2 = 0; count2 < numinputlevels; count2++ ) {
                levels[count * numinputlevels + count2] *= mParent->mInputMix[count2];
            }
        }
    }

    CHECK_RESULT( mDSPConnection->setLevels( levels, numinputlevels ) );

    for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
        if ( mSystem->mReverbGlobal.mInstance[instance].mDSP ) {
            DSPConnectionI *connection;
            mSystem->mReverbGlobal.getChanProperties( instance, mParent->mIndex, &props, &connection );
            if ( connection &&
                 ( connection->mInputUnit == mDSPCodec ||
                   connection->mInputUnit == mDSPWaveTable ||
                   connection->mInputUnit == mDSPResampler ) &&
                 !props.ConnectionPoint ) {
                CHECK_RESULT( connection->setLevels( levels, numinputlevels ) );
            }
        }
    }

    return FMOD_OK;
}

// 0x8045BA3C
FMOD_RESULT ChannelSoftware::setSpeakerLevels( int speaker, float *levels, int numlevels ) {
    FMOD_RESULT result;
    float clevels[6][16];
    int count;
    int instance;
    FMOD_REVERB_CHANNELPROPERTIES props;

    if ( mSubChannelIndex > 0 ) {
        return FMOD_OK;
    }

    CHECK_RESULT( mDSPConnection->getLevels( (float *)clevels, 16 ) );

    for ( count = 0; count < numlevels; count++ ) {
        clevels[speaker][count] = levels[count] * mParent->mInputMix[count];
    }

    CHECK_RESULT( mDSPConnection->setLevels( (float *)clevels, 16 ) );

    for ( instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++ ) {
        if ( mSystem->mReverbGlobal.mInstance[instance].mDSP ) {
            DSPConnectionI *connection;
            mSystem->mReverbGlobal.getChanProperties( instance, mParent->mIndex, &props, &connection );
            if ( connection &&
                 ( connection->mInputUnit == mDSPCodec ||
                   connection->mInputUnit == mDSPWaveTable ||
                   connection->mInputUnit == mDSPResampler ) &&
                 !props.ConnectionPoint ) {
                CHECK_RESULT( connection->setLevels( (float *)clevels, 16 ) );
            }
        }
    }

    return FMOD_OK;
}

// 0x8045BCD0
FMOD_RESULT ChannelSoftware::setPosition( unsigned int position, unsigned int postype ) {
    unsigned int pcm = 0;
    unsigned int endpoint;
    int channels;
    FMOD_SOUND_FORMAT format;
    float frequency;

    if ( mSubChannelIndex > 0 ) {
        return FMOD_OK;
    }

    if ( postype != FMOD_TIMEUNIT_MS && postype != FMOD_TIMEUNIT_PCM && postype != FMOD_TIMEUNIT_PCMBYTES ) {
        return FMOD_ERR_FORMAT;
    }

    if ( mDSPCodec ) {
        channels  = mDSPCodec->mDescription.channels;
        format    = mDSPCodec->mDescription.mFormat;
        frequency = mDSPCodec->mDefaultFrequency;
    } else if ( mSound ) {
        channels  = mSound->mChannels;
        format    = mSound->mFormat;
        frequency = mSound->mDefaultFrequency;
    } else if ( mDSPResampler ) {
        channels  = mDSPResampler->mDescription.channels;
        format    = FMOD_SOUND_FORMAT_PCMFLOAT;
        frequency = mDSPResampler->mDefaultFrequency;
    } else {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ( postype == FMOD_TIMEUNIT_PCM ) {
        pcm = position;
    } else if ( postype == FMOD_TIMEUNIT_PCMBYTES ) {
        SoundI::getSamplesFromBytes( position, &pcm, channels, format );
    } else if ( postype == FMOD_TIMEUNIT_MS ) {
        pcm = (unsigned int)( ( (float)position / 1000.0f ) * frequency );
    }

    if ( mSound ) {
        endpoint = ( mMode & FMOD_LOOP_OFF ) ? ( mSound->mLength - 1 ) : ( mLoopStart + mLoopLength - 1 );
    } else {
        endpoint = (unsigned int)-1;
    }

    if ( pcm > endpoint ) {
        return FMOD_ERR_INVALID_POSITION;
    }

    if ( mDSPCodec ) {
        return mDSPCodec->setPosition( pcm, false );
    }
    if ( mDSP ) {
        return mDSP->setPosition( pcm, true );
    }
    if ( mDSPWaveTable ) {
        return mDSPWaveTable->setPosition( pcm, false );
    }
    if ( mDSPResampler ) {
        return mDSPResampler->setPosition( pcm, true );
    }

    return mDSPHead->setPosition( pcm, true );
}

// 0x8045C014
FMOD_RESULT ChannelSoftware::getPosition( unsigned int *position, unsigned int postype ) {
    int channels;
    FMOD_SOUND_FORMAT format;
    float frequency;
    bool getsubsoundtime = false;
    unsigned int pcmcurrent;
    int subsoundlistcurrent = mSubSoundListCurrent;

    if ( !position ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    postype &= ~FMOD_TIMEUNIT_BUFFERED;

    switch ( postype ) {
        case FMOD_TIMEUNIT_SENTENCE_MS:
            postype         = FMOD_TIMEUNIT_MS;
            getsubsoundtime = true;
            break;
        case FMOD_TIMEUNIT_SENTENCE_PCM:
            postype         = FMOD_TIMEUNIT_PCM;
            getsubsoundtime = true;
            break;
        case FMOD_TIMEUNIT_SENTENCE_PCMBYTES:
            postype         = FMOD_TIMEUNIT_PCMBYTES;
            getsubsoundtime = true;
            break;
        case FMOD_TIMEUNIT_SENTENCE_SOUND:
        case FMOD_TIMEUNIT_SENTENCE_SUBSOUND:
            getsubsoundtime = true;
            break;
        case FMOD_TIMEUNIT_MS:
        case FMOD_TIMEUNIT_PCM:
        case FMOD_TIMEUNIT_PCMBYTES:
            break;
        default:
            return FMOD_ERR_FORMAT;
    }

    if ( getsubsoundtime && !mSound->mSubSoundList ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( mDSPCodec ) {
        DSPResampler *dspcodec = mDSPCodec;
        if ( !dspcodec ) {
            return FMOD_ERR_INVALID_PARAM;
        }
        channels            = dspcodec->mDescription.channels;
        format              = dspcodec->mDescription.mFormat;
        frequency           = mSound->mDefaultFrequency;
        mPosition           = dspcodec->mPosition.mHi;
        subsoundlistcurrent = ((DSPCodec *)dspcodec)->mSubSoundListCurrent;
    } else if ( mSound && mDSPWaveTable ) {
        if ( !mDSPWaveTable ) {
            return FMOD_ERR_INTERNAL;
        }
        channels  = mSound->mChannels;
        format    = mSound->mFormat;
        frequency = mSound->mDefaultFrequency;
        if ( mDSPWaveTable->mNewPosition != 0xFFFFFFFF ) {
            mPosition = mDSPWaveTable->mNewPosition;
        } else {
            mPosition = mDSPWaveTable->mPosition.mHi;
        }
    } else if ( mDSPResampler ) {
        channels  = mDSPResampler->mDescription.channels;
        format    = FMOD_SOUND_FORMAT_PCMFLOAT;
        frequency = mDSPResampler->mDefaultFrequency;
    } else {
        return FMOD_ERR_INVALID_HANDLE;
    }

    pcmcurrent = mPosition;

    if ( getsubsoundtime ) {
        int count;
        for ( count = 0; count < mSound->mSubSoundListNum; count++ ) {
            unsigned int length = mSound->mSubSoundList[count].mLength;
            if ( pcmcurrent < length ) {
                break;
            }
            pcmcurrent -= length;
        }
    }

    if ( postype == FMOD_TIMEUNIT_PCM ) {
        *position = pcmcurrent;
    } else if ( postype == FMOD_TIMEUNIT_PCMBYTES ) {
        SoundI::getBytesFromSamples( pcmcurrent, position, channels, format );
    } else if ( postype == FMOD_TIMEUNIT_MS ) {
        *position = (unsigned int)( 1000.0f * ( (float)pcmcurrent / frequency ) );
    } else if ( postype == FMOD_TIMEUNIT_SENTENCE_SOUND ) {
        *position = mSubSoundListCurrent;
    } else if ( postype == FMOD_TIMEUNIT_SENTENCE_SUBSOUND ) {
        *position = mSound->mSubSoundList[subsoundlistcurrent].mIndex;
    }

    return FMOD_OK;
}

// 0x8045C400
FMOD_RESULT ChannelSoftware::setLoopPoints( unsigned int loopstart, unsigned int looplength ) {
    FMOD_RESULT result;

    CHECK_RESULT( ChannelReal::setLoopPoints( loopstart, looplength ) );

    if ( mDSPCodec ) {
        mDSPCodec->mNoDMA->mLoopStart  = mLoopStart;
        mDSPCodec->mNoDMA->mLoopLength = mLoopLength;
    }

    return FMOD_OK;
}

// 0x8045C464
FMOD_RESULT ChannelSoftware::setLoopCount( int loopcount ) {
    FMOD_RESULT result;

    CHECK_RESULT( ChannelReal::setLoopCount( loopcount ) );

    if ( mDSPCodec ) {
        mDSPCodec->mNoDMA->mNewLoopCount = mLoopCount;
        mDSPCodec->mNoDMA->mLoopCountIncrement++;
    }

    return FMOD_OK;
}

// 0x8045C4CC
FMOD_RESULT ChannelSoftware::setMode( FMOD_MODE mode ) {
    FMOD_RESULT result;

    CHECK_RESULT( ChannelReal::setMode( mode ) );

    if ( mDSPCodec ) {
        mDSPCodec->mNoDMA->mMode = mMode;
    }

    return FMOD_OK;
}

// 0x8045C520
FMOD_RESULT ChannelSoftware::isPlaying( bool *isplaying, bool includethreadlatency ) {
    if ( !isplaying ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( mFlags & CHANNELREAL_FLAG_0x10 ) {
        *isplaying = true;
    } else if ( mDSPCodec ) {
        mDSPCodec->getFinished( isplaying );
        *isplaying = !*isplaying;
    } else if ( mDSPResampler ) {
        mDSPResampler->getFinished( isplaying );
        *isplaying = !*isplaying;
    } else if ( mDSPWaveTable ) {
        if ( !mSound ) {
            *isplaying = false;
        } else {
            mDSPWaveTable->getFinished( isplaying );
            *isplaying = !*isplaying;
        }
    } else {
        *isplaying = false;
    }

    if ( !*isplaying ) {
        mFlags &= ~( CHANNELREAL_FLAG_0x10 | CHANNELREAL_FLAG_PLAYING );
    }

    return FMOD_OK;
}

// 0x8045C634
FMOD_RESULT ChannelSoftware::getSpectrum( float *spectrumarray, int numvalues, int channeloffset,
                                          FMOD_DSP_FFT_WINDOW windowtype ) {
    return FMOD_ERR_UNSUPPORTED;
}

// 0x8045C63C
FMOD_RESULT ChannelSoftware::getWaveData( float *wavearray, int numvalues, int channeloffset ) {
    FMOD_RESULT result;
    DSPFilter *dsphead;
    float *buffer;
    unsigned int position;
    unsigned int length;
    int numchannels;
    int count;

    dsphead = (DSPFilter *)mDSPHead;
    if ( !dsphead ) {
        return FMOD_ERR_INITIALIZATION;
    }

    if ( mSound ) {
        numchannels = mSound->mChannels;
    } else if ( mDSP ) {
        numchannels = mDSP->mDescription.channels;
    } else {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ( channeloffset >= numchannels ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    CHECK_RESULT( dsphead->startBuffering( 0x4000 ) );
    CHECK_RESULT( dsphead->getHistoryBuffer( &buffer, &position, &length ) );

    if ( numvalues > (int)length ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    position -= numvalues;
    if ( (int)position < 0 ) {
        position += length;
    }

    for ( count = 0; count < numvalues; count++ ) {
        wavearray[count] = buffer[position * numchannels + channeloffset];
        position++;
        if ( position >= length ) {
            position = 0;
        }
    }

    return FMOD_OK;
}

// 0x8045C77C
FMOD_RESULT ChannelSoftware::getDSPHead( DSPI **dsp ) {
    *dsp = mDSPHead;
    return FMOD_OK;
}

// 0x8045C78C
FMOD_RESULT ChannelSoftware::moveChannelGroup( ChannelGroupI *oldchannelgroup, ChannelGroupI *newchannelgroup,
                                               bool forcedspreconnect ) {
    FMOD_RESULT result;

    if ( oldchannelgroup == newchannelgroup && !forcedspreconnect ) {
        return FMOD_OK;
    }

    if ( oldchannelgroup && oldchannelgroup->mDSPMixTarget ) {
        CHECK_RESULT( oldchannelgroup->mDSPMixTarget->disconnectFrom( mDSPHead, NULL ) );
    }

    result = newchannelgroup->mDSPMixTarget->addInputQueued( mDSPHead, false, mDSPConnection, &mDSPConnection );
    return ( result != FMOD_OK ) ? result : FMOD_OK;
}

} // namespace FMOD
