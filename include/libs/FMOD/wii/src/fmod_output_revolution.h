// Reference: SHSM include/fmod/fmod_output_revolution.h
/*
 * FMOD::OutputRevolution: the Wii (Revolution) output (fmod_output_revolution.cpp). FMOD mixes into a
 * polled ring buffer that two AX voices (left and right) play; the AX aux buses carry the reverb
 * effects, and the Wii Remote speakers are fed from the AX remote mix.
 * Layout: Gormiti DWARF (sibling.exe types OutputRevolution), size 0x3B4; it derives from OutputPolled
 * and has no vtable of its own in the target.
 */
#ifndef _FMOD_OUTPUT_REVOLUTION_H
#define _FMOD_OUTPUT_REVOLUTION_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codec.h>
#include <libs/FMOD/src/fmod_output_polled.h>
#include <libs/FMOD/src/fmod_thread.h>
#include <libs/FMOD/wii/src/fmodwii.h>
#include <revolution/axfx.h>
#include <revolution/wenc.h>

struct _AXVPB;

namespace FMOD {

class ChannelPool;
class ChannelRevolution;
class FMOD_OUTPUT_DESCRIPTION_EX;
class Sample;

extern unsigned int gRevolutionMainThreadID;   // the id of the thread that runs the main loop (Gormiti DWARF)
extern FMOD_OUTPUT_DESCRIPTION_EX gcoutput;    // the output's description, filled by getDescriptionEx

// The settings of one aux bus's reverb (Gormiti DWARF, size 0x18).
class ReverbSettings {
public:
    float   time;           // 0x00
    float   predelay;       // 0x04
    float   damping;        // 0x08
    int     coloration;     // 0x0C
    float   crosstalk;      // 0x10
    int     mix;            // 0x14
};

// The kinds of AuxEffect::type (names invented; values from OutputRevolution::setReverbProperties and
// shutdownEffect).
enum {
    AUXEFFECT_REVERBSTD     = 1,
    AUXEFFECT_REVERBHI      = 2,
    AUXEFFECT_REVERBHI_DPL2 = 5
};

// The reverb of one aux bus: the effect of whichever kind is in use (Gormiti DWARF, size 0x3F4).
class AuxEffect {
public:
    int                 type;           // 0x00
    AXFX_REVERBHI_DPL2  effect_dpl2;    // 0x04
    AXFX_REVERBHI       effect_hi;      // 0x194
    AXFX_REVERBSTD      effect_std;     // 0x2F4
    bool                active;         // 0x3F0
};

// The speaker state of one Wii Remote (Gormiti DWARF, size 0x72).
class ControllerInfo {
public:
    bool        active;         // 0x00
    bool        firstconnect;   // 0x01
    WENCInfo    encodeinfo;     // 0x02
    short       buffer[40];     // 0x22
};

class OutputRevolution : public OutputPolled {
public:
    void               *mStreamBuffer;          // 0x220
    unsigned int        mStartPosition;         // 0x224
    unsigned int        mLockOffset;            // 0x228
    unsigned int        mDSPBufferLenBytes;     // 0x22C
    unsigned int        mZeroBufAddr;           // 0x230
    void               *mZeroBufferMram;        // 0x234
    void               *mZeroBufferMramMem;     // 0x238
    void               *mBufferLeft;            // 0x23C
    void               *mBufferRight;           // 0x240
    ReverbSettings      mAUXASettings;          // 0x244
    ReverbSettings      mAUXBSettings;          // 0x25C
    ReverbSettings      mAUXCSettings;          // 0x274
    Thread              mControllerUpdateThread; // 0x28C
    ChannelRevolution  *mChannel;               // 0x3B0

    // Static members (Gormiti DWARF, fmod_output_revolution.cpp lines 100 to 114).
    static _AXVPB                  *mVoiceLeft;
    static _AXVPB                  *mVoiceRight;
    static ChannelPool             *mChannelPoolStatic;
    static unsigned int             mBufferL0;
    static unsigned int             mBufferR0;
    static AuxEffect                mAUXAEffect;
    static AuxEffect                mAUXBEffect;
    static AuxEffect                mAUXCEffect;
    static unsigned int             mDVDReadPriority;   // the priority of the DVD reads
    static bool                     mControllerSpeakerMuteIfNoSound;
    static bool                     mSoftwareEnabled;
    static ControllerInfo           mControllerInfo[4];
    static int                      mControllerSpeakerPlayingCount[4];
    static unsigned int             mControllerSpeakerUnPausedChannels[4];
    static FMOD_WII_CONTROLLER_CMD  mLastControllerCommand[4];

    static FMOD_OUTPUT_DESCRIPTION_EX *getDescriptionEx();

    // The Wii Remote speaker callbacks (WPADControlSpeaker) and the speaker thread.
    static void controllerSpeakerCallback( long chan, long result );
    static void controllerSpeakerOffCallback( long chan, long result );
    static void controllerSpeakerMuteCallback( long chan, long result );
    static void controllerSpeakerUnmuteCallback( long chan, long result );
    static void controllerUpdateThreadCallback( void *data );
    FMOD_RESULT updateController();

