/*
 * FMOD::SegmentPlayer: plays a queue of music segments through a double buffer of segment instances, and
 * the playback helper and queries it uses. Header named after the Gormiti unit (fmod_segmentplayer.cpp;
 * the line tables of the music units name fmod_segmentplayer.h). Layouts: Gormiti DWARF (sibling.exe types
 * SegmentPlayer, SegmentQueue, SegmentBuffer, PlaybackHelperI, MusicQuery, LinkFilter); slots: retail
 * __vt__Q24FMOD15PlaybackHelperI, __vt__Q24FMOD16SimpleLinkFilter and __vt__Q34FMOD11MusicEngine11PlayerEntry
 * (the base part of the derived tables). Only the members the music engine uses are declared.
 */
#ifndef _FMOD_SEGMENTPLAYER_H
#define _FMOD_SEGMENTPLAYER_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositioncore.h>

namespace FMOD {

class System;
class ChannelGroup;
class Channel;
class Sound;
class MusicSettings;
class MusicSync;
class MusicObserver;
class SegmentPlayer;

// Which links a segment player may follow.
class LinkFilter {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual ~LinkFilter() {}                                    // slot 0x08
    virtual bool allows( const Link *link ) const = 0;          // slot 0x0C
}; // size 0x4

// A link filter that allows the links whose transition type is one of a set. Slots: retail
// __vt__Q24FMOD16SimpleLinkFilter; layout: Gormiti DWARF (sibling.exe types SimpleLinkFilter).
class SimpleLinkFilter : public LinkFilter {
public:
    // Inline (Gormiti DWARF: the constructor's type in fmod_segmentplayer.cpp); SegmentBuffer::cacheNextSegment
    // builds one on its stack.
    SimpleLinkFilter( TransitionType allowed_transitions ) : m_allowed_transitions( allowed_transitions ) {}

    virtual bool allows( const Link *link ) const;              // slot 0x0C, override

    TransitionType m_allowed_transitions;           // 0x04
}; // size 0x8

// What a segment player asks for the segment that follows the one it plays.
class MusicQuery {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual FMOD_RESULT getNextSegment( unsigned int segment, const LinkFilter &filter,
                                        unsigned int *next ) const = 0;   // slot 0x08
}; // size 0x4

// What a segment instance asks of the player that plays it.
class PlaybackHelper {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual FMOD_RESULT fireSegmentStart( unsigned int segment ) const = 0;                     // slot 0x08
    virtual FMOD_RESULT fireSegmentEnd( unsigned int segment ) const = 0;                       // slot 0x0C
    virtual FMOD_RESULT firePositionChange( unsigned int bar, unsigned int beat ) const = 0;    // slot 0x10
    virtual bool getPaused() const = 0;                                                         // slot 0x14
    virtual unsigned long long getPauseTime() const = 0;                                        // slot 0x18
    virtual unsigned long long getLookAheadTime() const = 0;                                    // slot 0x1C
    virtual unsigned long long getCacheTime() const = 0;                                        // slot 0x20
    virtual unsigned int getMinimumDelay() const = 0;                                           // slot 0x24
    virtual unsigned int getOutputRate() const = 0;                                             // slot 0x28
    virtual unsigned long long calcSamples( float seconds ) const = 0;                          // slot 0x2C
    virtual float calcSeconds( unsigned long long samples ) const = 0;                          // slot 0x30
    virtual bool getFadein() const = 0;                                                         // slot 0x34
    virtual bool getFadeout() const = 0;                                                        // slot 0x38
    virtual unsigned long long getFadeStart() const = 0;                                        // slot 0x3C
    virtual unsigned long long getFadeEnd() const = 0;                                          // slot 0x40
    virtual void startFade( unsigned long long time ) const = 0;                                // slot 0x44
    virtual void delaySyncStart( unsigned long long time ) const = 0;                           // slot 0x48
    virtual void updateSync( unsigned long long time, const Segment *segment, bool start ) const = 0; // slot 0x4C
    virtual unsigned long long getCurrentTime() const = 0;                                      // slot 0x50
    virtual unsigned long long getNextSyncTime( unsigned long long time ) const = 0;            // slot 0x54
    virtual FMOD_RESULT getDSPClock( unsigned long long *clock ) const = 0;                     // slot 0x58
    virtual FMOD_RESULT playSound( Sound *sound, Channel **channel ) const = 0;                 // slot 0x5C
}; // size 0x4

class PlaybackHelperI : public PlaybackHelper {
public:
    PlaybackHelperI();

