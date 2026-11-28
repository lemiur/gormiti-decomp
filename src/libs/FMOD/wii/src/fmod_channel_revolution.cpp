// Parked: 24/26 exact; setPosition (register colouring of the seek clamp) and getPosition (one
// unreachable branch after the ADPCM rounding) are not.
/*
 * fmod_channel_revolution.cpp: FMOD::ChannelRevolution, the Wii (Revolution) hardware channel: one AX
 * voice per channel, mixed by the MIX library onto the TV and the Wii Remote speakers. Starting,
 * stopping and seeking are deferred to the AX frame callback (OutputRevolution), which calls
 * reallyStart, reallyStop and reallySetPosition. Reconstructed from retail with the names, locals and
 * line table of the Gormiti DWARF (fmod_channel_revolution.cpp); no reference source exists.
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_channel_revolution.obj)

#include <string.h>

#include <revolution/ax.h>
#include <revolution/mix.h>
#include <revolution/os.h>

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_channelgroupi.h>
#include <libs/FMOD/src/fmod_channeli.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_soundgroupi.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <libs/FMOD/wii/src/fmod_channel_revolution.h>
#include <libs/FMOD/wii/src/fmod_codec_gcadpcm.h>
#include <libs/FMOD/wii/src/fmod_output_revolution.h>
#include <libs/FMOD/wii/src/fmod_sample_revolution.h>
#include <libs/FMOD/wii/src/fmodwii.h>

namespace FMOD {

int FMOD_OutputGC_DbTable[256] = {
    -960, -481, -421, -385, -360, -341, -325, -312, -300, -290, -281, -273, -265, -258, -252, -246,
    -240, -235, -230, -225, -221, -216, -212, -208, -205, -201, -198, -195, -191, -188, -185, -183,
    -180, -177, -175, -172, -170, -167, -165, -163, -160, -158, -156, -154, -152, -150, -148, -146,
    -145, -143, -141, -139, -138, -136, -134, -133, -131, -130, -128, -127, -125, -124, -122, -121,
    -120, -118, -117, -116, -114, -113, -112, -111, -109, -108, -107, -106, -105, -104, -102, -101,
    -100, -99, -98, -97, -96, -95, -94, -93, -92, -91, -90, -89, -88, -87, -86, -85,
    -84, -83, -83, -82, -81, -80, -79, -78, -77, -77, -76, -75, -74, -73, -73, -72,
    -71, -70, -69, -69, -68, -67, -66, -66, -65, -64, -64, -63, -62, -61, -61, -60,
    -59, -59, -58, -57, -57, -56, -55, -55, -54, -53, -53, -52, -52, -51, -50, -50,
    -49, -49, -48, -47, -47, -46, -46, -45, -44, -44, -43, -43, -42, -42, -41, -41,
    -40, -39, -39, -38, -38, -37, -37, -36, -36, -35, -35, -34, -34, -33, -33, -32,
    -32, -31, -31, -30, -30, -29, -29, -28, -28, -27, -27, -26, -26, -26, -25, -25,
    -24, -24, -23, -23, -22, -22, -21, -21, -21, -20, -20, -19, -19, -18, -18, -18,
    -17, -17, -16, -16, -16, -15, -15, -14, -14, -14, -13, -13, -12, -12, -12, -11,
    -11, -10, -10, -10, -9, -9, -8, -8, -8, -7, -7, -7, -6, -6, -5, -5,
    -5, -4, -4, -4, -3, -3, -3, -2, -2, -2, -1, -1, -1, 0, 0, 0
};

// The MIX attenuation of a silent voice, -96.0 dB (name invented).
#define MIX_VOLUME_SILENT   ( -960 )

// The AX frame callback reads the voice, so it is changed only with interrupts disabled, and only while
// the channel still has one. The DWARF puts each expansion on one source line, with a block of its own
// holding a local `bool enable` (macro names invented).
#define FMOD_REVOLUTION_VOICE_LOCK      { bool enable = OSDisableInterrupts(); if ( mVoice ) {
#define FMOD_REVOLUTION_VOICE_UNLOCK    } OSRestoreInterrupts( enable ); }

/*
====================
ChannelRevolution::ChannelRevolution
====================
*/
ChannelRevolution::ChannelRevolution() {
    mVoice              = NULL;
    mVoiceDropped       = false;
    mStartPending       = false;
    mSetPositionPending = false;
    mAUXALevel          = 0;
    mAUXBLevel          = 0;
    mAUXCLevel          = 0;
    mLPFCutoff          = -1;
} // 0x8047E524

/*
====================
ChannelRevolution::init

Acquires the channel's AX voice (a missing voice is fatal) and gives it a silent remote mix.
The original passes MIX_VOLUME_SILENT as the MIXRmtSetVolumes mode too.
====================
*/
FMOD_RESULT ChannelRevolution::init( int index, SystemI *system, Output *output, DSPI *dspmixtarget ) {
    FMOD_RESULT result;

    result = ChannelReal::init( index, system, output, dspmixtarget );
    if ( result != FMOD_OK ) {
        return result;
    }

    mOutput                 = (OutputRevolution *)output;
    mVoiceDropped           = false;
    mControllerSpeaker      = 0;
    mLastControllerSpeaker  = 0;
    mLastVolume             = 0;
    mLastPan                = 0;
    mLastFBPan              = 0;
    mLastFrequency          = 0;
    mPaused                 = false;

    mVoice = AXAcquireVoice( 15, droppedVoiceCallback, (u32)this );
    if ( !mVoice ) {
#line 127
        OSPanic( __FILE__, __LINE__, "Couldn't aquire voice\n" );
    }

    MIXInitChannel( mVoice, 0, 0, 0, 0, 0, 64, 127, 0 );
    MIXRmtSetVolumes( mVoice, MIX_VOLUME_SILENT, MIX_VOLUME_SILENT, MIX_VOLUME_SILENT, MIX_VOLUME_SILENT,
                      MIX_VOLUME_SILENT, MIX_VOLUME_SILENT, MIX_VOLUME_SILENT, MIX_VOLUME_SILENT,
                      MIX_VOLUME_SILENT );

    return FMOD_OK;
} // 0x8047E588

