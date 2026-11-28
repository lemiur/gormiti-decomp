// Reference: SHSM include/fmod/fmod_channel_revolution.h
/*
 * FMOD::ChannelRevolution: the Wii (Revolution) real channel, one AX voice (fmod_channel_revolution.cpp).
 * Layout: Gormiti DWARF (sibling.exe types ChannelRevolution), size 0xA8.
 */
#ifndef _FMOD_CHANNEL_REVOLUTION_H
#define _FMOD_CHANNEL_REVOLUTION_H

#include <libs/FMOD/src/fmod_channel_realmanual3d.h>

struct _AXVPB;

namespace FMOD {

class OutputRevolution;

// The MIX attenuation, in tenths of a dB, of each of 256 linear volume steps (index 0 is -96 dB, silence).
extern int FMOD_OutputGC_DbTable[256];

class ChannelRevolution : public ChannelRealManual3D {
public:
    OutputRevolution   *mOutput;                // 0x68
    _AXVPB             *mVoice;                 // 0x6C
    bool                mVoiceDropped;          // 0x70
    int                 mVolume;                // 0x74
    int                 mLastVolume;            // 0x78
    float               mLastFrequency;         // 0x7C
    float               mLastPan;               // 0x80
    float               mLastFBPan;             // 0x84
    bool                mPaused;                // 0x88
    bool                mStartPending;          // 0x89
    bool                mStopPending;           // 0x8A
    bool                mSetPositionPending;    // 0x8B
    int                 mAUXALevel;             // 0x8C
    int                 mAUXBLevel;             // 0x90
    int                 mAUXCLevel;             // 0x94
    int                 mVoicePriority;         // 0x98
    unsigned int        mStartPosition;         // 0x9C
    unsigned int        mSeekAddress;           // 0xA0
    unsigned int        mLastControllerSpeaker; // 0xA4

    ChannelRevolution();

    // The voice operations deferred to the AX frame callback (OutputRevolution::outputCallback).
    FMOD_RESULT reallyStart();
    FMOD_RESULT reallyStop();
    FMOD_RESULT reallySetPosition();

    // The callback AX calls when it drops the voice (AXAcquireVoice).
    static void droppedVoiceCallback( void *voice );

    // Overrides of ChannelRealManual3D and ChannelReal (retail vtable __vt__Q24FMOD17ChannelRevolution: the
    // RTTI and offset words, then the 44 slots of ChannelReal).
    virtual             ~ChannelRevolution() {}     // weak
    virtual FMOD_RESULT init( int index, SystemI *system, Output *output, DSPI *dspmixtarget );
    virtual FMOD_RESULT close();
    virtual FMOD_RESULT alloc();
    virtual FMOD_RESULT start();
    virtual FMOD_RESULT stop();
    virtual FMOD_RESULT setPaused( bool paused );
    virtual FMOD_RESULT setVolume( float volume );
    virtual FMOD_RESULT setFrequency( float frequency );
    virtual FMOD_RESULT setPan( float pan, float fbpan );
    virtual FMOD_RESULT setPosition( unsigned int position, unsigned int postype );
    virtual FMOD_RESULT getPosition( unsigned int *position, unsigned int postype );
    virtual FMOD_RESULT setReverbProperties( const FMOD_REVERB_CHANNELPROPERTIES *prop );
    virtual FMOD_RESULT getReverbProperties( FMOD_REVERB_CHANNELPROPERTIES *prop );
    virtual FMOD_RESULT isPlaying( bool *isplaying, bool includethreadlatency );
    virtual FMOD_RESULT setMode( FMOD_MODE mode );
    virtual FMOD_RESULT setLowPassFilter( int cutoff );
    virtual FMOD_RESULT setBiquadFilter( bool active, unsigned short b0, unsigned short b1, unsigned short b2,
                                         unsigned short a1, unsigned short a2 );
    virtual FMOD_RESULT setControllerSpeaker( unsigned int speaker, int controller );
};

} // namespace FMOD

#endif /* _FMOD_CHANNEL_REVOLUTION_H */