    FMOD_RESULT init( SegmentPlayer *player, MusicSettings *musicsettings );
    void setFadeout( bool fadeout );
    void setFadein( bool fadein );
    FMOD_RESULT getNextSegment( Segment **segment, const LinkFilter &filter );  // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT updateFadeState();
    void clearFadeState();                                                      // no copy in retail (dead-stripped or inlined)

    virtual FMOD_RESULT fireSegmentStart( unsigned int segment ) const;                         // slot 0x08, override
    virtual FMOD_RESULT fireSegmentEnd( unsigned int segment ) const;                           // slot 0x0C, override
    virtual FMOD_RESULT firePositionChange( unsigned int bar, unsigned int beat ) const;        // slot 0x10, override
    virtual bool getPaused() const { return m_paused; }                                         // slot 0x14, override
    virtual unsigned long long getPauseTime() const { return m_pausetime; }                     // slot 0x18, override
    virtual unsigned long long getLookAheadTime() const;                                        // slot 0x1C, override
    virtual unsigned long long getCacheTime() const;                                            // slot 0x20, override
    virtual unsigned int getMinimumDelay() const { return m_minimumdelay; }                     // slot 0x24, override
    virtual unsigned int getOutputRate() const { return m_outputrate; }                         // slot 0x28, override
    virtual unsigned long long calcSamples( float seconds ) const;                              // slot 0x2C, override
    virtual float calcSeconds( unsigned long long samples ) const;                              // slot 0x30, override
    virtual bool getFadein() const { return m_fadein; }                                         // slot 0x34, override
    virtual bool getFadeout() const { return m_fadeout; }                                       // slot 0x38, override
    virtual unsigned long long getFadeStart() const { return m_fadestart; }                     // slot 0x3C, override
    virtual unsigned long long getFadeEnd() const;                                              // slot 0x40, override
    virtual void startFade( unsigned long long time ) const;                                    // slot 0x44, override
    virtual void delaySyncStart( unsigned long long time ) const;                               // slot 0x48, override
    virtual void updateSync( unsigned long long start_time, const Segment *segment, bool force ) const;   // slot 0x4C, override
    virtual unsigned long long getCurrentTime() const { return m_current_time; }                // slot 0x50, override
    virtual unsigned long long getNextSyncTime( unsigned long long time ) const;                // slot 0x54, override
    virtual FMOD_RESULT getDSPClock( unsigned long long *clock ) const;                         // slot 0x58, override
    virtual FMOD_RESULT playSound( Sound *sound, Channel **channel ) const;                      // slot 0x5C, override

    SegmentPlayer *m_player;                        // 0x04
    bool m_paused;                                  // 0x08
    unsigned long long m_pausetime;                 // 0x10
    unsigned long long m_current_time;              // 0x18
    unsigned int m_lookahead_delay;                 // 0x20
    unsigned int m_cache_delay;                     // 0x24
    unsigned int m_minimumdelay;                    // 0x28
    unsigned int m_outputrate;                      // 0x2C
    bool m_fadeout;                                 // 0x30
    bool m_fadein;                                  // 0x31
    unsigned long long m_fadestart;                 // 0x38
    unsigned long long m_fadelength;                // 0x40
    float m_fadestart_volume;                       // 0x48
    MusicSettings *m_musicsettings;                 // 0x4C
}; // size 0x50

// The segments a player will play next.
class SegmentQueue {
public:
    SegmentQueue();                                                 // no copy in retail (dead-stripped or inlined)
    SegmentQueue( int max_length );                                 // no copy in retail (dead-stripped)

    FMOD_RESULT init( int max_length );                             // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT release();                                          // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT enqueue( Segment *segment );                        // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT dequeue( Segment **segment );                       // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT pop_back( Segment **segment );                      // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT clear();                                            // no copy in retail (dead-stripped or inlined)
    unsigned int endPos() const;                                    // no copy in retail (dead-stripped or inlined)

    Segment **m_queue;                              // 0x00
    unsigned int m_max_length;                      // 0x04
    unsigned int m_length;                          // 0x08
    unsigned int m_current;                         // 0x0C
}; // size 0x10

// The two segment instances a player alternates between: the one playing and the one cached after it.
class SegmentBuffer {
public:
    // One slot of the buffer and the segment instance it holds.
    struct Entry {
        // Inline (no copy in the map): SegmentPlayer::SegmentPlayer constructs the array with a store loop.
        Entry() : m_instance( NULL ) {}

