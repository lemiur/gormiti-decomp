// Parked (NonMatching): 38/39 exact; setReverbProperties 99.47%: register/schedule (the first block's float registers; retail loads the 0.5 after DecayTime).
/*
 * fmod_output_revolution.cpp: FMOD::OutputRevolution, the Wii (Revolution) output. FMOD mixes into a
 * polled ring buffer that two AX voices (left and right) play; the AX aux buses carry the reverb effects,
 * and the Wii Remote speakers are fed from AX's remote mix by the controller thread. The AX frame callback
 * runs the voice operations the channels defer to it.
 * Class, member, function, parameter and local names come from Gormiti's DWARF; the function order is the
 * link map's (the dead-stripped functions included). Allocation tags carry the original file's line
 * numbers (#line, from the target's constants). Each AX call runs with interrupts disabled, in a block of
 * its own with its own `enable` (the DWARF records one block and one `enable` per critical section).
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_output_revolution.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/wii/src/fmod_channel_revolution.h>
#include <libs/FMOD/src/fmod_channelpool.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/wii/src/fmod_output_revolution.h>
#include <libs/FMOD/wii/src/fmod_sample_revolution.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <libs/FMOD/src/fmod_string.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/wii/src/fmodwii.h>
#include <revolution/ai.h>
#include <revolution/ax.h>
#include <revolution/axfx.h>
#include <revolution/mix.h>
#include <revolution/os.h>
#include <revolution/os/OSCache.h>
#include <revolution/os/OSInterrupt.h>
#include <revolution/os/OSTime.h>
#include <revolution/sc.h>
#include <revolution/wenc.h>
#include <revolution/wpad.h>
#include <new>
#include <string.h>

static void FMOD_Wii_Controller_SpeakerOnCallback( long chan, long result );

namespace FMOD {

FMOD_OUTPUT_DESCRIPTION_EX gcoutput;
unsigned int               gRevolutionMainThreadID;

/*
====================
OutputRevolution::getDescriptionEx

Fills in the output's description: the Wii output polls its ring buffer and plays its own samples.
====================
*/
FMOD_OUTPUT_DESCRIPTION_EX *OutputRevolution::getDescriptionEx() {
    memset( &gcoutput, 0, sizeof( FMOD_OUTPUT_DESCRIPTION_EX ) );

    gcoutput.name                 = "FMOD Revolution Output";
    gcoutput.version              = 0x00010100;    // 1.01.00
    gcoutput.polling              = true;
    gcoutput.getnumdrivers        = (void *)getNumDriversCallback;
    gcoutput.getdrivername        = (void *)getDriverNameCallback;
    gcoutput.initex               = (void *)initexCallback;
    gcoutput.close                = closeCallback;
    gcoutput.start                = (void *)startCallback;
    gcoutput.stop                 = (void *)stopCallback;
    gcoutput.update               = (void *)updateCallback;
    gcoutput.gethandle            = (void *)getHandleCallback;
    gcoutput.getposition          = getPositionCallback;
    gcoutput.lock                 = lockCallback;
    gcoutput.unlock               = unlockCallback;
    gcoutput.reverb_setproperties = setReverbPropertiesCallback;
    gcoutput.getsoundram          = (void *)getSoundRAMCallback;
    gcoutput.createsample         = (void *)createSampleCallback;
    gcoutput.mType                = FMOD_OUTPUTTYPE_WII;
    gcoutput.mSize                = sizeof( OutputRevolution );

    return &gcoutput;
} // 0x804827CC

_AXVPB                  *OutputRevolution::mVoiceLeft;
_AXVPB                  *OutputRevolution::mVoiceRight;
ChannelPool             *OutputRevolution::mChannelPoolStatic;
unsigned int             OutputRevolution::mBufferL0;
unsigned int             OutputRevolution::mBufferR0;
AuxEffect                OutputRevolution::mAUXAEffect;
AuxEffect                OutputRevolution::mAUXBEffect;
AuxEffect                OutputRevolution::mAUXCEffect;
unsigned int             OutputRevolution::mDVDReadPriority = 1;
bool                     OutputRevolution::mControllerSpeakerMuteIfNoSound;
bool                     OutputRevolution::mSoftwareEnabled;
ControllerInfo           OutputRevolution::mControllerInfo[4];
int                      OutputRevolution::mControllerSpeakerPlayingCount[4];
unsigned int             OutputRevolution::mControllerSpeakerUnPausedChannels[4];
FMOD_WII_CONTROLLER_CMD  OutputRevolution::mLastControllerCommand[4];

/*
====================
FMOD_AXFXAlloc_Callback

AXFX's allocation hook: the reverb effects allocate from FMOD's memory pool.
====================
*/
static void *FMOD_AXFXAlloc_Callback( unsigned long size ) {
#line 129
    return FMOD_Memory_Alloc( size );
} // 0x804828E0

/*
====================
FMOD_AXFXFree_Callback

AXFX's free hook.
====================
*/
static void FMOD_AXFXFree_Callback( void *ptr ) {
#line 146
    FMOD_Memory_Free( ptr );
} // 0x80482904

/*
====================
OutputRevolution::controllerSpeakerCallback

A Wii Remote's speaker has been started: starts its encoder from scratch and, when speakers are muted
while they play nothing, mutes or unmutes it. A speaker that was switched off while it started is
switched off again.
====================
*/
void OutputRevolution::controllerSpeakerCallback( long chan, long result ) {
    memset( &mControllerInfo[chan], 0, sizeof( ControllerInfo ) );

    if ( result == WPAD_ERR_OK ) {
        mControllerInfo[chan].active       = true;
        mControllerInfo[chan].firstconnect = true;

        if ( mControllerSpeakerMuteIfNoSound ) {
            if ( mControllerSpeakerPlayingCount[chan] == 0 ) {
                WPADControlSpeaker( chan, WPAD_SPEAKER_MUTE, controllerSpeakerMuteCallback );
            } else {
                WPADControlSpeaker( chan, WPAD_SPEAKER_UNMUTE, controllerSpeakerUnmuteCallback );
            }
        }
    }

    // The pending command is re-issued as FMOD_Wii_Controller_Command issues it, its redundant store included.
    if ( mLastControllerCommand[chan] == FMOD_WII_CONTROLLER_CMD_SPEAKER_OFF ) {
        mLastControllerCommand[chan] = FMOD_WII_CONTROLLER_CMD_SPEAKER_OFF;
        WPADControlSpeaker( chan, WPAD_SPEAKER_OFF, controllerSpeakerOffCallback );
    }
} // 0x80482924