/*
====================
ChannelRevolution::alloc

Points the voice at the channel's sample: the AX addresses of the data, the loop and the end (in
nibbles for DSP-ADPCM, in samples for PCM), the sample-rate converter, the ADPCM decoder state from
the codec's headers, then resets the mix. The getBytesFromSamples result is checked but its byte count
is not used (its argument and output are not recoverable: invented).
====================
*/
FMOD_RESULT ChannelRevolution::alloc() {
    FMOD_RESULT       result;
    SampleRevolution *sample;
    AXPBADDR          addr;
    AXPBSRC           src;
    int               offset;
    unsigned int      loopstart, loopend, srcBits, loopaddress, endaddress;

    mControllerSpeaker      = 0;
    mLastControllerSpeaker  = 0;
    mLastVolume             = 0;
    mLastPan                = 0;
    mLastFBPan              = 0;
    mLastFrequency          = 0;
    mPaused                 = false;
    mStartPending           = false;
    mStopPending            = false;

    sample = (SampleRevolution *)mSound;
    if ( !sample ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    sample->mChannelRevolution = this;

    result = sample->getBytesFromSamples( sample->mLength, &endaddress );
    if ( result != FMOD_OK ) {
        return result;
    }

    loopstart = sample->mLoopStart;
    loopend   = sample->mLoopStart + sample->mLoopLength;
    if ( sample->mFormat == FMOD_SOUND_FORMAT_PCM16 ) {
        loopstart *= 2;
        loopend   *= 2;
    }

    offset = OSCachedToPhysical( sample->mBuffer );

    if ( sample->mFormat == FMOD_SOUND_FORMAT_GCADPCM ) {
        offset <<= 1;

        loopend   = ( ( loopend - 1 ) / 14 ) * 16 + ( ( loopend - 1 ) % 14 ) + 2;
        loopstart = ( loopstart / 14 ) * 16 + ( loopstart % 14 ) + 2;
        endaddress = offset + loopend;

        if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
            loopaddress = offset + loopstart;
        } else {
            loopaddress = mOutput->mZeroBufAddr * 2 + 2;
        }

        offset += 2;
    } else if ( sample->mFormat == FMOD_SOUND_FORMAT_PCM16 ) {
        offset >>= 1;

        endaddress = offset + ( loopend / 2 ) - 1;

        if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
            loopaddress = offset + ( loopstart / 2 );
        } else {
            loopaddress = mOutput->mZeroBufAddr / 2;
        }
    } else if ( sample->mFormat == FMOD_SOUND_FORMAT_PCM8 ) {
        endaddress = offset + loopend - 1;

        if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
            loopaddress = offset + loopstart;
        } else {
            loopaddress = mOutput->mZeroBufAddr;
        }
    } else {
        return FMOD_ERR_FORMAT;
    }

    if ( sample->mFormat == FMOD_SOUND_FORMAT_GCADPCM ) {
        addr.format = AX_SAMPLE_FORMAT_DSP_ADPCM;
    } else if ( sample->mFormat & FMOD_SOUND_FORMAT_PCM16 ) {    // the original tests a bit here; only
                                                                // PCM16 and PCM8 are left, so it works
        addr.format = AX_SAMPLE_FORMAT_PCM_S16;

        // The voice is written directly: the SDK has no call for the gain alone.
        FMOD_REVOLUTION_VOICE_LOCK
            AXVPB *voice = mVoice;

            voice->pb.adpcm.gain = 0x800;   // unity gain for 16-bit PCM
            voice->sync |= AX_PBSYNC_ADPCM;
        FMOD_REVOLUTION_VOICE_UNLOCK
    } else if ( sample->mFormat == FMOD_SOUND_FORMAT_PCM8 ) {
        addr.format = AX_SAMPLE_FORMAT_PCM_S8;

        FMOD_REVOLUTION_VOICE_LOCK
            AXVPB *voice = mVoice;

            voice->pb.adpcm.gain = 0x100;   // unity gain for 8-bit PCM
            voice->sync |= AX_PBSYNC_ADPCM;
        FMOD_REVOLUTION_VOICE_UNLOCK
    }

    addr.currentAddressHi = offset >> 16;
    addr.currentAddressLo = offset;
    if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
        addr.loopFlag = 1;
    } else {
        addr.loopFlag = 0;
    }
    addr.loopAddressHi = loopaddress >> 16;
    addr.loopAddressLo = loopaddress;
    addr.endAddressHi  = endaddress >> 16;
    addr.endAddressLo  = endaddress;

    FMOD_REVOLUTION_VOICE_LOCK
        AXSetVoiceAddr( mVoice, &addr );
    FMOD_REVOLUTION_VOICE_UNLOCK

    srcBits = (unsigned int)( 65536.0f * ( sample->mDefaultFrequency / AX_SAMPLE_RATE ) );
    src.ratioHi             = srcBits >> 16;
    src.ratioLo             = srcBits;
    src.currentAddressFrac  = 0;
    src.last_samples[0]     = 0;
    src.last_samples[1]     = 0;
    src.last_samples[2]     = 0;
    src.last_samples[3]     = 0;

    FMOD_REVOLUTION_VOICE_LOCK
        AXSetVoiceSrcType( mVoice, AX_SRC_TYPE_LINEAR );
        AXSetVoiceSrc( mVoice, &src );
    FMOD_REVOLUTION_VOICE_UNLOCK

    if ( sample->mFormat == FMOD_SOUND_FORMAT_GCADPCM ) {
        AXPBADPCM          a;
        AXPBADPCMLOOP      al;
        FMOD_GCADPCMINFO  *hdr;
        FMOD_GCADPCMINFO **info;

        if ( sample->mSubSoundParent ) {
            info = (FMOD_GCADPCMINFO **)sample->mSubSoundParent->mCodec->plugindata;
        } else {
            info = (FMOD_GCADPCMINFO **)sample->mCodec->plugindata;
        }

        if ( sample->mSubSoundParent && ( sample->mMode & FMOD_CREATESTREAM ) ) {
            FMOD_CODEC_WAVEFORMAT waveformat;

            sample->mSubSoundParent->mCodec->mDescription.getwaveformat( sample->mSubSoundParent->mCodec,
                sample->mSubSoundParent->mSubSoundIndex, &waveformat );

            hdr = info[sample->mSubSoundParent->mSubSoundIndex] + ( mSubChannelIndex % waveformat.channels );
        } else {
            hdr = info[sample->mSubSoundIndex] + mSubChannelIndex;
        }

        memcpy( &a, hdr, sizeof( AXPBADPCM ) );
        memcpy( &al, &hdr->loop_pred_scale, sizeof( AXPBADPCMLOOP ) );

        FMOD_REVOLUTION_VOICE_LOCK
            AXSetVoiceAdpcm( mVoice, &a );
        FMOD_REVOLUTION_VOICE_UNLOCK

        if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
            FMOD_REVOLUTION_VOICE_LOCK
                AXSetVoiceAdpcmLoop( mVoice, &al );
            FMOD_REVOLUTION_VOICE_UNLOCK
        }
    }

    FMOD_REVOLUTION_VOICE_LOCK
        if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
            AXSetVoiceType( mVoice, AX_VOICE_STREAM );
        } else {
            AXSetVoiceType( mVoice, AX_VOICE_NORMAL );
        }

        mStartPosition = *(unsigned int *)&mVoice->pb.addr.currentAddressHi;
    FMOD_REVOLUTION_VOICE_UNLOCK

    MIXResetControls( mVoice );

    setLowPassFilter( -1 );

    AXSetVoiceRmtOn( mVoice, 0 );

    MIXSetInput( mVoice, FMOD_OutputGC_DbTable[0] );
    MIXSetAuxA( mVoice, 0 );
    MIXSetAuxB( mVoice, 0 );
    MIXSetAuxC( mVoice, 0 );

    return FMOD_OK;
} // 0x8047E694

