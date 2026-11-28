// Reference: SHSM include/fmod/fmod_compositioncore.h
/*
 * The core of the Event system's music composition model: the abstract entities the music player works
 * with (segments, sample containers, themes, links, parameters, cues, scenes, timelines) and their playing
 * instances (SegmentInstance, SampleContainerInstance with its SampleContainerState play order), the
 * Quantization and TransitionType flag sets with Segment::quantizeTime's bar and beat arithmetic, the
 * MusicEntityListing of named cues and parameters, and the repositories that find each entity, which the
 * installed CoreFactory supplies. Slot lists: the retail vtables (the Core* implementations name the pure
 * slots); layouts: Gormiti DWARF. Header named after the Gormiti unit (fmod_compositioncore.cpp).
 */
#ifndef _FMOD_COMPOSITIONCORE_H
#define _FMOD_COMPOSITIONCORE_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_event.h>

namespace FMOD {

class Scene;
class Condition;
class PlaybackHelper;
class Segment;
class SegmentInstance;
class SampleContainer;
class TransitionType;
class Channel;

// Where a time may be quantized to: a set of flags (free, bar, beat). Layout: Gormiti DWARF
// (sibling.exe types Quantization); flag objects: the retail symbols.
class Quantization {
public:
    static const Quantization FREE_FLAG;
    static const Quantization BAR_FLAG;
    static const Quantization BEAT_FLAG;

    static Quantization fromTransitionType( const TransitionType &type );  // no copy in retail (dead-stripped)

    // Whether any of flags is set. Name invented: inlined into Segment::quantizeTime, whose tests read the
    // bits through a const path (they reload where a plain read would be reused).
    bool isSet( const Quantization &flags ) const { return ( m_bits & flags.m_bits ) != 0; }

    unsigned int m_bits;                            // 0x00
};

// How a link moves from one segment to the next: a set of flags (beat, bar, end). Layout: Gormiti DWARF
// (sibling.exe types TransitionType); flag objects: the retail symbols.
class TransitionType {
public:
    static const TransitionType BEAT_FLAG;
    static const TransitionType BAR_FLAG;
    static const TransitionType END_FLAG;

    static TransitionType fromQuantization( const Quantization &quantization );    // no copy in retail (dead-stripped)

    unsigned int m_bits;                            // 0x00
};

class SampleContainerInstance;
class CueRepository;
class ParameterRepository;
class SceneRepository;
class ThemeRepository;
class TimelineRepository;
class SegmentRepository;
class LinkRepository;

// Where the composition repositories come from (the runtime installs a RuntimeCoreFactory). Slots: retail
// __vt__Q24FMOD11CoreFactory (pure; named after __vt__Q24FMOD18RuntimeCoreFactory); Gormiti DWARF: size 0x4.
class CoreFactory {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual ~CoreFactory() {}                                               // slot 0x08
    virtual CueRepository *getCueRepository() const = 0;                    // slot 0x0C
    virtual ParameterRepository *getParameterRepository() const = 0;        // slot 0x10
    virtual SceneRepository *getSceneRepository() const = 0;                // slot 0x14
    virtual ThemeRepository *getThemeRepository() const = 0;                // slot 0x18
    virtual TimelineRepository *getTimelineRepository() const = 0;          // slot 0x1C
    virtual SegmentRepository *getSegmentRepository() const = 0;            // slot 0x20
    virtual LinkRepository *getLinkRepository() const = 0;                  // slot 0x24
}; // size 0x4

void Composition_SetCoreFactory( CoreFactory *factory );
CoreFactory *Composition_GetCoreFactory();

// Where a sample container is in its play order: the sample it plays and, for shuffled play, the order.
// Layout: Gormiti DWARF (sibling.exe types SampleContainerState).
class SampleContainerState {
public:
    SampleContainerState() : m_container( 0 ), m_sampleindex( -1 ), m_shufflelist( 0 ) {}

    FMOD_RESULT init( const SampleContainer *container, const SampleContainerState *prev );    // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT release();                                                                      // no copy in retail (dead-stripped or inlined)
    int getSampleIndex() const;
    FMOD_RESULT setShuffleList( const int *shufflelist );                                       // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT calcNextState( const SampleContainerState *prev );

