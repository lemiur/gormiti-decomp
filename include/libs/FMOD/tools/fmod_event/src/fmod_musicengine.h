// Reference: SHSM include/fmod/fmod_musicengine.h
/*
 * FMOD::MusicEngine: the Event system's music player, and the music state it keeps. Header named after
 * the Gormiti unit that defines the class (fmod_musicengine.cpp). Layouts: Gormiti DWARF
 * (sibling.exe types MusicEngine, MusicStatePrimary, ThemeStack, CueStateTable, MusicSync);
 * MusicObserver's slots: Gormiti __vt__Q24FMOD13MusicObserver + retail vtable of MusicEngine.
 */
#ifndef _FMOD_MUSICENGINE_H
#define _FMOD_MUSICENGINE_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositioncore.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositionentities.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_event.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_segmentplayer.h>
#include <libs/FMOD/src/fmod_linkedlist.h>

namespace FMOD {

class System;
class ChannelGroup;
class MusicSettings;

// A theme running in a music state: the state it was started in and its stack id there.
class ThemeStackEntry {
public:
    MusicState *m_state;                            // 0x00
    unsigned int m_stack_id;                        // 0x04
}; // size 0x8

// The stack of the themes a music state is playing.
class ThemeStack {
public:
    // One pushed theme: the stack id it was given and the theme it plays.
    class StackItem {
    public:
        unsigned int stack_id;                      // 0x00
        unsigned int theme_id;                      // 0x04
    }; // size 0x8

    ThemeStack();
    ThemeStack( int max_length );                   // no copy in retail (dead-stripped)

    FMOD_RESULT init( int max_length );
    FMOD_RESULT release();
    unsigned int addItem( unsigned int theme_id );
    FMOD_RESULT removeItem( unsigned int stack_id );
    void clear();
    void getTop( StackItem *item ) const;

    unsigned int m_max_length;                      // 0x00
    unsigned int m_length;                          // 0x04
    unsigned int m_next_stack_id;                   // 0x08
    StackItem *m_stack;                             // 0x0C
}; // size 0x10

// One cue the primary state has active, with the number of begins not yet ended (names invented).
class CueState : public LinkedListNode {
public:
    CueState() : m_cue( 0 ), m_count( 0 ) {}

    unsigned int m_cue;                             // 0x0C
    unsigned int m_count;                           // 0x10
}; // size 0x14

// The cues a music state has active.
class CueStateTable {
public:
    FMOD_RESULT init();
    FMOD_RESULT release();
    FMOD_RESULT clear();
    FMOD_RESULT activateCue( unsigned int cue );
    FMOD_RESULT deactivateCue( unsigned int cue );
    unsigned int getActivationCount( unsigned int cue ) const;
    CueState *findCue( unsigned int cue ) const;

    LinkedListNode m_cuestates;                     // 0x00
}; // size 0xC

// The state of the primary player.
class MusicStatePrimary : public MusicState {
public:
    MusicStatePrimary();
    ~MusicStatePrimary();                           // no copy in retail (dead-stripped)

    FMOD_RESULT init( unsigned int maxthemes );
    FMOD_RESULT release();
    FMOD_RESULT clear();
    FMOD_RESULT activateCue( unsigned int cue );
    FMOD_RESULT deactivateCue( unsigned int cue );

    // Slots of the retail MusicStatePrimary vtable, overriding MusicState's.
    virtual FMOD_RESULT addTheme( unsigned int theme, unsigned int *handle );
    virtual FMOD_RESULT removeTheme( unsigned int handle );
    virtual bool isCueActive( unsigned int cue ) const;
    virtual unsigned int getThemeStackTop() const;
    virtual unsigned int getSceneStackTop() const;

    ThemeStack m_themestack;                        // 0x04
    CueStateTable m_cuestates;                      // 0x14
}; // size 0x20

// The state of a secondary player: the top of its own theme stack and the primary state it follows.
class MusicStateSecondary : public MusicState {
public:
    MusicStateSecondary( const MusicState *primary );

    // Slots of the retail MusicStateSecondary vtable, overriding MusicState's.
    virtual FMOD_RESULT addTheme( unsigned int theme, unsigned int *handle );
    virtual FMOD_RESULT removeTheme( unsigned int handle );
    virtual bool isCueActive( unsigned int cue ) const;
    virtual unsigned int getThemeStackTop() const;
    virtual unsigned int getSceneStackTop() const;

    unsigned int m_themestacktop;                   // 0x04
    const MusicState *m_primary;                    // 0x08
}; // size 0xC

// The time signature and tempo of the music, and where it started.
class MusicSync {
public:
    MusicSync();
    ~MusicSync();                                   // no copy in retail (dead-stripped)