/*
====================
ChannelRevolution::close
====================
*/
FMOD_RESULT ChannelRevolution::close() {
    MIXReleaseChannel( mVoice );
    AXFreeVoice( mVoice );
    mVoice = NULL;

    return FMOD_OK;
} // 0x8047ECF4

/*
====================
ChannelRevolution::setControllerSpeaker

Routes the voice to the Wii Remote speakers in speaker (and keeps or mutes it on the TV). With
OutputRevolution::mControllerSpeakerMuteIfNoSound, a remote's speaker is unmuted while at least one
channel plays on it and muted when the last one leaves. The controller parameter is not used.
====================
*/
FMOD_RESULT ChannelRevolution::setControllerSpeaker( unsigned int speaker, int controller ) {
    mControllerSpeaker = speaker;

    if ( speaker ) {
        if ( !( speaker & FMOD_WII_CONTROLLERSPEAKER_TV ) ) {
            MIXSetFader( mVoice, FMOD_OutputGC_DbTable[0] );
        }

        AXSetVoiceRmtOn( mVoice, 1 );

        if ( OutputRevolution::mControllerSpeakerMuteIfNoSound ) {
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
                OutputRevolution::mControllerSpeakerUnPausedChannels[0] |= ( 1 << mIndex );
                FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
                OutputRevolution::mControllerSpeakerUnPausedChannels[1] |= ( 1 << mIndex );
                FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
                OutputRevolution::mControllerSpeakerUnPausedChannels[2] |= ( 1 << mIndex );
                FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
                OutputRevolution::mControllerSpeakerUnPausedChannels[3] |= ( 1 << mIndex );
                FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
            }

            if ( ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) &&
                 !( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[0]++;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[0] - 1 == 0 ) {   // the first channel on it
                    FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                }
            }
            if ( ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) &&
                 !( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[1]++;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[1] - 1 == 0 ) {   // the first channel on it
                    FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                }
            }
            if ( ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) &&
                 !( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[2]++;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[2] - 1 == 0 ) {   // the first channel on it
                    FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                }
            }
            if ( ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) &&
                 !( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[3]++;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[3] - 1 == 0 ) {   // the first channel on it
                    FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                }
            }

            if ( ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) &&
                 !( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[0]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[0] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[0] = 0;
                    FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
            if ( ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) &&
                 !( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[1]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[1] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[1] = 0;
                    FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
            if ( ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) &&
                 !( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[2]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[2] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[2] = 0;
                    FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
            if ( ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) &&
                 !( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) ) {
                OutputRevolution::mControllerSpeakerPlayingCount[3]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[3] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[3] = 0;
                    FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
        }

        {   // the DWARF gives the four volumes a block of their own
            int controllerVolume0 = FMOD_OutputGC_DbTable[0];
            int controllerVolume1 = FMOD_OutputGC_DbTable[0];
            int controllerVolume2 = FMOD_OutputGC_DbTable[0];
            int controllerVolume3 = FMOD_OutputGC_DbTable[0];

            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
                controllerVolume0 = mVolume;
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
                controllerVolume1 = mVolume;
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
                controllerVolume2 = mVolume;
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
                controllerVolume3 = mVolume;
            }

            MIXRmtSetVolumes( mVoice, 0, controllerVolume0, controllerVolume1, controllerVolume2, controllerVolume3,
                              FMOD_OutputGC_DbTable[0], FMOD_OutputGC_DbTable[0], FMOD_OutputGC_DbTable[0],
                              FMOD_OutputGC_DbTable[0] );
        }
    } else {
        MIXSetFader( mVoice, 0 );
        AXSetVoiceRmtOn( mVoice, 0 );
        MIXSetInput( mVoice, mVolume );

        if ( OutputRevolution::mControllerSpeakerMuteIfNoSound ) {
            if ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[0]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[0] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[0] = 0;
                    FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
            if ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[1]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[1] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[1] = 0;
                    FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
            if ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[2]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[2] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[2] = 0;
                    FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
            if ( mLastControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[3]--;
                if ( OutputRevolution::mControllerSpeakerPlayingCount[3] <= 0 ) {
                    OutputRevolution::mControllerSpeakerPlayingCount[3] = 0;
                    FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                }
            }
        }
    }

    mLastControllerSpeaker = mControllerSpeaker;

    return FMOD_OK;
} // 0x8047ED38