    const SampleContainer *m_container;             // 0x00
    int m_sampleindex;                              // 0x04
    int *m_shufflelist;                             // 0x08
}; // size 0xC

// One playing (or cached) sample of a sample container. Slots: retail __vt__Q24FMOD23SampleContainerInstance
// (the pure slots named after __vt__Q24FMOD27CoreSampleContainerInstance); layout: Gormiti DWARF
// (sibling.exe types SampleContainerInstance).
class SampleContainerInstance {
public:
    static const FMOD_MODE SOUND_MODE;

    // vtable pointer at 0x00: the first virtual below
    virtual ~SampleContainerInstance() {}                                       // slot 0x08
    virtual FMOD_RESULT init( SampleContainerState *state );                    // slot 0x0C
    virtual FMOD_RESULT release();                                              // slot 0x10
    virtual SampleContainerState *getState() const { return m_state; }          // slot 0x14
    virtual FMOD_RESULT cacheSound( unsigned int mode ) = 0;                    // slot 0x18
    virtual FMOD_RESULT updateSound( FMOD_OPENSTATE *openstate, bool *starving ) = 0;  // slot 0x1C
    virtual FMOD_RESULT playSound( const PlaybackHelper *helper, Channel **channel ) const = 0;   // slot 0x20
    virtual FMOD_RESULT getSoundMode( unsigned int *mode ) const = 0;           // slot 0x24
    virtual FMOD_RESULT getSoundLength( unsigned int *length, unsigned int lengthtype ) const = 0;  // slot 0x28
    virtual FMOD_RESULT getFrequency( float *frequency ) const = 0;             // slot 0x2C

    FMOD_RESULT cache( unsigned long long start_time, unsigned long long end_time,
                       unsigned long long start_position );                     // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT start( unsigned long long start_time, unsigned long long end_time,
                       unsigned long long start_position );
    FMOD_RESULT stop();                                                         // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT update();                                                       // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT pause();                                                        // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT unpause( unsigned long long unpause_time );
    FMOD_RESULT seek( long long delta, unsigned long long seek_time, unsigned long long min_delay );
    FMOD_RESULT setEndTime( unsigned long long end_time );                      // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT getOpenState( FMOD_OPENSTATE *openstate, bool *starving );      // no copy in retail (dead-stripped or inlined)
    // The open state alone. Inline (no copy in retail); SegmentInstance::update keeps the state it reads in
    // a register, which a pointer argument would not allow.
    FMOD_RESULT getOpenState( FMOD_OPENSTATE &openstate ) const { openstate = m_openstate; return FMOD_OK; }

    // Whether the channel is still valid. Name invented; an inline defined in fmod_compositioncore.cpp
    // (no copy in retail).
    inline bool isChannelValid() const;

    const PlaybackHelper *m_helper;                 // 0x04
    SampleContainerState *m_state;                  // 0x08
    Channel *m_channel;                             // 0x0C
    unsigned long long m_start_time;                // 0x10
    unsigned long long m_end_time;                  // 0x18
    unsigned long long m_start_position;            // 0x20
    FMOD_OPENSTATE m_openstate;                     // 0x28
    bool m_starving;                                // 0x2C
}; // size 0x30

// A set of samples a segment plays, and the order it plays them in. Slots: retail
// __vt__Q24FMOD15SampleContainer (the pure slots named after __vt__Q24FMOD19CoreSampleContainer); layout:
// Gormiti DWARF (sibling.exe types SampleContainer, PlayMode).
class SampleContainer {
public:
    enum PlayMode {
        Sequential     = 0,
        Random         = 1,
        RandomNoRepeat = 2,
        Shuffled       = 3
    };

    // vtable pointer at 0x00: the first virtual below
    virtual ~SampleContainer() {}                                               // slot 0x08
    virtual FMOD_RESULT init( PlayMode playmode );                              // slot 0x0C
    virtual FMOD_RESULT release() { return FMOD_OK; }                           // slot 0x10
    virtual PlayMode getPlayMode() const { return m_playmode; }                 // slot 0x14
    virtual FMOD_RESULT createInstance( SampleContainerInstance **instance,
                                        const SampleContainerInstance *prev ) const;   // slot 0x18
    virtual bool isEmpty() const = 0;                                           // slot 0x1C
    virtual unsigned int sampleCount() const = 0;                               // slot 0x20
    virtual FMOD_RESULT createInstance( SampleContainerState *state,
                                        SampleContainerInstance **instance ) const = 0;   // slot 0x24
    virtual FMOD_RESULT calcNextState( SampleContainerState **state,
                                       const SampleContainerState *prev ) const;   // slot 0x28