    void clear();
    void getCurrentBeat( unsigned long long time, int *bar, int *beat ) const;
    void setFadeLength( unsigned int length );
    unsigned long long getNextSyncTime( unsigned long long time, Theme::SyncStyle style ) const;

    Segment::TimeSignature m_time_signature;        // 0x00
    float m_beatsperminute;                         // 0x04
    unsigned long long m_start_time;                // 0x08
    unsigned long long m_fadestart;                 // 0x10
    unsigned long long m_fadelength;                // 0x18
    unsigned int m_outputrate;                      // 0x20
    unsigned int m_stepsequence;                    // 0x24
}; // size 0x28

// What a segment player reports its progress to.
class MusicObserver {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual FMOD_RESULT updatePosition( unsigned int, unsigned int ) = 0;   // slot 0x08
    virtual FMOD_RESULT startSegment( unsigned int ) = 0;                   // slot 0x0C
    virtual FMOD_RESULT endSegment( unsigned int ) = 0;                     // slot 0x10
}; // size 0x4

class MusicEngine : public MusicObserver {
public:
    // A segment player and the music state it plays in: the primary state for the primary player, its
    // own secondary state for the others. Layout: Gormiti DWARF (sibling.exe types PlayerEntry); slot:
    // retail __vt__Q34FMOD11MusicEngine11PlayerEntry.
    class PlayerEntry : public MusicQuery {
    public:
        PlayerEntry( SegmentPlayer *player, const MusicState *primary );

        virtual FMOD_RESULT getNextSegment( unsigned int segment, const LinkFilter &filter,
                                            unsigned int *next ) const;    // slot 0x08, override

        SegmentPlayer *m_player;                    // 0x04
        MusicState *m_state;                        // 0x08
        MusicStateSecondary m_secondarystate;       // 0x0C
    }; // size 0x18

    MusicEngine();

    FMOD_RESULT init( System *system, unsigned int numplayers, MusicSettings *settings );
    FMOD_RESULT release();
    FMOD_RESULT start();
    FMOD_RESULT stop();
    FMOD_RESULT reset();
    FMOD_RESULT setVolume( float volume );
    FMOD_RESULT getVolume( float *volume );
    FMOD_RESULT setPaused( bool paused );
    FMOD_RESULT getPaused( bool *paused );
    FMOD_RESULT setMute( bool mute );
    FMOD_RESULT getMute( bool *mute );
    FMOD_RESULT getInfo( FMOD_MUSIC_INFO *info );
    FMOD_RESULT setCallback( FMOD_MUSIC_CALLBACK callback, void *userdata );
    FMOD_RESULT update();
    FMOD_RESULT beginTheme( unsigned int theme, ThemeStackEntry *entry );
    FMOD_RESULT endTheme( const ThemeStackEntry &stack_entry );
    FMOD_RESULT beginCue( unsigned int cue );
    FMOD_RESULT endCue( unsigned int cue );
    FMOD_RESULT startTransitionTimer( unsigned long long timeout );
    FMOD_RESULT beginDefaultTransition( unsigned int theme );
    FMOD_RESULT switchMasterPlayer( PlayerEntry *player );
    PlayerEntry *findSecondaryPlayer( bool empty );
    PlayerEntry *findSecondaryPlayerWithTheme( unsigned int theme );

    // Slots of the retail MusicEngine vtable, overriding MusicObserver's.
    virtual FMOD_RESULT updatePosition( unsigned int, unsigned int );
    virtual FMOD_RESULT startSegment( unsigned int );
    virtual FMOD_RESULT endSegment( unsigned int );

    System *m_system;                               // 0x04
    int m_numplayers;                               // 0x08
    PlayerEntry *m_players;                         // 0x0C
    PlayerEntry *m_primary_player;                  // 0x10
    PlayerEntry *m_master_player;                   // 0x14
    bool m_paused;                                  // 0x18
    bool m_playing;                                 // 0x19
    MusicStatePrimary m_primary_state;              // 0x1C
    MusicSync m_musicsync;                          // 0x40
    ChannelGroup *m_channelgroup;                   // 0x68
    unsigned long long m_timer_end;                 // 0x70
    int m_current_bar;                              // 0x78
    int m_current_beat;                             // 0x7C
    FMOD_MUSIC_CALLBACK m_callback;                 // 0x80
    void *m_callbackdata;                           // 0x84
}; // size 0x88

} // namespace FMOD

#endif /* _FMOD_MUSICENGINE_H */