/*
====================
ChannelRevolution::start

Starts the voice at the next AX frame (reallyStart).
====================
*/
FMOD_RESULT ChannelRevolution::start() {
    mStartPending = true;
    mStopPending  = false;

    return FMOD_OK;
} // 0x8047F204

/*
====================
ChannelRevolution::reallyStart

Called from the AX frame callback: unless the channel is paused, starts the voice with its volumes,
except while it plays the output's silent buffer.
====================
*/
FMOD_RESULT ChannelRevolution::reallyStart() {
    if ( !( mFlags & CHANNELREAL_FLAG_0x80 ) && !( mFlags & CHANNELREAL_FLAG_PAUSED ) ) {
        unsigned int currentpos;

        FMOD_REVOLUTION_VOICE_LOCK
            currentpos = *(unsigned int *)&mVoice->pb.addr.currentAddressHi;
            if ( mVoice->pb.addr.format == AX_SAMPLE_FORMAT_DSP_ADPCM ) {
                currentpos /= 2;
            } else if ( mVoice->pb.addr.format == AX_SAMPLE_FORMAT_PCM_S16 ) {
                currentpos *= 2;
            }
        FMOD_REVOLUTION_VOICE_UNLOCK

        if ( currentpos < mOutput->mZeroBufAddr || currentpos > mOutput->mZeroBufAddr + 256 ) {
            if ( mControllerSpeaker ) {
                int controllerVolume0 = FMOD_OutputGC_DbTable[0];
                int controllerVolume1 = FMOD_OutputGC_DbTable[0];
                int controllerVolume2 = FMOD_OutputGC_DbTable[0];
                int controllerVolume3 = FMOD_OutputGC_DbTable[0];

                if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
                    controllerVolume0 = mVolume;
                }
                if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
                    controllerVolume1 = mVolume;
                }
                if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
                    controllerVolume2 = mVolume;
                }
                if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
                    controllerVolume3 = mVolume;
                }

                MIXRmtSetVolumes( mVoice, 0, controllerVolume0, controllerVolume1, controllerVolume2,
                                  controllerVolume3, FMOD_OutputGC_DbTable[0], FMOD_OutputGC_DbTable[0],
                                  FMOD_OutputGC_DbTable[0], FMOD_OutputGC_DbTable[0] );
            }

            MIXSetInput( mVoice, mVolume );
            AXSetVoiceState( mVoice, AX_VOICE_RUN );
        }

        mStartPending = false;
    }

    return FMOD_OK;
} // 0x8047F21C

/*
====================
ChannelRevolution::stop

Stops the voice at the next AX frame (reallyStop).
====================
*/
FMOD_RESULT ChannelRevolution::stop() {
    mSetPositionPending = false;
    mStartPending       = false;
    mStopPending        = true;

    return FMOD_OK;
} // 0x8047F354

/*
====================
ChannelRevolution::reallyStop

Called from the AX frame callback: stops the voice. Unless the channel is paused, it also leaves the
Wii Remote speakers it played on (muting a speaker no channel plays on any more) and drops its filter.
====================
*/
FMOD_RESULT ChannelRevolution::reallyStop() {
    bool paused;

    getPaused( &paused );

    if ( OutputRevolution::mControllerSpeakerMuteIfNoSound && !paused ) {
        if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
            OutputRevolution::mControllerSpeakerPlayingCount[0]--;
            if ( OutputRevolution::mControllerSpeakerPlayingCount[0] <= 0 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[0] = 0;
                FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }

            OutputRevolution::mControllerSpeakerUnPausedChannels[0] &= ~( 1 << mIndex );
            if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[0] ) {
                FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }
        }
        if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
            OutputRevolution::mControllerSpeakerPlayingCount[1]--;
            if ( OutputRevolution::mControllerSpeakerPlayingCount[1] <= 0 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[1] = 0;
                FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }

            OutputRevolution::mControllerSpeakerUnPausedChannels[1] &= ~( 1 << mIndex );
            if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[1] ) {
                FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }
        }
        if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
            OutputRevolution::mControllerSpeakerPlayingCount[2]--;
            if ( OutputRevolution::mControllerSpeakerPlayingCount[2] <= 0 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[2] = 0;
                FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }

            OutputRevolution::mControllerSpeakerUnPausedChannels[2] &= ~( 1 << mIndex );
            if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[2] ) {
                FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }
        }
        if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
            OutputRevolution::mControllerSpeakerPlayingCount[3]--;
            if ( OutputRevolution::mControllerSpeakerPlayingCount[3] <= 0 ) {
                OutputRevolution::mControllerSpeakerPlayingCount[3] = 0;
                FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }

            OutputRevolution::mControllerSpeakerUnPausedChannels[3] &= ~( 1 << mIndex );
            if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[3] ) {
                FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
            }
        }
    }

    if ( !paused ) {
        setLowPassFilter( -1 );

        mControllerSpeaker     = 0;
        mLastControllerSpeaker = 0;
    }

    mStopPending = false;

    AXSetVoiceState( mVoice, AX_VOICE_STOP );

    return FMOD_OK;
} // 0x8047F370