/*
====================
OutputRevolution::controllerSpeakerOffCallback

A Wii Remote's speaker has been switched off. A speaker that was switched on meanwhile is switched on
again.
====================
*/
void OutputRevolution::controllerSpeakerOffCallback( long chan, long result ) {
    if ( result == WPAD_ERR_OK ) {
        mControllerInfo[chan].active = false;
    }

    // As in controllerSpeakerCallback, the store is redundant.
    if ( mLastControllerCommand[chan] == FMOD_WII_CONTROLLER_CMD_SPEAKER_ON ) {
        mLastControllerCommand[chan] = FMOD_WII_CONTROLLER_CMD_SPEAKER_ON;
        WPADControlSpeaker( chan, WPAD_SPEAKER_ON, FMOD_Wii_Controller_SpeakerOnCallback );
    }
} // 0x80482A0C

/*
====================
OutputRevolution::controllerSpeakerMuteCallback
====================
*/
void OutputRevolution::controllerSpeakerMuteCallback( long chan, long result ) {
} // 0x80482A5C

/*
====================
OutputRevolution::controllerSpeakerUnmuteCallback
====================
*/
void OutputRevolution::controllerSpeakerUnmuteCallback( long chan, long result ) {
} // 0x80482A60

/*
====================
OutputRevolution::controllerUpdateThreadCallback

The controller thread's body: one pass of updateController.
====================
*/
void OutputRevolution::controllerUpdateThreadCallback( void *data ) {
    OutputRevolution *gc = (OutputRevolution *)data;

    gc->updateController();
} // 0x80482A64

/*
====================
OutputRevolution::updateController

Sends each active Wii Remote speaker the next 40 samples of its remote mix, encoded to Wii Remote ADPCM,
and advances the remote mix when any speaker had a full block to read.
====================
*/
FMOD_RESULT OutputRevolution::updateController() {
    bool          adv = false;
    unsigned int  flag;
    unsigned char data[24];

    for ( int i = 0; i < WPAD_MAX_CONTROLLERS; i++ ) {
        if ( AXRmtGetSamples( i, mControllerInfo[i].buffer, 40 ) == 40 ) {
            adv = true;

            if ( mControllerInfo[i].active ) {
                bool enable = OSDisableInterrupts();

                if ( WPADIsSpeakerEnabled( i ) && WPADCanSendStreamData( i ) ) {
                    flag = mControllerInfo[i].firstconnect ? 0 : WENC_FLAG_USER_INFO;
                    if ( mControllerInfo[i].firstconnect ) {
                        mControllerInfo[i].firstconnect = false;
                    }

                    WENCGetEncodeData( &mControllerInfo[i].encodeinfo, flag, mControllerInfo[i].buffer, 40, data );

                    WPADSendStreamData( i, data, 20 );
                }

                OSRestoreInterrupts( enable );
            }
        }
    }

    if ( adv ) {
        AXRmtAdvancePtr( 40 );
    }

    return FMOD_OK;
} // 0x80482A68

/*
====================
OutputRevolution::outputCallback

AX's frame callback: updates the mixer's settings, then runs the voice operations the channels have
deferred to the frame (start, set position, stop).
====================
*/
void OutputRevolution::outputCallback() {
    MIXUpdateSettings();

    if ( mChannelPoolStatic ) {
        int                count, numchannels;
        ChannelReal       *channel;
        ChannelRevolution *channelrevolution;

        mChannelPoolStatic->getNumChannels( &numchannels );

        for ( count = 0; count < numchannels; count++ ) {
            mChannelPoolStatic->getChannel( count, &channel );

            channelrevolution = (ChannelRevolution *)channel;

            if ( channelrevolution->mStartPending ) {
                channelrevolution->reallyStart();
            }

            if ( channelrevolution->mSetPositionPending ) {
                channelrevolution->reallySetPosition();
            }

            if ( channelrevolution->mStopPending ) {
                channelrevolution->reallyStop();
            }
        }
    }
} // 0x80482B60

/*
====================
OutputRevolution::droppedVoiceLeftCallback
====================
*/
void OutputRevolution::droppedVoiceLeftCallback( void *voice ) {
    mVoiceLeft = NULL;
} // 0x80482C0C

/*
====================
OutputRevolution::droppedVoiceRightCallback
====================
*/
void OutputRevolution::droppedVoiceRightCallback( void *voice ) {
    mVoiceRight = NULL;
} // 0x80482C18

/*
====================
OutputRevolution::getNumDrivers

The Wii has the one driver.
====================
*/
FMOD_RESULT OutputRevolution::getNumDrivers( int *numdrivers ) {
    *numdrivers = 1;

    return FMOD_OK;
} // no copy in retail (dead-stripped); getNumDriversCallback inlines it

