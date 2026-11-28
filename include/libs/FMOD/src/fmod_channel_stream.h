// Reference: SHSM include/fmod/fmod_channel_stream.h
/*
 * FMOD::ChannelStream, the real channel of a stream (fmod_channel_stream.cpp). It forwards to the real
 * channels that play the stream's sample and keeps the sample filled from the stream. The overrides are
 * the slots of its vtable __vt__Q24FMOD13ChannelStream that differ from ChannelReal's (init, close,
 * alloc( DSPI * ), getPaused, updateSpeakerLevels and isVirtual are inherited).
 * Layout and member names: Gormiti DWARF (sibling.exe types ChannelStream), size 0xD4.
 */
#ifndef _FMOD_CHANNEL_STREAM_H
#define _FMOD_CHANNEL_STREAM_H

#include <libs/FMOD/src/fmod_channel_real.h>
#include <libs/FMOD/src/fmod_linkedlist.h>

namespace FMOD {

class ChannelStream : public ChannelReal, public LinkedListNode {
public:
    bool            mFinished;              // 0x70, the stream has ended or failed
    unsigned int    mLastPCM;               // 0x74, the real channel's position at the last update
    unsigned int    mDecodeOffset;          // 0x78, where the next block is decoded into the sample
    unsigned int    mSamplesPlayed;         // 0x7C
    unsigned int    mSamplesWritten;        // 0x80
    LinkedListNode  mStreamNode;            // 0x84, in SystemI::mStreamListChannelHead
    int             mNumRealChannels;       // 0x90
    ChannelReal    *mRealChannel[16];       // 0x94

    ChannelStream();

    virtual FMOD_RESULT set2DFreqVolumePanFor3D();
    virtual bool        isStream() { return true; }
    virtual FMOD_RESULT moveChannelGroup( ChannelGroupI *oldchannelgroup, ChannelGroupI *newchannelgroup,
                                          bool forcedspreconnect );
    // Destructor is compiler-generated (implicit; no DWARF subprogram for ~ChannelStream).
    virtual FMOD_RESULT alloc();
    virtual FMOD_RESULT start();
    virtual FMOD_RESULT update( int delta );
    virtual FMOD_RESULT updateStream();
    virtual FMOD_RESULT stop();
    virtual FMOD_RESULT setPaused( bool paused );
    virtual FMOD_RESULT setVolume( float volume );
    virtual FMOD_RESULT setFrequency( float frequency );
    virtual FMOD_RESULT setPan( float pan, float fbpan );
    virtual FMOD_RESULT setDSPClockDelay();
    virtual FMOD_RESULT setSpeakerMix( float frontleft, float frontright, float center, float lfe,
                                       float backleft, float backright, float sideleft, float sideright );
    virtual FMOD_RESULT setSpeakerLevels( int speaker, float *levels, int numlevels );
    virtual FMOD_RESULT setPosition( unsigned int position, unsigned int postype ) {
        return setPositionEx( position, postype, false );
    }
    virtual FMOD_RESULT setPositionEx( unsigned int position, unsigned int postype, bool fromasync );
    virtual FMOD_RESULT getPosition( unsigned int *position, unsigned int postype );
    virtual FMOD_RESULT setLoopPoints( unsigned int loopstart, unsigned int looplength );
    virtual FMOD_RESULT setLoopCount( int loopcount );
    virtual FMOD_RESULT setLowPassGain( float gain );
    virtual FMOD_RESULT set3DAttributes();
    virtual FMOD_RESULT set3DMinMaxDistance();
    virtual FMOD_RESULT set3DOcclusion( float directocclusion, float reverbocclusion );
    virtual FMOD_RESULT setReverbProperties( const FMOD_REVERB_CHANNELPROPERTIES *prop );
    virtual FMOD_RESULT getReverbProperties( FMOD_REVERB_CHANNELPROPERTIES *prop );
    virtual FMOD_RESULT isPlaying( bool *isplaying, bool includethreadlatency );
    virtual FMOD_RESULT getSpectrum( float *spectrumarray, int numvalues, int channeloffset,
                                     FMOD_DSP_FFT_WINDOW windowtype );
    virtual FMOD_RESULT getWaveData( float *wavearray, int numvalues, int channeloffset );
    virtual FMOD_RESULT getDSPHead( DSPI **dsp );
    virtual FMOD_RESULT setMode( FMOD_MODE mode );
    virtual FMOD_RESULT setLowPassFilter( int cutoff );
    virtual FMOD_RESULT getLowPassFilter( int *cutoff );
    virtual FMOD_RESULT setBiquadFilter( bool active, unsigned short b0, unsigned short b1, unsigned short b2,
                                         unsigned short a1, unsigned short a2 );
    virtual FMOD_RESULT getBiquadFilter( bool *active, unsigned short *b0, unsigned short *b1,
                                         unsigned short *b2, unsigned short *a1, unsigned short *a2 );
    virtual FMOD_RESULT setControllerSpeaker( unsigned int controllerspeaker, int subchannel );
    virtual FMOD_RESULT getControllerSpeaker( unsigned int *speaker );
};

} // namespace FMOD

#endif /* _FMOD_CHANNEL_STREAM_H */