/*
====================
ChannelRevolution::setVolume

Scales volume by the channel's occlusion, 3D, group, input-mix, fade and sound-group volumes and sets
the voice's MIX input (and its Wii Remote volumes) from the dB table.
====================
*/
FMOD_RESULT ChannelRevolution::setVolume( float volume ) {
    if ( !mVoice ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( mParent ) {
        if ( mParent->mFlags & CHANNELI_FLAG_0x8 ) {
            volume = 0;
        } else {
            volume *= 1.0f - mParent->mDirectOcclusion;
            volume *= 1.0f - mParent->mUserDirectOcclusion;
            volume *= mParent->mChannelGroup->mRealDirectOcclusionVolume;
            volume *= ( 1.0f - mParent->m3DPanLevel ) + ( mParent->mVolume3D * mParent->m3DPanLevel );
            volume *= ( 1.0f - mParent->m3DPanLevel ) + ( mParent->mConeVolume3D * mParent->m3DPanLevel );
            volume *= mParent->mChannelGroup->mRealVolume;
            volume *= mParent->mInputMix[mSubChannelIndex];
            volume *= mParent->mFadeVolume;
        }
    }

    if ( mSound && mSound->mSoundGroup ) {
        volume *= mSound->mSoundGroup->mVolume;
    }

    if ( volume > 1.0f ) {
        volume = 1.0f;
    }

    mVolume = FMOD_OutputGC_DbTable[(int)( volume * 255.0f )];

    if ( mVolume != mLastVolume ) {
        if ( mControllerSpeaker ) {
            int controllerVolume0 = FMOD_OutputGC_DbTable[0];
            int controllerVolume1 = FMOD_OutputGC_DbTable[0];
            int controllerVolume2 = FMOD_OutputGC_DbTable[0];
            int controllerVolume3 = FMOD_OutputGC_DbTable[0];

            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
                controllerVolume0 = mVolume;
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
                controllerVolume1 = mVolume;
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
                controllerVolume2 = mVolume;
            }
            if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
                controllerVolume3 = mVolume;
            }

            MIXRmtSetVolumes( mVoice, 0, controllerVolume0, controllerVolume1, controllerVolume2, controllerVolume3,
                              FMOD_OutputGC_DbTable[0], FMOD_OutputGC_DbTable[0], FMOD_OutputGC_DbTable[0],
                              FMOD_OutputGC_DbTable[0] );
        }

        MIXSetInput( mVoice, mVolume );
    }

    mLastVolume = mVolume;

    return FMOD_OK;
} // 0x8047F5A4

/*
====================
ChannelRevolution::setFrequency

Scales frequency by the channel's 3D and group pitch and sets the voice's sample-rate ratio (at most 4).
====================
*/
FMOD_RESULT ChannelRevolution::setFrequency( float frequency ) {
    if ( mVoice ) {
        float srcBits;

        if ( mParent ) {
            frequency *= ( 1.0f - mParent->m3DPanLevel ) + ( mParent->mPitch3D * mParent->m3DPanLevel );
            frequency *= mParent->mChannelGroup->mRealPitch;
        }

        if ( frequency != mLastFrequency ) {
            srcBits = frequency / AX_SAMPLE_RATE;
            if ( srcBits >= 4.0f ) {
                srcBits = 4.0f;
            }

            FMOD_REVOLUTION_VOICE_LOCK
                AXSetVoiceSrcRatio( mVoice, srcBits );
            FMOD_REVOLUTION_VOICE_UNLOCK
        }

        mLastFrequency = frequency;
    }

    return FMOD_OK;
} // 0x8047F75C

/*
====================
ChannelRevolution::setPan

Sets the voice's MIX pan (0 to 127) and, in Pro Logic mode, its front/back pan.
====================
*/
FMOD_RESULT ChannelRevolution::setPan( float pan, float fbpan ) {
    if ( mVoice ) {
        float gain;

        if ( pan != mLastPan ) {
            gain = 63.5 * ( 1.0f + pan );
            MIXSetPan( mVoice, (int)( gain + 0.5f ) );
        }

        mLastPan = pan;

        if ( fbpan != mLastFBPan && mSystem->mSpeakerMode == FMOD_SPEAKERMODE_PROLOGIC ) {
            gain = 63.5 * ( 1.0f + fbpan );
            MIXSetSPan( mVoice, (int)( gain + 0.5f ) );
        }

        mLastFBPan = fbpan;
    }

    return FMOD_OK;
} // 0x8047F850