/*
====================
OutputRevolution::getDriverName
====================
*/
FMOD_RESULT OutputRevolution::getDriverName( int id, char *name, int namelen ) {
    if ( name && namelen >= 1 ) {
        FMOD_strncpy( name, "Wii audio output", namelen - 1 );
        name[namelen - 1] = 0;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped); its literal is in the target's .data, getDriverNameCallback inlines it

/*
====================
OutputRevolution::initex

Initialises AX (unless the game has, FMOD_WII_INFO), the zero buffer, the sound mode from the console's
setting, the channel pool and its channels and the Wii Remote speaker thread. The output is always
32 kHz 16-bit.
====================
*/
FMOD_RESULT OutputRevolution::initex( int selecteddriver, FMOD_INITFLAGS flags, int *outputrate,
                                      int outputchannels, FMOD_SOUND_FORMAT *outputformat,
                                      FMOD_SPEAKERMODE *speakermode, int dspbufferlength, int dspnumbuffers,
                                      int max2dchannels, int max3dchannels, void *extradriverdata ) {
    FMOD_RESULT    result;
    int            numchannels = 24;   // the AX voices FMOD's hardware channels may take
    FMOD_WII_INFO *wiiinfo     = NULL;

    if ( extradriverdata ) {
        wiiinfo = (FMOD_WII_INFO *)extradriverdata;
    }

    *outputrate   = 32000;     // AX mixes at 32 kHz
    *outputformat = FMOD_SOUND_FORMAT_PCM16;

    mSoftwareEnabled = ( flags & FMOD_INIT_SOFTWARE_DISABLE ) ? false : true;

    mStreamBuffer = NULL;

    mAUXAEffect.active = false;
    mAUXBEffect.active = false;
    mAUXCEffect.active = false;

    mControllerSpeakerPlayingCount[0] = 0;
    mControllerSpeakerPlayingCount[1] = 0;
    mControllerSpeakerPlayingCount[2] = 0;
    mControllerSpeakerPlayingCount[3] = 0;

    mControllerSpeakerUnPausedChannels[0] = 0;
    mControllerSpeakerUnPausedChannels[1] = 0;
    mControllerSpeakerUnPausedChannels[2] = 0;
    mControllerSpeakerUnPausedChannels[3] = 0;

    if ( !wiiinfo || !wiiinfo->audiolibsinitialized ) {
        AIInit( NULL );
        AXInit();
        MIXInit();
    }

    if ( !AICheckInit() ) {
        return FMOD_ERR_OUTPUT_INIT;
    }

    if ( wiiinfo ) {
        if ( wiiinfo->dvdreadpriority >= 0 && wiiinfo->dvdreadpriority <= 3 ) {
            mDVDReadPriority = wiiinfo->dvdreadpriority;
        }

        if ( wiiinfo->muteremotespeakerifnosound ) {
            mControllerSpeakerMuteIfNoSound = true;
        }
    }

    AXFXSetHooks( FMOD_AXFXAlloc_Callback, FMOD_AXFXFree_Callback );

#line 707
    mZeroBufferMramMem = FMOD_Memory_Calloc( 256 + 32 );
    if ( !mZeroBufferMramMem ) {
        return FMOD_ERR_MEMORY;
    }

    mZeroBufferMram = (void *)( ( (unsigned int)mZeroBufferMramMem + 31 ) & ~31 );

    mZeroBufAddr = OSCachedToPhysical( mZeroBufferMram );

    AXRegisterCallback( outputCallback );

    switch ( SCGetSoundMode() ) {
        case SC_SOUND_MODE_MONO: {
            *speakermode = FMOD_SPEAKERMODE_MONO;
            MIXSetSoundMode( MIX_SOUND_MODE_MONO );
            AXSetMode( AX_OUTPUT_STEREO );
            break;
        }
        case SC_SOUND_MODE_STEREO: {
            *speakermode = FMOD_SPEAKERMODE_STEREO;
            MIXSetSoundMode( MIX_SOUND_MODE_STEREO );
            AXSetMode( AX_OUTPUT_STEREO );
            break;
        }
        case SC_SOUND_MODE_SURROUND: {
            *speakermode = FMOD_SPEAKERMODE_PROLOGIC;
            MIXSetSoundMode( MIX_SOUND_MODE_DPL2 );
            AXSetMode( AX_OUTPUT_DPL2 );
            break;
        }
        default: {
            *speakermode = FMOD_SPEAKERMODE_STEREO;
            MIXSetSoundMode( MIX_SOUND_MODE_STEREO );
            AXSetMode( AX_OUTPUT_STEREO );
            break;
        }
    }

    if ( mSystem->mMinHardwareChannels2D + mSystem->mMinHardwareChannels3D > numchannels ) {
        numchannels = 0;
    }
    if ( numchannels > mSystem->mMaxHardwareChannels2D + mSystem->mMaxHardwareChannels3D ) {
        numchannels = mSystem->mMaxHardwareChannels2D + mSystem->mMaxHardwareChannels3D;
    }

#line 781
    mChannelPool3D = new ( FMOD_Memory_Alloc( sizeof( ChannelPool ) ) ) ChannelPool;
    if ( !mChannelPool3D ) {
        close();
        return FMOD_ERR_MEMORY;
    }

    result = mChannelPool3D->init( mSystem, this, numchannels );
    if ( result != FMOD_OK ) {
        close();
        return result;
    }

#line 795
    mChannel = (ChannelRevolution *)FMOD_Memory_Calloc( numchannels * sizeof( ChannelRevolution ) );
    if ( !mChannel ) {
        close();
        return FMOD_ERR_MEMORY;
    }

    for ( int count = 0; count < numchannels; count++ ) {
        new ( &mChannel[count] ) ChannelRevolution;

        CHECK_RESULT( mChannelPool3D->setChannel( count, &mChannel[count], NULL ) );
    }

    mChannelPoolStatic = mChannelPool = mChannelPool3D;

    result = mControllerUpdateThread.initThread( "Wii Controller Update Thread", controllerUpdateThreadCallback,
                                                 this, Thread::PRIORITY_CRITICAL, NULL, 16 * 1024, false,
                                                 OSTicksToMilliseconds( OSNanosecondsToTicks( 6666667 ) ), // ns
                                                 mSystem );
    if ( result != FMOD_OK ) {
        return result;
    }

    gRevolutionMainThreadID = mSystem->mMainThreadID;

    return FMOD_OK;
} // 0x80482C24

/*
====================
OutputRevolution::close

Stops the speaker thread and frees what initex made; shuts AX and MIX down.
====================
*/
FMOD_RESULT OutputRevolution::close() {
    mControllerUpdateThread.closeThread();

    if ( mChannelPool3D ) {
        mChannelPool3D->release();
        mChannelPool3D = NULL;
    }

    if ( mChannel ) {
#line 859
        FMOD_Memory_Free( mChannel );
        mChannel = NULL;
    }

    AXRegisterCallback( NULL );

    if ( mZeroBufferMramMem ) {
#line 867
        FMOD_Memory_Free( mZeroBufferMramMem );
        mZeroBufferMramMem = mZeroBufferMram = NULL;
    }

    if ( FMOD_OS_GC_TempBufMem ) {
#line 873
        FMOD_Memory_Free( FMOD_OS_GC_TempBufMem );
        FMOD_OS_GC_TempBufMem = FMOD_OS_GC_TempBuf = NULL;
    }

    MIXQuit();
    AXQuit();

    return FMOD_OK;
} // 0x80483018

/*
====================
OutputRevolution::getHandle
====================
*/
FMOD_RESULT OutputRevolution::getHandle( void **handle ) {
    return FMOD_ERR_UNIMPLEMENTED;
} // no copy in retail (dead-stripped); getHandleCallback inlines it

/*
====================
OutputRevolution::update

Reacquires a voice that AX has dropped and restarts the output on it.
====================
*/
FMOD_RESULT OutputRevolution::update() {
    if ( mSoftwareEnabled ) {
        int numchannels;

        mSystem->getSoftwareFormat( NULL, NULL, &numchannels, NULL, NULL, NULL );

        if ( !mVoiceLeft ) {
            mVoiceLeft = AXAcquireVoice( AX_PRIORITY_MAX, droppedVoiceLeftCallback, (unsigned int)this );
            if ( !mVoiceLeft ) {
                return FMOD_ERR_OUTPUT_INIT;
            }

            {
                bool enable = OSDisableInterrupts();

                if ( mVoiceLeft ) {
                    MIXInitChannel( mVoiceLeft, 0, 0, 0, 0, 0, 0, 127, 0 );
                }

                OSRestoreInterrupts( enable );
            }

            start();
        }

        if ( !mVoiceRight && numchannels > 1 ) {
            mVoiceRight = AXAcquireVoice( AX_PRIORITY_MAX, droppedVoiceRightCallback, (unsigned int)this );
            if ( !mVoiceRight ) {
                return FMOD_ERR_OUTPUT_INIT;
            }

            {
                bool enable = OSDisableInterrupts();

                if ( mVoiceRight ) {
                    MIXInitChannel( mVoiceRight, 0, 0, 0, 0, 0, 127, 127, 0 );
                }

                OSRestoreInterrupts( enable );
            }

            start();
        }
    }

    return FMOD_OK;
} // 0x80483110

/*
====================
OutputRevolution::createSample

Makes (or refills) a sample for the given format. Its buffer is 32-byte aligned and rounded up to whole
32-byte blocks for the DMA; a sample that points at the caller's memory gets no buffer of its own.
====================
*/
FMOD_RESULT OutputRevolution::createSample( unsigned int mode, FMOD_CODEC_WAVEFORMAT *waveformat, Sample **sample ) {
    FMOD_RESULT       result;
    unsigned int      lenbytes;
    SampleRevolution *newsample;

    if ( !sample ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    newsample = (SampleRevolution *)*sample;
    if ( !newsample ) {
#line 1037
        newsample = new ( FMOD_Memory_Calloc( sizeof( SampleRevolution ) ) ) SampleRevolution;
        if ( !newsample ) {
            return FMOD_ERR_MEMORY;
        }
    }

    if ( !waveformat ) {
        *sample = newsample;
        return FMOD_OK;
    }

    newsample->mFormat           = waveformat->format;
    newsample->mChannels         = waveformat->channels;
    newsample->mLength           = waveformat->lengthpcm;
    newsample->mDefaultFrequency = (float)waveformat->frequency;
    newsample->mMode             = mode;
    newsample->mSystem           = mSystem;
    newsample->mOutput           = this;

    result = newsample->getBytesFromSamples( waveformat->lengthpcm, &lenbytes );
    if ( result != FMOD_OK ) {
        return result;
    }

    lenbytes = ( lenbytes + 31 ) & ~31;

    if ( mode & FMOD_OPENMEMORY_POINT ) {
        newsample->mBuffer    = NULL;
        newsample->mOwnMemory = false;
    } else {
#line 1088
        newsample->mBufferMemory = FMOD_Memory_Calloc( lenbytes + 32 );
        if ( !newsample->mBufferMemory ) {
            return FMOD_ERR_MEMORY;
        }

        newsample->mBuffer    = (void *)( ( (unsigned int)newsample->mBufferMemory + 31 ) & ~31 );
        newsample->mOwnMemory = true;
    }

    newsample->mLengthBytes = lenbytes;

    *sample = newsample;

    return FMOD_OK;
} // 0x80483280

/*
====================
OutputRevolution::shutdownEffect

Removes the reverb from one aux bus (0 to 2: A, B, C) and shuts its effect down.
====================
*/
FMOD_RESULT OutputRevolution::shutdownEffect( int aux ) {
    if ( aux == 0 ) {
        AXRegisterAuxACallback( NULL, NULL );

        if ( mAUXAEffect.active ) {
            mAUXAEffect.active = false;

            switch ( mAUXAEffect.type ) {
                case AUXEFFECT_REVERBSTD: {
                    AXFXReverbStdShutdown( &mAUXAEffect.effect_std );
                    break;
                }
                case AUXEFFECT_REVERBHI: {
                    AXFXReverbHiShutdown( &mAUXAEffect.effect_hi );
                    break;
                }
                case AUXEFFECT_REVERBHI_DPL2: {
                    AXFXReverbHiShutdownDpl2( &mAUXAEffect.effect_dpl2 );
                    break;
                }
                default: {
                    return FMOD_ERR_INVALID_PARAM;
                }
            }
        }
    } else if ( aux == 1 ) {
        AXRegisterAuxBCallback( NULL, NULL );

        if ( mAUXBEffect.active ) {
            mAUXBEffect.active = false;

            switch ( mAUXBEffect.type ) {
                case AUXEFFECT_REVERBSTD: {
                    AXFXReverbStdShutdown( &mAUXBEffect.effect_std );
                    break;
                }
                case AUXEFFECT_REVERBHI: {
                    AXFXReverbHiShutdown( &mAUXBEffect.effect_hi );
                    break;
                }
                case AUXEFFECT_REVERBHI_DPL2: {
                    AXFXReverbHiShutdownDpl2( &mAUXBEffect.effect_dpl2 );
                    break;
                }
                default: {
                    return FMOD_ERR_INVALID_PARAM;
                }
            }
        }
    } else if ( aux == 2 ) {
        AXRegisterAuxCCallback( NULL, NULL );

        if ( mAUXCEffect.active ) {
            mAUXCEffect.active = false;

            switch ( mAUXCEffect.type ) {
                case AUXEFFECT_REVERBSTD: {
                    AXFXReverbStdShutdown( &mAUXCEffect.effect_std );
                    break;
                }
                case AUXEFFECT_REVERBHI: {
                    AXFXReverbHiShutdown( &mAUXCEffect.effect_hi );
                    break;
                }
                case AUXEFFECT_REVERBHI_DPL2: {
                    AXFXReverbHiShutdownDpl2( &mAUXCEffect.effect_dpl2 );
                    break;
                }
                default: {
                    return FMOD_ERR_INVALID_PARAM;
                }
            }
        }
    }

    return FMOD_OK;
} // 0x80483560

/*
====================
OutputRevolution::setReverbProperties

Sets the reverb of one aux bus (the properties' Instance, 0 to 2; 0 and 1 in Dolby Pro Logic II). The
EAX-style properties are mapped onto AXFX's parameters and clamped to their ranges; the flags choose the
effect: the high-quality DPL2 reverb (Dolby Pro Logic II only), the high-quality reverb, or the standard
one. A Room of -10000 (off) leaves the bus without a reverb.
Not matched (99.47%): register/schedule in the block that maps the properties (retail's float registers
differ and it loads the 0.5 after DecayTime); statement order, operand order and clamp forms tried.
====================
*/
FMOD_RESULT OutputRevolution::setReverbProperties( const FMOD_REVERB_PROPERTIES *prop ) {
    // The floats start at 0 (the target's float pool numbers 0.0f before every other constant here).
    FMOD_RESULT result;
    float       time       = 0.0f;
    float       predelay   = 0.0f;
    float       damping    = 0.0f;
    float       coloration = 0.0f;
    float       crosstalk  = 0.0f;
    float       mix        = 0.0f;

    if ( prop->Instance > 2 ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( mSystem->mSpeakerMode == FMOD_SPEAKERMODE_PROLOGIC && prop->Instance > 1 ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    time       = 0.5f * prop->DecayTime;
    predelay   = prop->ReverbDelay;
    damping    = prop->ModulationDepth;
    coloration = (float)prop->Reflections;
    coloration += 10000.0f;
    coloration /= 11000.0f;
    crosstalk  = prop->EnvDiffusion;
    mix        = (float)prop->Room;
    mix       += 10000.0f;
    mix       /= 10000.0f;

    time       = time > 10.0f ? 10.0f : time;
    time       = time < 0.01f ? 0.01f : time;
    predelay   = predelay > 0.1f ? 0.1f : predelay;
    predelay   = predelay < 0.0f ? 0.0f : predelay;
    coloration = coloration > 1.0f ? 1.0f : coloration;
    coloration = coloration < 0.0f ? 0.0f : coloration;
    crosstalk  = crosstalk > 1.0f ? 1.0f : crosstalk;
    crosstalk  = crosstalk < 0.0f ? 0.0f : crosstalk;
    mix        = mix > 1.0f ? 1.0f : mix;
    mix        = mix < 0.0f ? 0.0f : mix;

    if ( prop->Instance == 1 ) {
        mAUXBSettings.time       = prop->DecayTime;
        mAUXBSettings.predelay   = prop->ReverbDelay;
        mAUXBSettings.damping    = prop->ModulationDepth;
        mAUXBSettings.coloration = prop->Reflections;
        mAUXBSettings.crosstalk  = prop->EnvDiffusion;
        mAUXBSettings.mix        = prop->Room;
    } else if ( prop->Instance == 2 ) {
        mAUXCSettings.time       = prop->DecayTime;
        mAUXCSettings.predelay   = prop->ReverbDelay;
        mAUXCSettings.damping    = prop->ModulationDepth;
        mAUXCSettings.coloration = prop->Reflections;
        mAUXCSettings.crosstalk  = prop->EnvDiffusion;
        mAUXCSettings.mix        = prop->Room;
    } else {
        mAUXASettings.time       = prop->DecayTime;
        mAUXASettings.predelay   = prop->ReverbDelay;
        mAUXASettings.damping    = prop->ModulationDepth;
        mAUXASettings.coloration = prop->Reflections;
        mAUXASettings.crosstalk  = prop->EnvDiffusion;
        mAUXASettings.mix        = prop->Room;
    }

    if ( prop->Flags & FMOD_REVERB_FLAGS_HIGHQUALITYDPL2REVERB ) {
        AXFX_REVERBHI_DPL2 reverbdpl2;
        int                aux = prop->Instance;

        if ( mSystem->mSpeakerMode != FMOD_SPEAKERMODE_PROLOGIC ) {
            return FMOD_ERR_INVALID_PARAM;
        }

        result = shutdownEffect( aux );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( prop->Room == -10000 ) {      // the room is off: no reverb
            return FMOD_OK;
        }

        reverbdpl2.time       = time;
        reverbdpl2.preDelay   = predelay;
        reverbdpl2.damping    = damping;
        reverbdpl2.coloration = coloration;
        reverbdpl2.crosstalk  = crosstalk;
        reverbdpl2.mix        = mix;

        if ( prop->Instance == 1 ) {
            mAUXBEffect.type        = AUXEFFECT_REVERBHI_DPL2;
            mAUXBEffect.effect_dpl2 = reverbdpl2;

            if ( !AXFXReverbHiInitDpl2( &mAUXBEffect.effect_dpl2 ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxBCallback( AXFXReverbHiCallbackDpl2, &mAUXBEffect.effect_dpl2 );

            mAUXBEffect.active = true;
        } else {
            mAUXAEffect.type        = AUXEFFECT_REVERBHI_DPL2;
            mAUXAEffect.effect_dpl2 = reverbdpl2;

            if ( !AXFXReverbHiInitDpl2( &mAUXAEffect.effect_dpl2 ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxACallback( AXFXReverbHiCallbackDpl2, &mAUXAEffect.effect_dpl2 );

            mAUXAEffect.active = true;
        }
    } else if ( prop->Flags & FMOD_REVERB_FLAGS_HIGHQUALITYREVERB ) {
        AXFX_REVERBHI reverbhi;

        result = shutdownEffect( prop->Instance );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( prop->Room == -10000 ) {      // the room is off: no reverb
            return FMOD_OK;
        }

        reverbhi.time       = time;
        reverbhi.preDelay   = predelay;
        reverbhi.damping    = damping;
        reverbhi.coloration = coloration;
        reverbhi.crosstalk  = crosstalk;
        reverbhi.mix        = mix;

        if ( prop->Instance == 1 ) {
            mAUXBEffect.type      = AUXEFFECT_REVERBHI;
            mAUXBEffect.effect_hi = reverbhi;

            if ( !AXFXReverbHiInit( &mAUXBEffect.effect_hi ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxBCallback( AXFXReverbHiCallback, &mAUXBEffect.effect_hi );

            mAUXBEffect.active = true;
        } else if ( prop->Instance == 2 ) {
            mAUXCEffect.type      = AUXEFFECT_REVERBHI;
            mAUXCEffect.effect_hi = reverbhi;

            if ( !AXFXReverbHiInit( &mAUXCEffect.effect_hi ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxCCallback( AXFXReverbHiCallback, &mAUXCEffect.effect_hi );

            mAUXCEffect.active = true;
        } else {
            mAUXAEffect.type      = AUXEFFECT_REVERBHI;
            mAUXAEffect.effect_hi = reverbhi;

            if ( !AXFXReverbHiInit( &mAUXAEffect.effect_hi ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxACallback( AXFXReverbHiCallback, &mAUXAEffect.effect_hi );

            mAUXAEffect.active = true;
        }
    } else {
        AXFX_REVERBSTD reverb;

        result = shutdownEffect( prop->Instance );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( prop->Room == -10000 ) {      // the room is off: no reverb
            return FMOD_OK;
        }

        reverb.time       = time;
        reverb.preDelay   = predelay;
        reverb.damping    = damping;
        reverb.coloration = coloration;
        reverb.mix        = mix;

        if ( prop->Instance == 1 ) {
            mAUXBEffect.type       = AUXEFFECT_REVERBSTD;
            mAUXBEffect.effect_std = reverb;

            if ( !AXFXReverbStdInit( &mAUXBEffect.effect_std ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxBCallback( AXFXReverbStdCallback, &mAUXBEffect.effect_std );

            mAUXBEffect.active = true;
        } else if ( prop->Instance == 2 ) {
            mAUXCEffect.type       = AUXEFFECT_REVERBSTD;
            mAUXCEffect.effect_std = reverb;

            if ( !AXFXReverbStdInit( &mAUXCEffect.effect_std ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxCCallback( AXFXReverbStdCallback, &mAUXCEffect.effect_std );

            mAUXCEffect.active = true;
        } else {
            mAUXAEffect.type       = AUXEFFECT_REVERBSTD;
            mAUXAEffect.effect_std = reverb;

            if ( !AXFXReverbStdInit( &mAUXAEffect.effect_std ) ) {
                return FMOD_ERR_INVALID_PARAM;
            }

            AXRegisterAuxACallback( AXFXReverbStdCallback, &mAUXAEffect.effect_std );

            mAUXAEffect.active = true;
        }
    }

    return FMOD_OK;
} // 0x804836F8

/*
====================
OutputRevolution::getSoundRAM
====================
*/
FMOD_RESULT OutputRevolution::getSoundRAM( int *currentalloced, int *maxalloced, int *total ) {
    return FMOD_OK;
} // no copy in retail (dead-stripped); getSoundRAMCallback inlines it

/*
====================
OutputRevolution::start

Makes the ring buffer FMOD mixes into and the buffers the voices play (one per output channel), sets
the voices up to loop over them and starts them, with the aux sends muted.
====================
*/
FMOD_RESULT OutputRevolution::start() {
    FMOD_RESULT  result;
    int          numchannels;
    unsigned int bufferlength;
    int          numbuffers;

    result = mSystem->getDSPBufferSize( &bufferlength, &numbuffers );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = mSystem->getSoftwareFormat( NULL, NULL, &numchannels, NULL, NULL, NULL );
    if ( result != FMOD_OK ) {
        return result;
    }

    SoundI::getBytesFromSamples( bufferlength * numbuffers, &mDSPBufferLenBytes, numchannels, FMOD_SOUND_FORMAT_PCM16 );

    if ( !mStreamBuffer ) {
#line 1701
        mStreamBuffer = FMOD_Memory_Calloc( mDSPBufferLenBytes );
        if ( !mStreamBuffer ) {
            return FMOD_ERR_MEMORY;
        }
    }

#line 1714
    mBufferLeft = FMOD_Memory_Calloc( mDSPBufferLenBytes / numchannels );
    if ( !mBufferLeft ) {
        return FMOD_ERR_MEMORY;
    }

    mVoiceLeft = AXAcquireVoice( AX_PRIORITY_MAX, droppedVoiceLeftCallback, (unsigned int)this );
    if ( !mVoiceLeft ) {
        return FMOD_ERR_OUTPUT_INIT;
    }

    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceLeft ) {
            MIXInitChannel( mVoiceLeft, 0, 0, 0, 0, 0, 0, 127, 0 );
        }

        OSRestoreInterrupts( enable );
    }
    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceLeft ) {
            AXSetVoiceState( mVoiceLeft, AX_VOICE_STOP );
        }

        OSRestoreInterrupts( enable );
    }

    mBufferL0 = OSCachedToPhysical( mBufferLeft );

    if ( numchannels > 1 ) {
#line 1745
        mBufferRight = FMOD_Memory_Calloc( mDSPBufferLenBytes / numchannels );
        if ( !mBufferRight ) {
            return FMOD_ERR_MEMORY;
        }

        mVoiceRight = AXAcquireVoice( AX_PRIORITY_MAX, droppedVoiceRightCallback, (unsigned int)this );
        if ( !mVoiceRight ) {
            return FMOD_ERR_OUTPUT_INIT;
        }

        {
            bool enable = OSDisableInterrupts();

            if ( mVoiceRight ) {
                MIXInitChannel( mVoiceRight, 0, 0, 0, 0, 0, 127, 127, 0 );
            }

            OSRestoreInterrupts( enable );
        }
        {
            bool enable = OSDisableInterrupts();

            if ( mVoiceRight ) {
                AXSetVoiceState( mVoiceRight, AX_VOICE_STOP );
            }

            OSRestoreInterrupts( enable );
        }

        mBufferR0 = OSCachedToPhysical( mBufferRight );
    }

    if ( mVoiceLeft ) {
        AXPBADDR     addr;
        unsigned int dst_end, dst;

        // AX addresses a PCM16 buffer in samples, each address as its high and low halves.
        dst     = mBufferL0 / 2;
        dst_end = ( mBufferL0 + mDSPBufferLenBytes / numchannels ) / 2 - 1;

        addr.loopFlag = AXPBADDR_LOOP_ON;
        addr.format   = AX_SAMPLE_FORMAT_PCM_S16;

        addr.loopAddressHi    = (unsigned short)( dst >> 16 );
        addr.loopAddressLo    = (unsigned short)( dst & 0xFFFF );
        addr.endAddressHi     = (unsigned short)( dst_end >> 16 );
        addr.endAddressLo     = (unsigned short)( dst_end & 0xFFFF );
        addr.currentAddressHi = (unsigned short)( dst >> 16 );
        addr.currentAddressLo = (unsigned short)( dst & 0xFFFF );

        {
            bool enable = OSDisableInterrupts();

            if ( mVoiceLeft ) {
                AXSetVoiceAddr( mVoiceLeft, &addr );
                AXSetVoiceSrcType( mVoiceLeft, AX_SRC_TYPE_NONE );
            }

            OSRestoreInterrupts( enable );
        }

        // The voice's current address, read as the one word its two halves make.
        mStartPosition = *(unsigned int *)&mVoiceLeft->pb.addr.currentAddressHi;
    }

    if ( mVoiceRight ) {
        AXPBADDR     addr;
        unsigned int dst_end, dst;

        // AX addresses a PCM16 buffer in samples, each address as its high and low halves.
        dst     = mBufferR0 / 2;
        dst_end = ( mBufferR0 + mDSPBufferLenBytes / numchannels ) / 2 - 1;

        addr.loopFlag = AXPBADDR_LOOP_ON;
        addr.format   = AX_SAMPLE_FORMAT_PCM_S16;

        addr.loopAddressHi    = (unsigned short)( dst >> 16 );
        addr.loopAddressLo    = (unsigned short)( dst & 0xFFFF );
        addr.endAddressHi     = (unsigned short)( dst_end >> 16 );
        addr.endAddressLo     = (unsigned short)( dst_end & 0xFFFF );
        addr.currentAddressHi = (unsigned short)( dst >> 16 );
        addr.currentAddressLo = (unsigned short)( dst & 0xFFFF );

        {
            bool enable = OSDisableInterrupts();

            if ( mVoiceRight ) {
                AXSetVoiceAddr( mVoiceRight, &addr );
                AXSetVoiceSrcType( mVoiceRight, AX_SRC_TYPE_NONE );
            }

            OSRestoreInterrupts( enable );
        }
    }

    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceLeft ) {
            AXSetVoiceState( mVoiceLeft, AX_VOICE_RUN );
        }

        OSRestoreInterrupts( enable );
    }
    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceRight ) {
            AXSetVoiceState( mVoiceRight, AX_VOICE_RUN );
        }

        OSRestoreInterrupts( enable );
    }

    MIXSetAuxA( mVoiceLeft, -960 );
    MIXSetAuxB( mVoiceLeft, -960 );
    MIXSetAuxC( mVoiceLeft, -960 );

    if ( mVoiceRight ) {
        MIXSetAuxA( mVoiceRight, -960 );
        MIXSetAuxB( mVoiceRight, -960 );
        MIXSetAuxC( mVoiceRight, -960 );
    }

    return OutputPolled::start();
} // 0x80483F60

/*
====================
OutputRevolution::stop

Stops the polling, stops and frees the voices and frees the buffers.
====================
*/
FMOD_RESULT OutputRevolution::stop() {
    FMOD_RESULT result;

    result = OutputPolled::stop();
    if ( result != FMOD_OK ) {
        return result;
    }

    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceLeft ) {
            AXSetVoiceState( mVoiceLeft, AX_VOICE_STOP );
        }

        OSRestoreInterrupts( enable );
    }
    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceRight ) {
            AXSetVoiceState( mVoiceRight, AX_VOICE_STOP );
        }

        OSRestoreInterrupts( enable );
    }
    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceLeft ) {
            MIXReleaseChannel( mVoiceLeft );
            AXFreeVoice( mVoiceLeft );
            mVoiceLeft = NULL;
        }

        OSRestoreInterrupts( enable );
    }
    {
        bool enable = OSDisableInterrupts();

        if ( mVoiceRight ) {
            MIXReleaseChannel( mVoiceRight );
            AXFreeVoice( mVoiceRight );
            mVoiceRight = NULL;
        }

        OSRestoreInterrupts( enable );
    }

    if ( mStreamBuffer ) {
#line 1903
        FMOD_Memory_Free( mStreamBuffer );
        mStreamBuffer = NULL;
    }

    if ( mBufferLeft ) {
#line 1909
        FMOD_Memory_Free( mBufferLeft );
        mBufferLeft = NULL;
    }

    if ( mBufferRight ) {
#line 1915
        FMOD_Memory_Free( mBufferRight );
        mBufferRight = NULL;
    }

    return FMOD_OK;
} // 0x804843F4

/*
====================
OutputRevolution::getPosition

The play position of the left voice, from its current address, in samples.
====================
*/
FMOD_RESULT OutputRevolution::getPosition( unsigned int *pcm ) {
    if ( mVoiceLeft ) {
        // The voice's current address, read as the one word its two halves make.
        unsigned int position = *(unsigned int *)&mVoiceLeft->pb.addr.currentAddressHi;

        position -= mStartPosition;

        SoundI::getSamplesFromBytes( position, pcm, 1, FMOD_SOUND_FORMAT_PCM16 );
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped); getPositionCallback inlines it

/*
====================
OutputRevolution::lock

Locks a range of the ring buffer FMOD mixes into. A range that runs past the end of the buffer is
returned in two parts, the second starting at the buffer's beginning.
====================
*/
FMOD_RESULT OutputRevolution::lock( unsigned int offset, unsigned int length, void **ptr1, void **ptr2,
                                    unsigned int *len1, unsigned int *len2 ) {
    unsigned int lenbytes;
    char        *src;

    mLockOffset = offset;

    src      = (char *)mStreamBuffer;
    lenbytes = mDSPBufferLenBytes;

    if ( !src ) {
        *ptr1 = NULL;
        *ptr2 = NULL;
        *len1 = 0;
        *len2 = 0;
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( length > lenbytes ) {
        length = lenbytes;
    }

    if ( offset >= lenbytes ) {
        *ptr1 = NULL;
        *ptr2 = NULL;
        *len1 = 0;
        *len2 = 0;
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( offset + length <= lenbytes ) {
        *ptr1 = src + offset;
        *len1 = length;
        *ptr2 = NULL;
        *len2 = 0;
    } else {
        *ptr1 = src + offset;
        *len1 = lenbytes - offset;
        *ptr2 = src;
        *len2 = length - ( lenbytes - offset );
    }

    return FMOD_OK;
} // 0x804845A4

/*
====================
OutputRevolution::unlock

Copies what FMOD mixed into the locked range to the voices' buffers: as it is for one channel, else
de-interleaved into the left and right buffers; then flushes them to memory for the DSP.
====================
*/
FMOD_RESULT OutputRevolution::unlock( void *ptr1, void *ptr2, unsigned int len1, unsigned int len2 ) {
    unsigned short *src, *dest_l, *dest_r;
    int             i;
    int             numoutputchannels;

    mSystem->getSoftwareFormat( NULL, NULL, &numoutputchannels, NULL, NULL, NULL );

    if ( numoutputchannels == 1 ) {
        dest_l = (unsigned short *)( (char *)mBufferLeft + mLockOffset );

        memcpy( dest_l, ptr1, len1 );
        DCFlushRange( dest_l, len1 );
    } else {
        src    = (unsigned short *)ptr1;
        dest_l = (unsigned short *)( (char *)mBufferLeft + mLockOffset / 2 );
        dest_r = (unsigned short *)( (char *)mBufferRight + mLockOffset / 2 );

        for ( i = 0; i < len1 / 4; i++ ) {
            dest_l[i] = *src++;
            dest_r[i] = *src++;
        }

        DCFlushRange( dest_l, len1 / 2 );
        DCFlushRange( dest_r, len1 / 2 );
    }

    return FMOD_OK;
} // 0x80484650

/*
====================
OutputRevolution::getNumDriversCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::getNumDriversCallback( FMOD_OUTPUT_STATE *output_state, int *numdrivers ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->getNumDrivers( numdrivers );
} // 0x804847C8

/*
====================
OutputRevolution::getDriverNameCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::getDriverNameCallback( FMOD_OUTPUT_STATE *output_state, int id, char *name,
                                                                int namelen ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->getDriverName( id, name, namelen );
} // 0x804847D8

/*
====================
OutputRevolution::initexCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::initexCallback( FMOD_OUTPUT_STATE *output_state, int selecteddriver,
                                                         FMOD_INITFLAGS flags, int *outputrate,
                                                         int outputchannels, FMOD_SOUND_FORMAT *outputformat,
                                                         FMOD_SPEAKERMODE *speakermode, int dspbufferlength,
                                                         int dspnumbuffers, int max2dchannels,
                                                         int max3dchannels, void *extradriverdata ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->initex( selecteddriver, flags, outputrate, outputchannels, outputformat, speakermode,
                       dspbufferlength, dspnumbuffers, max2dchannels, max3dchannels, extradriverdata );
} // 0x80484840

/*
====================
OutputRevolution::closeCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::closeCallback( FMOD_OUTPUT_STATE *output_state ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->close();
} // 0x80484894

/*
====================
OutputRevolution::startCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::startCallback( FMOD_OUTPUT_STATE *output_state ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->start();
} // 0x804848A4

/*
====================
OutputRevolution::stopCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::stopCallback( FMOD_OUTPUT_STATE *output_state ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->stop();
} // 0x804848B4

/*
====================
OutputRevolution::updateCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::updateCallback( FMOD_OUTPUT_STATE *output_state ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->update();
} // 0x804848C4

/*
====================
OutputRevolution::createSampleCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::createSampleCallback( FMOD_OUTPUT_STATE *output_state, FMOD_MODE mode,
                                                               FMOD_CODEC_WAVEFORMAT *waveformat, Sample **sample ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->createSample( mode, waveformat, sample );
} // 0x804848D4

/*
====================
OutputRevolution::getHandleCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::getHandleCallback( FMOD_OUTPUT_STATE *output_state, void **handle ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->getHandle( handle );
} // 0x804848E4

/*
====================
OutputRevolution::setReverbPropertiesCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::setReverbPropertiesCallback( FMOD_OUTPUT_STATE *output_state,
                                                                      const FMOD_REVERB_PROPERTIES *prop ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->setReverbProperties( prop );
} // 0x804848EC

/*
====================
OutputRevolution::getSoundRAMCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::getSoundRAMCallback( FMOD_OUTPUT_STATE *output_state, int *currentalloced,
                                                              int *maxalloced, int *total ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->getSoundRAM( currentalloced, maxalloced, total );
} // 0x804848FC

/*
====================
OutputRevolution::getPositionCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::getPositionCallback( FMOD_OUTPUT_STATE *output_state, unsigned int *pcm ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->getPosition( pcm );
} // 0x80484904

/*
====================
OutputRevolution::lockCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::lockCallback( FMOD_OUTPUT_STATE *output_state, unsigned int offset,
                                                       unsigned int length, void **ptr1, void **ptr2,
                                                       unsigned int *len1, unsigned int *len2 ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->lock( offset, length, ptr1, ptr2, len1, len2 );
} // 0x80484944

/*
====================
OutputRevolution::unlockCallback
====================
*/
FMOD_RESULT F_CALLBACK OutputRevolution::unlockCallback( FMOD_OUTPUT_STATE *output_state, void *ptr1, void *ptr2,
                                                         unsigned int len1, unsigned int len2 ) {
    OutputRevolution *gc = (OutputRevolution *)output_state;

    return gc->unlock( ptr1, ptr2, len1, len2 );
} // 0x80484954

} // namespace FMOD

using namespace FMOD;

/*
====================
FMOD_Wii_Controller_SpeakerOnCallback

A Wii Remote's speaker has been switched on: starts it playing.
====================
*/
static void FMOD_Wii_Controller_SpeakerOnCallback( long chan, long result ) {
    if ( result == WPAD_ERR_OK ) {
        WPADControlSpeaker( chan, WPAD_SPEAKER_PLAY, OutputRevolution::controllerSpeakerCallback );
    }
} // 0x80484964

/*
====================
FMOD_Wii_Controller_Command

Switches a Wii Remote's speaker on or off, or mutes or unmutes it. The last on or off command is kept, so
that a speaker that changes state while the other command is in progress is put back.
====================
*/
FMOD_RESULT F_API FMOD_Wii_Controller_Command( int controller, FMOD_WII_CONTROLLER_CMD command ) {
    switch ( command ) {
        case FMOD_WII_CONTROLLER_CMD_SPEAKER_ON: {
            OutputRevolution::mLastControllerCommand[controller] = FMOD_WII_CONTROLLER_CMD_SPEAKER_ON;
            WPADControlSpeaker( controller, WPAD_SPEAKER_ON, FMOD_Wii_Controller_SpeakerOnCallback );
            break;
        }
        case FMOD_WII_CONTROLLER_CMD_SPEAKER_OFF: {
            OutputRevolution::mLastControllerCommand[controller] = FMOD_WII_CONTROLLER_CMD_SPEAKER_OFF;
            WPADControlSpeaker( controller, WPAD_SPEAKER_OFF, OutputRevolution::controllerSpeakerOffCallback );
            break;
        }
        case FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE: {
            WPADControlSpeaker( controller, WPAD_SPEAKER_MUTE, OutputRevolution::controllerSpeakerMuteCallback );
            break;
        }
        case FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE: {
            WPADControlSpeaker( controller, WPAD_SPEAKER_UNMUTE, OutputRevolution::controllerSpeakerUnmuteCallback );
            break;
        }
    }

    return FMOD_OK;
} // 0x80484980