    PlayMode m_playmode;                            // 0x04
}; // size 0x8

// Where a segment's timeline is: when it started and how many instances of the segment run it. Slots:
// retail __vt__Q24FMOD8Timeline; layout: Gormiti DWARF (sibling.exe types Timeline).
class Timeline {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual ~Timeline() {}                                                      // slot 0x08

    void startInstance( unsigned long long start_time );                        // no copy in retail (dead-stripped or inlined)
    void endInstance();                                                         // no copy in retail (dead-stripped or inlined)
    unsigned long long getPosition( unsigned long long time ) const;            // no copy in retail (dead-stripped or inlined)

    unsigned int m_id;                              // 0x04
    unsigned long long m_start_time;                // 0x08
    int m_numinstances;                             // 0x10
}; // size 0x18

// The repository of the segment timelines. Slots: retail __vt__Q24FMOD18TimelineRepository.
class TimelineRepository {
public:
    static TimelineRepository *repository();       // no copy in retail (dead-stripped)

    // vtable pointer at 0x00: the first virtual below
    virtual ~TimelineRepository() {}                                            // slot 0x08
    virtual Timeline *getTimeline( unsigned int id ) const = 0;                 // slot 0x0C
};

// How and when a segment instance hands over to the next one. Layout: Gormiti DWARF
// (sibling.exe types TransitionInfo).
class TransitionInfo {
public:
    TransitionInfo( TransitionType type, unsigned long long time ) : m_type( type ), m_time( time ) {}

    TransitionType m_type;                          // 0x00
    unsigned long long m_time;                      // 0x08
}; // size 0x10

// One playing (or cached) segment: its sample container instance and when it starts and ends. Slots: retail
// __vt__Q24FMOD15SegmentInstance; layout: Gormiti DWARF (sibling.exe types SegmentInstance, State).
class SegmentInstance {
public:
    enum State {
        Empty           = 0,
        Loading         = 1,
        ScheduledToPlay = 2,
        Playing         = 3,
        ZeroLength      = 4,
        Ending          = 5,
        Finished        = 6
    };

    SegmentInstance();                              // no copy in retail (dead-stripped)

    // vtable pointer at 0x00: the first virtual below
    virtual FMOD_RESULT init( const PlaybackHelper *helper, const Segment *segment,
                              SampleContainerInstance *container );             // slot 0x08
    virtual FMOD_RESULT release();                                              // slot 0x0C

    FMOD_RESULT getPosition( unsigned long long time, unsigned long long &position ) const;
    FMOD_RESULT getLength( unsigned long long &length );
    FMOD_RESULT pause();
    FMOD_RESULT unpause( unsigned long long unpause_time );
    FMOD_RESULT seek( long long delta, unsigned long long seek_time, unsigned long long min_delay );
    FMOD_RESULT getStarving( bool *starving ) const;
    TransitionInfo getTransition() const;
    FMOD_RESULT cache( unsigned long long time );
    FMOD_RESULT update( const SegmentInstance *prev );
    FMOD_RESULT start( const SegmentInstance *prev );
    FMOD_RESULT stop();
    void syncToEnd( const SegmentInstance *prev );                              // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT setEndTime( unsigned long long end_time );
    FMOD_RESULT startTimeline();                                                // no copy in retail (dead-stripped or inlined)
    FMOD_RESULT endTimeline();                                                  // no copy in retail (dead-stripped or inlined)

    const PlaybackHelper *m_helper;                 // 0x04
    SampleContainerInstance *m_container;           // 0x08
    const Segment *m_segment;                       // 0x0C
    unsigned long long m_start_time;                // 0x10
    unsigned long long m_end_time;                  // 0x18
    unsigned long long m_start_position;            // 0x20
    State m_state;                                  // 0x28
}; // size 0x30