        FMOD_RESULT init();                                                         // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT update( const Entry *prev );                                    // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT cache( const PlaybackHelper *helper, const Entry *prev, const TransitionInfo &transition,
                           Segment *segment );                                      // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT stop();                                                        // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT clear();                                                        // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT getPosition( unsigned long long time, unsigned long long &position ) const;   // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT getLength( unsigned long long &length );                        // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT pause();                                                        // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT unpause( unsigned long long unpause_time );                     // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT seek( long long delta, unsigned long long seek_time, unsigned long long min_delay );   // no copy in retail (dead-stripped or inlined)
        FMOD_RESULT getStarving( bool *starving ) const;                            // no copy in retail (dead-stripped or inlined)
        SegmentInstance::State getState() const;                                    // no copy in retail (dead-stripped or inlined)
        const Segment *getSegment() const;                                          // no copy in retail (dead-stripped or inlined)
        unsigned long long getStartTime() const;                                    // no copy in retail (dead-stripped or inlined)
        TransitionInfo getTransition() const;                                       // no copy in retail (dead-stripped or inlined)

        SegmentInstance *m_instance;                // 0x00
    }; // size 0x4

    enum State {
        Playing      = 0,
        Stopped      = 1,
        StartPending = 2,
        StopPending  = 3
    };

    SegmentBuffer();                                                                // no copy in retail (dead-stripped or inlined)

    FMOD_RESULT init( PlaybackHelperI *helper );                                    // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT release();                                                          // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT cacheNextSegment();
    FMOD_RESULT cacheSegment( const TransitionInfo &transition, Segment *segment ); // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT clear();                                                            // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT start();                                                            // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT stop();                                                             // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT update();
    FMOD_RESULT advanceStart();                                                     // no copy in retail (dead-stripped or inlined)
    bool advanceEnd();                                                              // no copy in retail (dead-stripped or inlined)
    const Entry *getEnd() const;                                                    // no copy in retail (dead-stripped or inlined)
    Entry *getEnd();                                                                // no copy in retail (dead-stripped or inlined)
    const Entry *getEntry( int index ) const;                                       // no copy in retail (dead-stripped or inlined)
    Entry *getEntry( int index );                                                   // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT stopEntries();                                                      // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT setPaused( bool paused );
    FMOD_RESULT setPosition( unsigned int position );
    FMOD_RESULT getPosition( unsigned int *position ) const;
    bool isPlaying() const;
    bool isEmpty() const;                                                           // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT getStarving( bool *starving ) const;
    unsigned int getStartSegment() const;
    unsigned int getEndSegment() const;                                             // no copy in retail (dead-stripped or inlined)
    unsigned int calcIndex( int index ) const;                                      // no copy in retail (dead-stripped or inlined)

    Entry m_buffer[2];                              // 0x00
    unsigned int m_start;                           // 0x08
    unsigned int m_count;                           // 0x0C
    State m_state;                                  // 0x10
    PlaybackHelperI *m_helper;                      // 0x14
    unsigned int m_start_position;                  // 0x18
}; // size 0x1C

class SegmentPlayer {
public:
    SegmentPlayer();

    FMOD_RESULT init( System *system, ChannelGroup *channelgroup, int queue_length, MusicSettings *musicsettings );
    FMOD_RESULT release();
    FMOD_RESULT start();
    FMOD_RESULT stop();
    FMOD_RESULT update();
    unsigned long long getNextSyncTime( unsigned long long time );  // no copy in retail (dead-stripped or inlined)
    bool isEmpty() const;
    FMOD_RESULT addSegment( unsigned int id );
    FMOD_RESULT clearQueue();
    FMOD_RESULT stopAll();                                          // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT clearAll();                                         // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT removeLastSegment();                                // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT getSegmentCount( unsigned int *count ) const;       // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT getNextSegment( Segment **segment, const LinkFilter &filter );

    System *m_system;                               // 0x00
    ChannelGroup *m_channelgroup;                   // 0x04
    SegmentQueue m_queue;                           // 0x08
    SegmentBuffer m_buffer;                         // 0x18
    PlaybackHelperI m_helper;                       // 0x38
    MusicSync *m_sync_source;                       // 0x88
    MusicSync *m_sync_target;                       // 0x8C
    Theme::SyncStyle m_sync_style;                  // 0x90
    MusicQuery *m_query;                            // 0x94
    MusicObserver *m_observer;                      // 0x98
}; // size 0xA0

} // namespace FMOD

#endif /* _FMOD_SEGMENTPLAYER_H */