/*
====================
ChannelRevolution::setPaused

Pausing stops the voice and leaves the Wii Remote speakers it plays on (muting those no unpaused channel
plays on); unpausing rejoins them and starts the voice again.
====================
*/
FMOD_RESULT ChannelRevolution::setPaused( bool paused ) {
    if ( mVoice ) {
        ChannelReal::setPaused( paused );

        if ( paused != mPaused ) {
            if ( paused ) {
                if ( OutputRevolution::mControllerSpeakerMuteIfNoSound ) {
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[0] &= ~( 1 << mIndex );
                        if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[0] ) {
                            FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                        }
                    }
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[1] &= ~( 1 << mIndex );
                        if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[1] ) {
                            FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                        }
                    }
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[2] &= ~( 1 << mIndex );
                        if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[2] ) {
                            FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                        }
                    }
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[3] &= ~( 1 << mIndex );
                        if ( !OutputRevolution::mControllerSpeakerUnPausedChannels[3] ) {
                            FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE );
                        }
                    }
                }

                stop();
            } else {
                if ( OutputRevolution::mControllerSpeakerMuteIfNoSound ) {
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE0 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[0] |= ( 1 << mIndex );
                        FMOD_Wii_Controller_Command( 0, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                    }
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE1 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[1] |= ( 1 << mIndex );
                        FMOD_Wii_Controller_Command( 1, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                    }
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE2 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[2] |= ( 1 << mIndex );
                        FMOD_Wii_Controller_Command( 2, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                    }
                    if ( mControllerSpeaker & FMOD_WII_CONTROLLERSPEAKER_REMOTE3 ) {
                        OutputRevolution::mControllerSpeakerUnPausedChannels[3] |= ( 1 << mIndex );
                        FMOD_Wii_Controller_Command( 3, FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE );
                    }
                }

                start();
            }
        }

        mPaused = paused;
    }

    return FMOD_OK;
} // 0x8047F944

/*
====================
ChannelRevolution::setPosition

Converts position to samples and seeks the voice there at the next AX frame (reallySetPosition), at
most to the end of the data. Wall (register): retail loads mStartPosition straight into the sum's
register and the end address into r0. For DSP-ADPCM, position arrives as a nibble address: each 8-byte frame
holds 2 header nibbles and 14 samples.
====================
*/
FMOD_RESULT ChannelRevolution::setPosition( unsigned int position, unsigned int postype ) {
    unsigned int offset = position;
    unsigned int seekaddress;

    if ( mVoice->pb.addr.format == AX_SAMPLE_FORMAT_DSP_ADPCM ) {
        unsigned int tmp = position % 16;

        position = ( position / 16 ) * 14;
        if ( tmp ) {
            position += tmp - 2;
        }
    }

    if ( postype != FMOD_TIMEUNIT_PCM && postype != FMOD_TIMEUNIT_MS && postype != FMOD_TIMEUNIT_PCMBYTES ) {
        return FMOD_ERR_FORMAT;
    }

    if ( postype == FMOD_TIMEUNIT_PCM ) {
        offset = position;
    } else if ( postype == FMOD_TIMEUNIT_PCMBYTES ) {
        SoundI::getSamplesFromBytes( position, &offset, mParent ? mParent->mNumRealChannels : mSound->mChannels,
                                     mSound->mFormat );
    } else if ( postype == FMOD_TIMEUNIT_MS ) {
        offset = (unsigned int)( mSound->mDefaultFrequency * ( (float)position / 1000.0f ) );
    }

    position    = mStartPosition + offset;
    seekaddress = *(unsigned int *)&mVoice->pb.addr.endAddressHi;
    if ( position > seekaddress ) {
        position = seekaddress;
    }

    mSetPositionPending = true;
    mSeekAddress        = position;

    return FMOD_OK;
} // 0x8047FBB0

/*
====================
ChannelRevolution::reallySetPosition

Called from the AX frame callback: moves the voice to the seek address.
====================
*/
FMOD_RESULT ChannelRevolution::reallySetPosition() {
    FMOD_REVOLUTION_VOICE_LOCK
        AXSetVoiceCurrentAddr( mVoice, mSeekAddress );
    FMOD_REVOLUTION_VOICE_UNLOCK

    mSetPositionPending = false;

    return FMOD_OK;
} // 0x8047FDD8