// A piece of music the segment players queue. Slots: retail __vt__Q24FMOD7Segment (the pure slots
// named after __vt__Q24FMOD11CoreSegment); layout: Gormiti DWARF (sibling.exe types Segment).
class Segment {
public:
    struct TimeSignature {
        // Both take the other signature by value: PlaybackHelperI::updateSync copies it to the stack before it
        // assigns member-wise and before it compares (names invented; bodies from that code). Not operator=:
        // MusicSync::clear assigns a whole MusicSync with the implicit bitwise copy.
        void set( TimeSignature other ) {
            upper = other.upper;
            lower = other.lower;
        }
        bool operator!=( TimeSignature other ) const {
            return other.upper != upper || other.lower != lower;
        }

        unsigned char upper;                        // 0x00
        unsigned char lower;                        // 0x01
    }; // size 0x2

    // The time from time on (next) or up to time that the quantization allows, counted in the bars and
    // beats of a segment started at start_time.
    static unsigned long long quantizeTime( bool next, unsigned long long time, Quantization quantization,
                                            unsigned long long start_time, float beats_per_minute,
                                            unsigned int outputrate, const TimeSignature &time_signature,
                                            unsigned int stepsequence, Quantization *matches );

    // vtable pointer at 0x00: the first virtual below
    virtual ~Segment() {}                           // slot 0x08
    virtual FMOD_RESULT init();                     // slot 0x0C
    virtual FMOD_RESULT release();                  // slot 0x10
    virtual FMOD_RESULT createInstance( const PlaybackHelper *helper, SegmentInstance **instance,
                                        const SegmentInstance *previous ) const;   // slot 0x14
    virtual TimeSignature getTimeSignature() const = 0;         // slot 0x18
    virtual float getBeatsPerMinute() const = 0;                // slot 0x1C
    virtual float getLengthInSeconds() const = 0;               // slot 0x20
    virtual unsigned int getStepSequence() const = 0;           // slot 0x24
    virtual unsigned int getTheme() const = 0;                  // slot 0x28
    virtual unsigned int getTimeline() const = 0;               // slot 0x2C
    virtual SampleContainer *getContainer() const = 0;          // slot 0x30

    unsigned int m_id;                              // 0x04
}; // size 0x8

// A theme: the segments it starts with and how it starts, ends and syncs. Slots: retail
// __vt__Q24FMOD5Theme (pure; named after __vt__Q24FMOD9CoreTheme); layout: Gormiti DWARF (sibling.exe types Theme).
class Theme {
public:
    enum StartMode {
        Sequence = 0,
        Overlay  = 1
    };

    enum TransitionStyle {
        NoTransition = 0,
        SegmentEnd   = 1,
        Crossfade    = 2
    };

    enum SyncStyle {
        NoSync             = 0,
        SyncToBar          = 1,
        SyncToStepSequence = 2
    };

    // vtable pointer at 0x00: the first virtual below
    virtual ~Theme() {}                                                                     // slot 0x08
    virtual FMOD_RESULT getStartSegments( unsigned int *segments, int &count ) const = 0;   // slot 0x0C
    virtual FMOD_RESULT isStopSegment( unsigned int segment, bool &result ) const = 0;     // slot 0x10
    virtual FMOD_RESULT getSegmentCondition( unsigned int segment, Condition &condition ) const = 0;   // slot 0x14
    virtual StartMode getStartMode() const = 0;                 // slot 0x18
    virtual TransitionStyle getTransitionStyle() const = 0;     // slot 0x1C
    virtual unsigned int getCrossfadeLength() const = 0;        // slot 0x20
    virtual SyncStyle getSyncStyle() const = 0;                 // slot 0x24
    virtual unsigned int getTimeout() const = 0;                // slot 0x28

    unsigned int m_id;                              // 0x04
}; // size 0x8

// A link from one segment to the next. Slots: retail __vt__Q24FMOD4Link (pure; named after
// __vt__Q24FMOD8CoreLink); layout: Gormiti DWARF (sibling.exe types Link).
class Link {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual ~Link() {}                                          // slot 0x08
    virtual unsigned int getEndSegment() const = 0;             // slot 0x0C
    virtual const Condition &getCondition() const = 0;          // slot 0x10
    virtual TransitionType getTransitionType() const = 0;       // slot 0x14

    unsigned int m_id;                              // 0x04
}; // size 0x8

// The repository of the music themes. Slots: retail __vt__Q24FMOD15ThemeRepository (named after
// __vt__Q24FMOD19CoreThemeRepository).
class ThemeRepository {
public:
    static ThemeRepository *repository();