    // The AX frame callback and the callbacks AX calls when it drops a voice.
    static void outputCallback();
    static void droppedVoiceLeftCallback( void *voice );
    static void droppedVoiceRightCallback( void *voice );
    static void mixThreadCallback( void *data );        // declared only: no copy in retail (dead-stripped)

    FMOD_RESULT getNumDrivers( int *numdrivers );
    FMOD_RESULT getDriverName( int id, char *name, int namelen );
    FMOD_RESULT getCaps( unsigned int *caps, int id );  // declared only: no copy in retail (dead-stripped)
    FMOD_RESULT initex( int selecteddriver, FMOD_INITFLAGS flags, int *outputrate, int outputchannels,
                        FMOD_SOUND_FORMAT *outputformat, FMOD_SPEAKERMODE *speakermode, int dspbufferlength,
                        int dspnumbuffers, int max2dchannels, int max3dchannels, void *extradriverdata );
    FMOD_RESULT close();
    FMOD_RESULT getHandle( void **handle );
    FMOD_RESULT update();
    FMOD_RESULT createSample( FMOD_MODE mode, FMOD_CODEC_WAVEFORMAT *waveformat, Sample **sample );
    FMOD_RESULT shutdownEffect( int aux );
    FMOD_RESULT setReverbProperties( const FMOD_REVERB_PROPERTIES *prop );
    FMOD_RESULT getReverbProperties( FMOD_REVERB_PROPERTIES *prop );  // declared only (dead-stripped)
    FMOD_RESULT getSoundRAM( int *currentalloced, int *maxalloced, int *total );
    FMOD_RESULT getPosition( unsigned int *pcm );
    FMOD_RESULT start();
    FMOD_RESULT stop();
    FMOD_RESULT lock( unsigned int offset, unsigned int length, void **ptr1, void **ptr2, unsigned int *len1,
                      unsigned int *len2 );
    FMOD_RESULT unlock( void *ptr1, void *ptr2, unsigned int len1, unsigned int len2 );

    // The callbacks of the output description: each forwards to the member function of the same name.
    static FMOD_RESULT F_CALLBACK getNumDriversCallback( FMOD_OUTPUT_STATE *output_state, int *numdrivers );
    static FMOD_RESULT F_CALLBACK getDriverNameCallback( FMOD_OUTPUT_STATE *output_state, int id, char *name,
                                                         int namelen );
    static FMOD_RESULT F_CALLBACK initexCallback( FMOD_OUTPUT_STATE *output_state, int selecteddriver,
                                                  FMOD_INITFLAGS flags, int *outputrate, int outputchannels,
                                                  FMOD_SOUND_FORMAT *outputformat,
                                                  FMOD_SPEAKERMODE *speakermode, int dspbufferlength,
                                                  int dspnumbuffers, int max2dchannels, int max3dchannels,
                                                  void *extradriverdata );
    static FMOD_RESULT F_CALLBACK closeCallback( FMOD_OUTPUT_STATE *output_state );
    static FMOD_RESULT F_CALLBACK startCallback( FMOD_OUTPUT_STATE *output_state );
    static FMOD_RESULT F_CALLBACK stopCallback( FMOD_OUTPUT_STATE *output_state );
    static FMOD_RESULT F_CALLBACK updateCallback( FMOD_OUTPUT_STATE *output_state );
    static FMOD_RESULT F_CALLBACK createSampleCallback( FMOD_OUTPUT_STATE *output_state, FMOD_MODE mode,
                                                        FMOD_CODEC_WAVEFORMAT *waveformat, Sample **sample );
    static FMOD_RESULT F_CALLBACK getHandleCallback( FMOD_OUTPUT_STATE *output_state, void **handle );
    static FMOD_RESULT F_CALLBACK setReverbPropertiesCallback( FMOD_OUTPUT_STATE *output_state,
                                                               const FMOD_REVERB_PROPERTIES *prop );
    static FMOD_RESULT F_CALLBACK getSoundRAMCallback( FMOD_OUTPUT_STATE *output_state, int *currentalloced,
                                                       int *maxalloced, int *total );
    static FMOD_RESULT F_CALLBACK getPositionCallback( FMOD_OUTPUT_STATE *output_state, unsigned int *pcm );
    static FMOD_RESULT F_CALLBACK lockCallback( FMOD_OUTPUT_STATE *output_state, unsigned int offset,
                                                unsigned int length, void **ptr1, void **ptr2,
                                                unsigned int *len1, unsigned int *len2 );
    static FMOD_RESULT F_CALLBACK unlockCallback( FMOD_OUTPUT_STATE *output_state, void *ptr1, void *ptr2,
                                                  unsigned int len1, unsigned int len2 );
};

} // namespace FMOD

#endif /* _FMOD_OUTPUT_REVOLUTION_H */