/*
====================
ChannelRevolution::getPosition

The voice's position since its start, in postype units (0 while it plays the output's silent buffer);
a channel that has stopped reports the sound's length.
Wall (CFG): retail has a second, unreachable branch after the ADPCM rounding (an else arm or block
the reconstruction does not have).
====================
*/
FMOD_RESULT ChannelRevolution::getPosition( unsigned int *position, unsigned int postype ) {
    _AXVPB      *voice;
    unsigned int current_pos, offset = 0;
    bool         playing;

    if ( !position ) {
        return FMOD_OK;
    }

    *position = 0;

    if ( !mVoice || !mSound ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( postype != FMOD_TIMEUNIT_MS && postype != FMOD_TIMEUNIT_PCM && postype != FMOD_TIMEUNIT_PCMBYTES ) {
        return FMOD_ERR_FORMAT;
    }

    isPlaying( &playing, false );
    if ( !playing ) {
        mSound->getLength( position, FMOD_TIMEUNIT_PCM );
        return FMOD_OK;
    }

    voice = mVoice;

    FMOD_REVOLUTION_VOICE_LOCK
        current_pos = *(unsigned int *)&voice->pb.addr.currentAddressHi;
        offset = current_pos - mStartPosition;
    FMOD_REVOLUTION_VOICE_UNLOCK

    if ( voice->pb.addr.format == AX_SAMPLE_FORMAT_DSP_ADPCM ) {
        unsigned int tmp;

        current_pos /= 2;

        tmp = offset % 16;
        offset = ( offset / 16 ) * 14;
        offset = tmp ? offset + tmp - 2 : offset;
    } else if ( voice->pb.addr.format == AX_SAMPLE_FORMAT_PCM_S16 ) {
        current_pos *= 2;
    }

    if ( current_pos >= mOutput->mZeroBufAddr && current_pos <= mOutput->mZeroBufAddr + 256 ) {
        offset = 0;
    }

    if ( postype == FMOD_TIMEUNIT_PCM ) {
        *position = offset;
    } else if ( postype == FMOD_TIMEUNIT_PCMBYTES ) {
        SoundI::getBytesFromSamples( offset, position, mParent ? mParent->mNumRealChannels : mSound->mChannels,
                                     mSound->mFormat );
    } else if ( postype == FMOD_TIMEUNIT_MS ) {
        *position = (unsigned int)( (float)offset / mSound->mDefaultFrequency * 1000.0f );
    }

    return FMOD_OK;
} // 0x8047FE44

/*
====================
ChannelRevolution::isPlaying

A pending start or pause counts as playing; otherwise the voice plays until it stops or reaches the
output's silent buffer. A channel found stopped loses its playing flags.
The voice local is not in the DWARF (the body reads the voice through one register across the lock).
====================
*/
FMOD_RESULT ChannelRevolution::isPlaying( bool *isplaying, bool includethreadlatency ) {
    _AXVPB      *voice;
    unsigned int current_pos;

    if ( ( mFlags & CHANNELREAL_FLAG_0x10 ) || ( mFlags & CHANNELREAL_FLAG_PAUSED ) || mStartPending ) {
        if ( isplaying ) {
            *isplaying = true;
        }
        return FMOD_OK;
    }

    voice = mVoice;
    if ( voice ) {
        if ( voice->pb.state == AX_VOICE_STOP && !mStopPending ) {
            *isplaying = false;
        } else {
            FMOD_REVOLUTION_VOICE_LOCK
                current_pos = *(unsigned int *)&voice->pb.addr.currentAddressHi;
            FMOD_REVOLUTION_VOICE_UNLOCK

            if ( voice->pb.addr.format == AX_SAMPLE_FORMAT_DSP_ADPCM ) {
                current_pos /= 2;
            } else if ( voice->pb.addr.format == AX_SAMPLE_FORMAT_PCM_S16 ) {
                current_pos *= 2;
            }

            if ( current_pos >= mOutput->mZeroBufAddr && current_pos <= mOutput->mZeroBufAddr + 256 ) {
                *isplaying = false;
            } else {
                *isplaying = true;
            }
        }
    } else {
        *isplaying = false;
    }

    if ( !*isplaying ) {
        mFlags &= ~CHANNELREAL_FLAG_0x10;
        mFlags &= ~CHANNELREAL_FLAG_PLAYING;
    }

    return FMOD_OK;
} // 0x8048018C

/*
====================
ChannelRevolution::setReverbProperties

Sends the voice to the aux bus of each reverb instance in prop->Flags (instance 0 when none) at
prop->Room (-10000 to 0 mB, in 256 steps). Instance 2 is refused while aux B runs the effect of type 5.
====================
*/
FMOD_RESULT ChannelRevolution::setReverbProperties( const FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    int level;

    level = prop->Room;
    level += 10000;     // -10000 mB (silence) to 0 mB, as 0 to 256
    level /= 39;
    if ( level < 0 ) {
        level = 0;
    }
    if ( level > 255 ) {
        level = 255;
    }

    if ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE0 ) {
        MIXSetAuxA( mVoice, FMOD_OutputGC_DbTable[level] );
        mAUXALevel = prop->Room;
    }
    if ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE1 ) {
        MIXSetAuxB( mVoice, FMOD_OutputGC_DbTable[level] );
        mAUXBLevel = prop->Room;
    }
    if ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE2 ) {
        if ( OutputRevolution::mAUXBEffect.type == 5 ) {
            return FMOD_ERR_INVALID_PARAM;
        }
        MIXSetAuxC( mVoice, FMOD_OutputGC_DbTable[level] );
        mAUXCLevel = prop->Room;
    }
    if ( !( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE0 ) && !( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE1 ) &&
         !( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE2 ) ) {
        MIXSetAuxA( mVoice, FMOD_OutputGC_DbTable[level] );
        mAUXALevel = prop->Room;
    }

    return FMOD_OK;
} // 0x804802D8

/*
====================
ChannelRevolution::getReverbProperties

The original clears prop before it reads prop->Flags, so it always reports instance 0's level.
====================
*/
FMOD_RESULT ChannelRevolution::getReverbProperties( FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    if ( !prop ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    memset( prop, 0, sizeof( FMOD_REVERB_CHANNELPROPERTIES ) );

    if ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE0 ) {
        prop->Room = mAUXALevel;
    }
    if ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE1 ) {
        prop->Room = mAUXBLevel;
    }
    if ( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE2 ) {
        prop->Room = mAUXCLevel;
    }
    if ( !( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE0 ) && !( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE1 ) &&
         !( prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE2 ) ) {
        prop->Room = mAUXALevel;
    }

    return FMOD_OK;
} // 0x80480428

/*
====================
ChannelRevolution::setLowPassFilter

A cutoff of 0 or less turns the voice's low-pass filter off; otherwise sets it to cutoff Hz (at most 16000).
====================
*/
FMOD_RESULT ChannelRevolution::setLowPassFilter( int cutoff ) {
    AXPBLPF lpf;

    if ( mLPFCutoff == cutoff ) {
        return FMOD_OK;
    }

    if ( cutoff <= 0 ) {
        lpf.on  = 0;
        lpf.yn1 = 0;
        AXSetVoiceLpf( mVoice, &lpf );
        mLPFCutoff = -1;
    } else {
        lpf.on  = AX_PB_LPF_ON;
        lpf.yn1 = 0;
        if ( cutoff > 16000 ) {     // the highest cutoff AXGetLpfCoefs takes, in Hz
            cutoff = 16000;
        }
        AXGetLpfCoefs( cutoff, &lpf.a0, &lpf.b0 );

        if ( mLPFCutoff < 0 ) {
            AXSetVoiceLpf( mVoice, &lpf );
        } else {
            AXSetVoiceLpfCoefs( mVoice, lpf.a0, lpf.b0 );
        }

        mLPFCutoff = cutoff;
    }

    return FMOD_OK;
} // 0x804804E0