    // vtable pointer at 0x00: the first virtual below
    virtual ~ThemeRepository() {}                               // slot 0x08
    virtual Theme *getTheme( unsigned int id ) const = 0;       // slot 0x0C
};

// The repository of the links between segments. Slots: retail __vt__Q24FMOD14LinkRepository (named after
// __vt__Q24FMOD18CoreLinkRepository).
class LinkRepository {
public:
    static LinkRepository *repository();

    // vtable pointer at 0x00: the first virtual below
    virtual ~LinkRepository() {}                                // slot 0x08
    virtual Link *getLink( unsigned int id ) const = 0;         // slot 0x0C
    virtual FMOD_RESULT getLinksFromSegment( unsigned int id, unsigned int *links, int &count ) const = 0;   // slot 0x10
};

// A list of music entities (cues or parameters). Layout: Gormiti DWARF (sibling.exe types MusicEntityListing).
class MusicEntityListing {
public:
    // Whether entity is one of this listing's.
    bool validate( const FMOD_MUSIC_ENTITY *entity ) const;
    // The first entity from start on whose name matches filter (all of them when filter is NULL).
    FMOD_MUSIC_ENTITY *find( const FMOD_MUSIC_ENTITY *start, const char *filter ) const;

    int m_count;                                    // 0x00
    FMOD_MUSIC_ENTITY *m_listing;                   // 0x04
};

class Parameter {
public:
    // vtable pointer at 0x00: the first virtual below
    virtual ~Parameter();                           // slot 0x08
    virtual void setValue( float value );           // slot 0x0C
    virtual float getValue() const;                 // slot 0x10

    unsigned int m_id;                              // 0x04
};

class ParameterRepository {
public:
    // The repository of the running Event system.
    static ParameterRepository *repository();

    // vtable pointer at 0x00: the first virtual below
    virtual ~ParameterRepository();                 // slot 0x08
    virtual Parameter *getParameter( unsigned int id ) const;   // slot 0x0C
    virtual MusicEntityListing getMusicEntityListing() const;   // slot 0x10
};

// The repository of the music cues. Only the slots the music system calls are declared; the slot list is
// that of the retail CoreCueRepository vtable (the base part of the derived table).
class CueRepository {
public:
    static CueRepository *repository();

    // vtable pointer at 0x00: the first virtual below
    virtual ~CueRepository();                       // slot 0x08
    virtual MusicEntityListing getMusicEntityListing() const;   // slot 0x0C
};

// The repository of the music scenes; slot list as for CueRepository (retail CoreSceneRepository vtable).
class SceneRepository {
public:
    static SceneRepository *repository();

    // vtable pointer at 0x00: the first virtual below
    virtual ~SceneRepository();                     // slot 0x08
    virtual Scene *getScene( unsigned int id ) const;           // slot 0x0C
};

// The repository of the music segments; slot list of the retail CoreSegmentRepository vtable (the base part
// of the derived table).
class SegmentRepository {
public:
    static SegmentRepository *repository();

    // vtable pointer at 0x00: the first virtual below
    virtual ~SegmentRepository();                   // slot 0x08
    virtual Segment *getSegment( unsigned int id ) const;       // slot 0x0C
    virtual FMOD_RESULT loadSoundData( FMOD_EVENT_RESOURCE resource, unsigned int mode );   // slot 0x10
    virtual FMOD_RESULT freeSoundData( bool waituntilready );   // slot 0x14
};

// The core music repositories (fmod_compositioncore.cpp, asm-only): only the static each one releases its
// contents with is declared, which EventProjectI::release calls. Names from the retail symbols.
class CoreLinkRepository {
public:
    static FMOD_RESULT releaseRepository();
};

class CoreCueRepository {
public:
    static FMOD_RESULT releaseRepository();
};

class CoreParameterRepository {
public:
    static FMOD_RESULT releaseRepository();
};

class CoreSceneRepository {
public:
    static FMOD_RESULT releaseRepository();
};

class CoreThemeRepository {
public:
    static FMOD_RESULT releaseRepository();
};

class CoreTimelineRepository {
public:
    static FMOD_RESULT releaseRepository();
};

class CoreSegmentRepository {
public:
    static FMOD_RESULT releaseRepository();
};

} // namespace FMOD

#endif /* _FMOD_COMPOSITIONCORE_H */
