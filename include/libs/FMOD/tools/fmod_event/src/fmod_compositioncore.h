// Reference: SHSM include/fmod/fmod_compositioncore.h
/*
 * FMOD::Parameter and FMOD::ParameterRepository: a composition parameter and the registry that finds it.
 * Only what composition conditions use is declared; the slot lists are those of the retail
 * CoreParameter and CoreParameterRepository vtables (the base part of the derived tables).
 * Header named after the Gormiti unit (fmod_compositioncore.cpp); layout: Gormiti DWARF
 * (sibling.exe types Parameter, ParameterRepository).
 */
#ifndef _FMOD_COMPOSITIONCORE_H
#define _FMOD_COMPOSITIONCORE_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_event.h>

namespace FMOD {

class Scene;
class Condition;
class PlaybackHelper;
class SegmentInstance;
class SampleContainer;
class TransitionType;

// Where a time may be quantized to: a set of flags (free, bar, beat). Layout: Gormiti DWARF
// (sibling.exe types Quantization); flag objects: the retail symbols.
class Quantization {
public:
    static const Quantization FREE_FLAG;
    static const Quantization BAR_FLAG;
    static const Quantization BEAT_FLAG;

    static Quantization fromTransitionType( const TransitionType &type );  // no copy in retail (dead-stripped)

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

// A piece of music the segment players queue. Slots: retail __vt__Q24FMOD7Segment (the pure slots
// named after __vt__Q24FMOD11CoreSegment); layout: Gormiti DWARF (sibling.exe types Segment).
class Segment {
public:
    struct TimeSignature {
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
    virtual ~Segment();                             // slot 0x08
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