/*
====================
ChannelRevolution::setBiquadFilter
====================
*/
FMOD_RESULT ChannelRevolution::setBiquadFilter( bool active, unsigned short b0, unsigned short b1, unsigned short b2,
                                                unsigned short a1, unsigned short a2 ) {
    AXPBBIQUAD biquad;

    if ( mBiquadActive == active && mBiquadB0 == b0 && mBiquadB1 == b1 && mBiquadB2 == b2 && mBiquadA1 == a1 &&
         mBiquadA2 == a2 ) {
        return FMOD_OK;
    }

    if ( !active ) {
        biquad.on  = 0;
        biquad.xn1 = 0;
        biquad.xn2 = 0;
        biquad.yn1 = 0;
        biquad.yn2 = 0;
        biquad.b0  = 0;
        biquad.b1  = 0;
        biquad.b2  = 0;
        biquad.a1  = 0;
        biquad.a2  = 0;
        AXSetVoiceBiquad( mVoice, &biquad );

        mBiquadActive = false;
        mBiquadB0     = 0;
        mBiquadB1     = 0;
        mBiquadB2     = 0;
        mBiquadA1     = 0;
        mBiquadA2     = 0;
    } else {
        biquad.on  = AX_PB_BIQUAD_ON;
        biquad.xn1 = 0;
        biquad.xn2 = 0;
        biquad.yn1 = 0;
        biquad.yn2 = 0;
        biquad.b0  = b0;
        biquad.b1  = b1;
        biquad.b2  = b2;
        biquad.a1  = a1;
        biquad.a2  = a2;

        if ( !mBiquadActive ) {
            AXSetVoiceBiquad( mVoice, &biquad );
        } else {
            AXSetVoiceBiquadCoefs( mVoice, b0, b1, b2, a1, a2 );
        }

        mBiquadActive = true;
        mBiquadB0     = biquad.b0;
        mBiquadB1     = biquad.b1;
        mBiquadB2     = biquad.b2;
        mBiquadA1     = biquad.a1;
        mBiquadA2     = biquad.a2;
    }

    return FMOD_OK;
} // 0x804805B4

/*
====================
ChannelRevolution::setMode

When the mode turns looping on or off, points the voice's loop at the sample's loop start, or at the
output's silent buffer.
====================
*/
FMOD_RESULT ChannelRevolution::setMode( FMOD_MODE mode ) {
    SampleRevolution *sample;
    unsigned int      oldMode;

    oldMode = mMode;

    ChannelReal::setMode( mode );

    if ( ( oldMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) ) ||
         ( !( oldMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) ) && !( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) ) ) ) {
        return FMOD_OK;
    }

    sample = (SampleRevolution *)mSound;
    if ( !sample ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    FMOD_REVOLUTION_VOICE_LOCK
        AXPBADDR     addr;
        int          offset;
        unsigned int loopstart;
        unsigned int loopaddress = 0;

        addr = mVoice->pb.addr;

        loopstart = sample->mLoopStart;
        offset    = OSCachedToPhysical( sample->mBuffer );

        if ( sample->mFormat == FMOD_SOUND_FORMAT_GCADPCM ) {
            loopstart = ( loopstart / 14 ) * 16 + ( loopstart % 14 ) + 2;

            if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
                loopaddress = ( offset << 1 ) + loopstart;
            } else {
                loopaddress = mOutput->mZeroBufAddr * 2 + 2;
            }
        } else if ( sample->mFormat == FMOD_SOUND_FORMAT_PCM16 ) {
            if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
                loopaddress = ( offset >> 1 ) + ( loopstart / 2 );
            } else {
                loopaddress = mOutput->mZeroBufAddr / 2;
            }
        } else if ( sample->mFormat == FMOD_SOUND_FORMAT_PCM8 ) {
            if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
                loopaddress = offset + loopstart;
            } else {
                loopaddress = mOutput->mZeroBufAddr;
            }
        }

        if ( mMode & ( FMOD_LOOP_NORMAL | FMOD_LOOP_BIDI ) && mLoopCount ) {
            addr.loopFlag = 1;
        } else {
            addr.loopFlag = 0;
        }
        addr.loopAddressHi = loopaddress >> 16;
        addr.loopAddressLo = loopaddress;

        AXSetVoiceAddr( mVoice, &addr );
    FMOD_REVOLUTION_VOICE_UNLOCK

    return FMOD_OK;
} // 0x8048072C

/*
====================
ChannelRevolution::droppedVoiceCallback

AX calls this when it takes the voice from the channel; FMOD does nothing.
====================
*/
void ChannelRevolution::droppedVoiceCallback( void *voice ) {
} // 0x80480950

} // namespace FMOD

/*
====================
FMOD_Channel_SetControllerSpeaker
====================
*/
FMOD_RESULT F_API FMOD_Channel_SetControllerSpeaker( FMOD_CHANNEL *channel, unsigned int controller ) {
    FMOD_RESULT     result;
    FMOD::ChannelI *channeli;

    result = FMOD::ChannelI::validate( (FMOD::Channel *)channel, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( !channeli->mRealChannel[0] ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    result = channeli->setControllerSpeaker( controller, -1 );

    return result;
} // 0x80480954

/*
====================
FMOD_Channel_SetControllerSpeakerSubchannel
====================
*/
FMOD_RESULT F_API FMOD_Channel_SetControllerSpeakerSubchannel( FMOD_CHANNEL *channel, unsigned int controller,
                                                               int subchannel ) {
    FMOD_RESULT     result;
    FMOD::ChannelI *channeli;

    result = FMOD::ChannelI::validate( (FMOD::Channel *)channel, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( !channeli->mRealChannel[0] ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    result = channeli->setControllerSpeaker( controller, subchannel );

    return result;
} // 0x804809B4

