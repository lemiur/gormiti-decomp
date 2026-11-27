// Reference: SHSM src/fmod/fmod_musicengine.cpp
// Parked (NonMatching): 34/37 exact; update, beginTheme and beginDefaultTransition stop at register/schedule walls
// in their inlined helpers (see their header comments).
/*
 * fmod_musicengine.cpp: FMOD::MusicEngine, the Event system's music player. It drives a primary segment
 * player and secondary ones through the themes the music state asks for, and keeps the state they are
 * evaluated against: the primary state's theme stack and active cues, and the tempo the players sync to.
 * The small helpers of the state classes are inlined into their callers; their out-of-line copies are
 * dead-stripped in retail (Gormiti map: UNUSED, in the order kept here).
 */
// Unit name and boundary: Gormiti link map (fmod_event.a fmod_musicengine.obj)

#include <new>

#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositionconditions.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositioncore.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_musicengine.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_musicsystemi.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_segmentplayer.h>

namespace FMOD {

namespace {

/*
====================
getStartSegment

The first of the theme's start segments whose condition holds in state, or 0 when none does.
====================
*/
FMOD_RESULT getStartSegment( unsigned int theme_id, const MusicState &state,
                             unsigned int *segment ) {
    Theme *theme = ThemeRepository::repository()->getTheme( theme_id );
    if ( theme == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    unsigned int segments[32];
    int count = 32;
    CHECK_RESULT( theme->getStartSegments( segments, count ) );

    *segment = 0;

    for ( int i = 0; i < count; i++ ) {
        Condition condition;
        CHECK_RESULT( theme->getSegmentCondition( segments[i], condition ) );

        bool active;
        CHECK_RESULT( condition.evaluate( state, active ) );

        if ( active ) {
            *segment = segments[i];
            break;
        }
    }

    return FMOD_OK;
} // 0x804D4424

} // namespace

/*
====================
CueStateTable::init
====================
*/
FMOD_RESULT CueStateTable::init() {
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
CueStateTable::release

Frees every cue entry. Evidence for the body: MusicEngine::release inlines it.
====================
*/
FMOD_RESULT CueStateTable::release() {
    LinkedListNode *node = m_cuestates.mNodeNext;
    while ( node != &m_cuestates ) {
        LinkedListNode *next = node->mNodeNext;
#line 79
        FMOD_Memory_Free( node );
        node = next;
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
CueStateTable::clear

Frees every cue entry and leaves the table empty. Evidence for the body: MusicEngine::reset inlines it.
====================
*/
FMOD_RESULT CueStateTable::clear() {
    CHECK_RESULT( release() );
    m_cuestates.initNode();
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
CueStateTable::activateCue

The first begin of a cue creates its entry; each begin counts one more. Evidence for the body:
MusicEngine::beginCue inlines it.
====================
*/
FMOD_RESULT CueStateTable::activateCue( unsigned int cue ) {
    CueState *state = findCue( cue );
    if ( state == NULL ) {
#line 102
        state = new ( FMOD_Memory_Alloc( sizeof( CueState ) ) ) CueState;
        if ( state == NULL ) {
            return FMOD_ERR_MEMORY;
        }
        state->m_cue = cue;
        state->addBefore( &m_cuestates );
    }
    state->m_count++;
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
CueStateTable::deactivateCue

Ends one begin of a cue; the entry stays in the table with its count. Evidence for the body:
MusicEngine::endCue inlines it.
====================
*/
FMOD_RESULT CueStateTable::deactivateCue( unsigned int cue ) {
    CueState *state = findCue( cue );
    if ( state != NULL ) {
        state->m_count--;
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
CueStateTable::getActivationCount

The begins of a cue not yet ended. Evidence for the body: MusicStatePrimary::isCueActive inlines it.
====================
*/
unsigned int CueStateTable::getActivationCount( unsigned int cue ) const {
    CueState *state = findCue( cue );
    if ( state != NULL ) {
        return state->m_count;
    }
    return 0;
} // no copy in retail (dead-stripped or inlined)

/*
====================
CueStateTable::findCue

The entry of a cue, or NULL when the cue has none.
====================
*/
CueState *CueStateTable::findCue( unsigned int cue ) const {
    LinkedListNode *node;
    for ( node = m_cuestates.mNodeNext; node != &m_cuestates; node = node->mNodeNext ) {
        if ( static_cast<CueState *>( node )->m_cue == cue ) {
            break;
        }
    }
    if ( node == &m_cuestates ) {
        return NULL;
    }
    return static_cast<CueState *>( node );
} // no copy in retail (dead-stripped or inlined)

/*
====================
ThemeStack::ThemeStack
====================
*/
ThemeStack::ThemeStack() : m_max_length( 0 ), m_length( 0 ), m_next_stack_id( 0 ), m_stack( NULL ) {
} // no copy in retail (dead-stripped or inlined)

/*
====================
ThemeStack::ThemeStack

Allocates room for max_length themes. Modelled on ThemeStack::init; evidence for the body: the
"fmod_musicengine.cpp" string of its allocation, which only it owns (its call line is unconfirmed).
====================
*/
ThemeStack::ThemeStack( int max_length ) {
    init( max_length );
} // no copy in retail (dead-stripped)

/*
====================
ThemeStack::init

Allocates room for max_length themes; stack ids start at 1. Evidence for the body: MusicEngine::init
inlines it.
====================
*/
FMOD_RESULT ThemeStack::init( int max_length ) {
    m_max_length = max_length;
    m_length = 0;
    m_stack = NULL;
    m_next_stack_id = 1;
#line 215
    m_stack = (StackItem *)FMOD_Memory_Calloc( max_length * sizeof( StackItem ) );
    if ( m_stack == NULL ) {
        return FMOD_ERR_MEMORY;
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
ThemeStack::release

Evidence for the body: MusicEngine::release inlines it.
====================
*/
FMOD_RESULT ThemeStack::release() {
    if ( m_stack != NULL ) {
#line 230
        FMOD_Memory_Free( m_stack );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
ThemeStack::addItem

Pushes a theme when there is room; returns its stack id, or 0 when the stack is full. Evidence for the
body: MusicStatePrimary::addTheme inlines it.
====================
*/
unsigned int ThemeStack::addItem( unsigned int theme_id ) {
    if ( m_length < m_max_length ) {
        m_stack[m_length].theme_id = theme_id;
        m_stack[m_length].stack_id = m_next_stack_id;
        m_next_stack_id++;
        m_length++;
        return m_stack[m_length - 1].stack_id;
    }
    return 0;
} // no copy in retail (dead-stripped or inlined)

/*
====================
ThemeStack::removeItem

Removes the theme with the given stack id, moving the entries above it down. Evidence for the body:
MusicStatePrimary::removeTheme inlines it.
====================
*/
FMOD_RESULT ThemeStack::removeItem( unsigned int stack_id ) {
    unsigned int i;
    for ( i = 0; i < m_length; i++ ) {
        if ( m_stack[i].stack_id == stack_id ) {
            break;
        }
    }
    if ( i < m_length ) {
        m_length--;
        for ( ; i < m_length; i++ ) {
            m_stack[i] = m_stack[i + 1];
        }
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
ThemeStack::clear
====================
*/
void ThemeStack::clear() {
    m_length = 0;
} // no copy in retail (dead-stripped or inlined)

/*
====================
ThemeStack::getTop

Copies the top entry to item, or clears item when the stack is empty. Evidence for the body:
MusicStatePrimary::getThemeStackTop inlines it.
====================
*/
void ThemeStack::getTop( StackItem *item ) const {
    if ( m_length != 0 ) {
        *item = m_stack[m_length - 1];
    } else {
        item->theme_id = 0;
        item->stack_id = 0;
    }
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStatePrimary::MusicStatePrimary

Evidence for the body: MusicEngine::MusicEngine inlines it.
====================
*/
MusicStatePrimary::MusicStatePrimary() {
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStatePrimary::init

Evidence for the body: MusicEngine::init inlines it.
====================
*/
FMOD_RESULT MusicStatePrimary::init( unsigned int maxthemes ) {
    CHECK_RESULT( m_themestack.init( maxthemes ) );
    CHECK_RESULT( m_cuestates.init() );
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStatePrimary::release

Evidence for the body: MusicEngine::release inlines it.
====================
*/
FMOD_RESULT MusicStatePrimary::release() {
    CHECK_RESULT( m_themestack.release() );
    CHECK_RESULT( m_cuestates.release() );
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStatePrimary::clear

Evidence for the body: MusicEngine::reset inlines it.
====================
*/
FMOD_RESULT MusicStatePrimary::clear() {
    m_themestack.clear();
    CHECK_RESULT( m_cuestates.clear() );
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStatePrimary::addTheme

Adds a theme on top of the stack; handle receives its stack id (0 when the stack is full).
====================
*/
FMOD_RESULT MusicStatePrimary::addTheme( unsigned int theme, unsigned int *handle ) {
    unsigned int stack_id = m_themestack.addItem( theme );

    if ( handle != NULL ) {
        *handle = stack_id;
    }

    return FMOD_OK;
} // 0x804D45E4

/*
====================
MusicStatePrimary::removeTheme
====================
*/
FMOD_RESULT MusicStatePrimary::removeTheme( unsigned int handle ) {
    m_themestack.removeItem( handle );

    return FMOD_OK;
} // 0x804D465C

/*
====================
MusicStatePrimary::activateCue

Evidence for the body: MusicEngine::beginCue inlines it.
====================
*/
FMOD_RESULT MusicStatePrimary::activateCue( unsigned int cue ) {
    return m_cuestates.activateCue( cue );
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStatePrimary::deactivateCue

Evidence for the body: MusicEngine::endCue inlines it.
====================
*/
FMOD_RESULT MusicStatePrimary::deactivateCue( unsigned int cue ) {
    return m_cuestates.deactivateCue( cue );
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStatePrimary::isCueActive

A cue is active while it has begun and not yet ended.
====================
*/
bool MusicStatePrimary::isCueActive( unsigned int cue ) const {
    return m_cuestates.getActivationCount( cue ) != 0;
} // 0x804D46E8

/*
====================
MusicStatePrimary::getThemeStackTop

The theme of the top stack entry, or 0 when the stack is empty.
====================
*/
unsigned int MusicStatePrimary::getThemeStackTop() const {
    ThemeStack::StackItem item;

    m_themestack.getTop( &item );

    return item.theme_id;
} // 0x804D4740

/*
====================
MusicStatePrimary::getSceneStackTop

The primary state has one scene.
====================
*/
unsigned int MusicStatePrimary::getSceneStackTop() const {
    return 1;
} // 0x804D478C

/*
====================
MusicStateSecondary::MusicStateSecondary

The stack top is left as the caller's storage holds it. Evidence for the body: MusicEngine::init inlines
it (through PlayerEntry::PlayerEntry).
====================
*/
MusicStateSecondary::MusicStateSecondary( const MusicState *primary ) : m_primary( primary ) {
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicStateSecondary::addTheme

The secondary state takes its theme as the stack top, and reports it through handle when asked.
====================
*/
FMOD_RESULT MusicStateSecondary::addTheme( unsigned int theme, unsigned int *handle ) {
    m_themestacktop = theme;
    if ( handle != NULL ) {
        *handle = theme;
    }
    return FMOD_OK;
} // 0x804D4794

/*
====================
MusicStateSecondary::removeTheme

Removing the theme on top clears the stack top.
====================
*/
FMOD_RESULT MusicStateSecondary::removeTheme( unsigned int handle ) {
    if ( handle == m_themestacktop ) {
        m_themestacktop = 0;
    }
    return FMOD_OK;
} // 0x804D47AC

/*
====================
MusicStateSecondary::isCueActive

A cue is active when the primary state has it; a secondary state without a primary has none.
====================
*/
bool MusicStateSecondary::isCueActive( unsigned int cue ) const {
    if ( m_primary != NULL ) {
        return m_primary->isCueActive( cue );
    }
    return false;
} // 0x804D47C8

/*
====================
MusicStateSecondary::getThemeStackTop
====================
*/
unsigned int MusicStateSecondary::getThemeStackTop() const {
    return m_themestacktop;
} // 0x804D47EC

/*
====================
MusicStateSecondary::getSceneStackTop

The scene stack top follows the primary state, or is 0 when there is no primary state.
====================
*/
unsigned int MusicStateSecondary::getSceneStackTop() const {
    if ( m_primary != NULL ) {
        return m_primary->getSceneStackTop();
    }
    return 0;
} // 0x804D47F4

/*
====================
MusicSync::MusicSync

Evidence for the body: MusicEngine::MusicEngine inlines it.
====================
*/
MusicSync::MusicSync() {
    m_time_signature.upper = 0;
    m_time_signature.lower = 0;
    m_beatsperminute = 0.0f;
    m_start_time = 0;
    m_fadestart = 0;
    m_fadelength = 0;
    m_outputrate = 0;
    m_stepsequence = 0;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicSync::~MusicSync

Evidence for the body: MusicSync::clear, inlined into MusicEngine::reset, destroys its cleared copy
without a call.
====================
*/
MusicSync::~MusicSync() {
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicSync::clear

Evidence for the body: MusicEngine::reset inlines it (a cleared copy is built and assigned).
====================
*/
void MusicSync::clear() {
    *this = MusicSync();
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicSync::getCurrentBeat

The bar and beat (both counted from 1) that time falls in, or 0 and 0 before the start or without a
tempo.
====================
*/
void MusicSync::getCurrentBeat( unsigned long long time, int *bar, int *beat ) const {
    if ( m_outputrate == 0 || m_time_signature.lower == 0 || m_time_signature.upper == 0 ) {
        *bar = 0;
        *beat = 0;
        return;
    }
    if ( time < m_start_time ) {
        *bar = 0;
        *beat = 0;
        return;
    }

    float beats_per_second = m_beatsperminute / 60.0f;
    float notes_per_second = beats_per_second * m_time_signature.lower / 4.0f;
    float bars_per_second = notes_per_second / m_time_signature.upper;
    unsigned long long samples_per_note = m_outputrate / notes_per_second + 0.5f;
    unsigned long long samples_per_bar = m_outputrate / bars_per_second + 0.5f;

    unsigned long long offset = time - m_start_time;
    *bar = offset / samples_per_bar + 1;
    *beat = offset % samples_per_bar / samples_per_note + 1;
} // 0x804D4818

/*
====================
MusicSync::setFadeLength

Sets the fade length from milliseconds, in output samples. Evidence for the body:
MusicEngine::beginDefaultTransition inlines it.
====================
*/
void MusicSync::setFadeLength( unsigned int length ) {
    float seconds = length / 1000.0f;
    m_fadelength = m_outputrate * seconds + 0.5f;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicSync::getNextSyncTime

The first time from time on that the sync style allows: the next bar or beat of the music, or time itself
without a tempo.
====================
*/
unsigned long long MusicSync::getNextSyncTime( unsigned long long time, Theme::SyncStyle style ) const {
    if ( m_outputrate == 0 || m_time_signature.lower == 0 || m_time_signature.upper == 0 ) {
        return time;
    }

    Quantization quantization;
    quantization.m_bits = 0;

    switch ( style ) {
        case Theme::NoSync:
            quantization = Quantization::FREE_FLAG;
            break;
        case Theme::SyncToBar:
            quantization = Quantization::BAR_FLAG;
            break;
        case Theme::SyncToStepSequence:
            quantization = Quantization::BEAT_FLAG;
            break;
    }

    return Segment::quantizeTime( true, time, quantization, m_start_time, m_beatsperminute, m_outputrate,
                                  m_time_signature, m_stepsequence, NULL );
} // 0x804D49A4

/*
====================
MusicEngine::MusicEngine

Every member starts cleared; the state and sync members set up their own.
====================
*/
MusicEngine::MusicEngine()
    : m_system( NULL ), m_numplayers( 0 ), m_players( NULL ), m_primary_player( NULL ), m_master_player( NULL ),
      m_paused( false ), m_playing( false ), m_primary_state(), m_musicsync(), m_channelgroup( NULL ),
      m_timer_end( 0 ), m_current_bar( 0 ), m_current_beat( 0 ), m_callback( NULL ), m_callbackdata( NULL ) {
} // 0x804D4A60

/*
====================
MusicEngine::init

Creates the music channel group and one segment player per entry; the first player is the primary and
master player, the one the others sync to. The local player is not in the DWARF (MWCC dropped it).
====================
*/
FMOD_RESULT MusicEngine::init( System *system, unsigned int numplayers, MusicSettings *musicsettings ) {
    m_system = system;
    m_numplayers = numplayers;

    CHECK_RESULT( system->createChannelGroup( "music engine", &m_channelgroup ) );

    musicsettings->setChannelGroup( m_channelgroup );

    if ( m_numplayers > 0 ) {
#line 612
        m_players = (PlayerEntry *)FMOD_Memory_Calloc( m_numplayers * sizeof( PlayerEntry ) );
        if ( m_players == NULL ) {
            return FMOD_ERR_MEMORY;
        }

        int i;
        for ( i = 0; i < m_numplayers; i++ ) {
#line 621
            SegmentPlayer *player = new ( FMOD_Memory_Alloc( sizeof( SegmentPlayer ) ) ) SegmentPlayer;
            CHECK_RESULT( player->init( system, m_channelgroup, 10, musicsettings ) );
            player->m_observer = this;

            new ( &m_players[i] ) PlayerEntry( player, &m_primary_state );
        }

        m_primary_player = m_players;
        m_primary_player->m_state = &m_primary_state;
        m_master_player = m_primary_player;
        m_master_player->m_player->m_sync_target = &m_musicsync;

        for ( i = 0; i < m_numplayers; i++ ) {
            m_players[i].m_player->m_sync_source = &m_musicsync;
        }
    }

    m_primary_state.init( 10 );

    return FMOD_OK;
} // 0x804D4B08

/*
====================
MusicEngine::release

Releases the players, the channel group and the primary state, then frees the engine.
====================
*/
FMOD_RESULT MusicEngine::release() {
    for ( int i = 0; i < m_numplayers; i++ ) {
        CHECK_RESULT( m_players[i].m_player->release() );
    }

#line 653
    FMOD_Memory_Free( m_players );
    CHECK_RESULT( m_channelgroup->release() );
    CHECK_RESULT( m_primary_state.release() );
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // 0x804D4D04

/*
====================
MusicEngine::start
====================
*/
FMOD_RESULT MusicEngine::start() {
    m_playing = true;
    return FMOD_OK;
} // 0x804D4E48

/*
====================
MusicEngine::stop
====================
*/
FMOD_RESULT MusicEngine::stop() {
    for ( int i = 0; i < m_numplayers; i++ ) {
        CHECK_RESULT( m_players[i].m_player->stop() );
    }

    m_playing = false;

    return FMOD_OK;
} // 0x804D4E58

/*
====================
MusicEngine::reset

Stops every player, clears the music state and the sync, and reports the reset to the callback.
====================
*/
FMOD_RESULT MusicEngine::reset() {
    for ( int i = 0; i < m_numplayers; i++ ) {
        CHECK_RESULT( m_players[i].m_player->stop() );
    }

    CHECK_RESULT( m_primary_state.clear() );
    m_musicsync.clear();
    m_timer_end = 0;

    if ( m_callback != NULL ) {
        CHECK_RESULT( m_callback( FMOD_MUSIC_CALLBACKTYPE_RESET, NULL, NULL, m_callbackdata ) );
    }

    return FMOD_OK;
} // 0x804D4ED8

/*
====================
MusicEngine::setVolume
====================
*/
FMOD_RESULT MusicEngine::setVolume( float volume ) {
    CHECK_RESULT( m_channelgroup->setVolume( volume ) );
    return FMOD_OK;
} // 0x804D5068

/*
====================
MusicEngine::getVolume
====================
*/
FMOD_RESULT MusicEngine::getVolume( float *volume ) {
    CHECK_RESULT( m_channelgroup->getVolume( volume ) );
    return FMOD_OK;
} // 0x804D50A0

/*
====================
MusicEngine::setPaused
====================
*/
FMOD_RESULT MusicEngine::setPaused( bool paused ) {
    m_paused = paused;

    for ( int i = 0; i < m_numplayers; i++ ) {
        CHECK_RESULT( m_players[i].m_player->m_buffer.setPaused( paused ) );
    }

    return FMOD_OK;
} // 0x804D50D8

/*
====================
MusicEngine::getPaused
====================
*/
FMOD_RESULT MusicEngine::getPaused( bool *paused ) {
    if ( paused == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }
    *paused = m_paused;
    return FMOD_OK;
} // 0x804D5168

/*
====================
MusicEngine::setMute
====================
*/
FMOD_RESULT MusicEngine::setMute( bool mute ) {
    CHECK_RESULT( m_channelgroup->setMute( mute ) );
    return FMOD_OK;
} // 0x804D5188

/*
====================
MusicEngine::getMute
====================
*/
FMOD_RESULT MusicEngine::getMute( bool *mute ) {
    CHECK_RESULT( m_channelgroup->getMute( mute ) );
    return FMOD_OK;
} // 0x804D51C0

/*
====================
MusicEngine::getInfo

The music is starving when any player's buffer is.
====================
*/
FMOD_RESULT MusicEngine::getInfo( FMOD_MUSIC_INFO *info ) {
    info->starving = false;

    for ( int i = 0; i < m_numplayers; i++ ) {
        bool starving;
        CHECK_RESULT( m_players[i].m_player->m_buffer.getStarving( &starving ) );
        if ( starving ) {
            info->starving = true;
        }
    }

    return FMOD_OK;
} // 0x804D51F8

/*
====================
MusicEngine::setCallback
====================
*/
FMOD_RESULT MusicEngine::setCallback( FMOD_MUSIC_CALLBACK callback, void *userdata ) {
    m_callback = callback;
    m_callbackdata = userdata;
    return FMOD_OK;
} // 0x804D5288

/*
====================
MusicEngine::update

Runs the transition timer: once the primary player has reached the theme on top of the stack the timer
stops, and when it runs out first the default transition to that theme begins. Then reports a new bar
or beat to the callback, hands the master role to a secondary player with queued segments when the
master has stopped, and updates every player; a secondary player that has stopped falls back to its own
state.
Not exact (register/schedule): in the inlined switchMasterPlayer retail holds the old master in r5 and the
cleared sync target in r4; this compile swaps the two (the helper spellings tried do not move it); and retail
keeps segment in r29, current_segment with target_theme in r30, which this compile swaps.
====================
*/
FMOD_RESULT MusicEngine::update() {
    FMOD_UINT64P time;

    CHECK_RESULT( m_system->getDSPClock( &time.mHi, &time.mLo ) );

    if ( m_timer_end != 0 ) {
        unsigned int current_segment = m_primary_player->m_player->m_buffer.getStartSegment();
        Segment *segment = NULL;
        if ( current_segment != 0 ) {
            segment = SegmentRepository::repository()->getSegment( current_segment );
        }

        unsigned int target_theme = m_primary_state.getThemeStackTop();
        if ( segment != NULL && target_theme == segment->getTheme() ) {
            m_timer_end = 0;
        } else if ( segment == NULL || time.mValue > m_timer_end ) {
            CHECK_RESULT( beginDefaultTransition( target_theme ) );
            m_timer_end = 0;
        }
    }

    int bar, beat;
    m_musicsync.getCurrentBeat( time.mValue, &bar, &beat );

    if ( bar != m_current_bar || beat != m_current_beat ) {
        if ( bar != 0 && beat != 0 && m_callback != NULL ) {
            CHECK_RESULT( m_callback( FMOD_MUSIC_CALLBACKTYPE_BEAT, (void *)bar, (void *)beat, m_callbackdata ) );
        }
        m_current_bar = bar;
        m_current_beat = beat;
    }

    if ( !m_master_player->m_player->m_buffer.isPlaying() ) {
        PlayerEntry *player = findSecondaryPlayer( false );
        if ( player != NULL ) {
            CHECK_RESULT( switchMasterPlayer( player ) );
        }
    }

    CHECK_RESULT( m_master_player->m_player->update() );

    for ( int i = 0; i < m_numplayers; i++ ) {
        if ( &m_players[i] != m_master_player ) {
            CHECK_RESULT( m_players[i].m_player->update() );
        }
        if ( &m_players[i] != m_primary_player && !m_players[i].m_player->m_buffer.isPlaying() ) {
            m_players[i].m_state = &m_players[i].m_secondarystate;
        }
    }

    return FMOD_OK;
} // 0x804D5298

/*
====================
MusicEngine::beginTheme

Starts a theme. A sequence theme is pushed on the primary state: an idle primary player starts on it at
once with the sync cleared, a playing one moves to it through the theme's transition, after the theme's
timeout when it has one. An overlay theme plays on a secondary player, the one already on the theme or
else an empty one, which becomes the master player while the master is not playing. stack_entry
receives the state and stack id the theme was pushed with.
Not matched (wall: register/schedule): in the inlined findSecondaryPlayer loop retail gives the counter r26 and
the element offset r25 (ours swaps them), and in the second inlined switchMasterPlayer the NULL r4 and the
master player r5 (ours swaps them).
====================
*/
FMOD_RESULT MusicEngine::beginTheme( unsigned int theme_id, ThemeStackEntry *stack_entry ) {
    Theme *theme = ThemeRepository::repository()->getTheme( theme_id );
    if ( theme == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    Theme::StartMode startmode = theme->getStartMode();

    if ( startmode == Theme::Sequence ) {
        unsigned int stack_id;
        CHECK_RESULT( m_primary_state.addTheme( theme_id, &stack_id ) );

        stack_entry->m_stack_id = stack_id;
        stack_entry->m_state = &m_primary_state;

        if ( m_playing ) {
            if ( !m_primary_player->m_player->m_buffer.isPlaying() ) {
                m_musicsync.clear();
                CHECK_RESULT( switchMasterPlayer( m_primary_player ) );
                CHECK_RESULT( m_primary_player->m_player->start() );
            } else if ( theme->getTransitionStyle() != Theme::NoTransition ) {
                unsigned int timeout = theme->getTimeout();

                if ( timeout != 0 ) {
                    CHECK_RESULT( startTransitionTimer( timeout ) );
                } else {
                    CHECK_RESULT( beginDefaultTransition( theme_id ) );
                    m_timer_end = 0;
                }
            }
        }
    } else if ( startmode == Theme::Overlay ) {
        if ( m_playing ) {
            PlayerEntry *entry = findSecondaryPlayerWithTheme( theme_id );
            if ( entry == NULL ) {
                entry = findSecondaryPlayer( true );
            }

            if ( entry != NULL ) {
                unsigned int stack_id;
                CHECK_RESULT( entry->m_secondarystate.addTheme( theme_id, &stack_id ) );

                stack_entry->m_stack_id = stack_id;
                stack_entry->m_state = &entry->m_secondarystate;

                entry->m_player->m_sync_style = theme->getSyncStyle();
                CHECK_RESULT( entry->m_player->start() );

                if ( !m_master_player->m_player->m_buffer.isPlaying() ) {
                    CHECK_RESULT( switchMasterPlayer( entry ) );
                }
            }
        }
    }

    return FMOD_OK;
} // 0x804D55A8

/*
====================
MusicEngine::endTheme

Removes the entry's theme from its state. When that changes the top of the primary stack, the timer for
the transition to the new top theme starts, or stops when the stack is empty.
====================
*/
FMOD_RESULT MusicEngine::endTheme( const ThemeStackEntry &stack_entry ) {
    unsigned int old_stacktop = m_primary_state.getThemeStackTop();

    if ( stack_entry.m_state != NULL && stack_entry.m_stack_id != 0 ) {
        CHECK_RESULT( stack_entry.m_state->removeTheme( stack_entry.m_stack_id ) );
    }

    unsigned int new_stacktop = m_primary_state.getThemeStackTop();

    if ( new_stacktop != old_stacktop ) {
        if ( new_stacktop != 0 ) {
            Theme *theme = ThemeRepository::repository()->getTheme( new_stacktop );
            if ( theme == NULL ) {
                return FMOD_ERR_INTERNAL;
            }

            startTransitionTimer( theme->getTimeout() );
        } else {
            m_timer_end = 0;
        }
    }

    return FMOD_OK;
} // 0x804D5A40

/*
====================
MusicEngine::beginCue
====================
*/
FMOD_RESULT MusicEngine::beginCue( unsigned int cue_id ) {
    return m_primary_state.activateCue( cue_id );
} // 0x804D5BE0

/*
====================
MusicEngine::endCue
====================
*/
FMOD_RESULT MusicEngine::endCue( unsigned int cue_id ) {
    return m_primary_state.deactivateCue( cue_id );
} // 0x804D5CD8

/*
====================
MusicEngine::startTransitionTimer

Sets the transition timer to run out timeout milliseconds from now. Evidence for the body: endTheme
and beginTheme inline it.
====================
*/
FMOD_RESULT MusicEngine::startTransitionTimer( unsigned long long timeout ) {
    FMOD_UINT64P time;
    CHECK_RESULT( m_system->getDSPClock( &time.mHi, &time.mLo ) );

    int outputrate;
    CHECK_RESULT( m_system->getSoftwareFormat( &outputrate, NULL, NULL, NULL, NULL, NULL ) );

    m_timer_end = time.mValue + (unsigned long long)( timeout / 1000.0f * outputrate + 0.5f );

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicEngine::beginDefaultTransition

Moves the primary player to target_theme the way the theme asks: at the end of the current segment, by
queueing the theme's start segment on the primary player, or as a crossfade, by making a secondary player
(one already on the theme, else an idle one) the new primary and master player and fading the old one out.
Wall (register/schedule): r27/r28 swapped in the inlined findSecondaryPlayerWithTheme and findSecondaryPlayer
loops (i against the start segment id and the strength-reduced offset).
====================
*/
FMOD_RESULT MusicEngine::beginDefaultTransition( unsigned int target_theme ) {
    unsigned int segment_id;
    CHECK_RESULT( getStartSegment( target_theme, m_primary_state, &segment_id ) );

    Theme *target = ThemeRepository::repository()->getTheme( target_theme );
    Theme::TransitionStyle transition = target->getTransitionStyle();
    if ( transition == Theme::SegmentEnd ) {
        CHECK_RESULT( m_primary_player->m_player->clearQueue() );

        if ( segment_id != 0 ) {
            CHECK_RESULT( m_primary_player->m_player->addSegment( segment_id ) );
        }
    } else if ( transition == Theme::Crossfade ) {
        PlayerEntry *new_primary = NULL;

        if ( segment_id != 0 ) {
            new_primary = findSecondaryPlayerWithTheme( target_theme );
        }

        if ( new_primary == NULL ) {
            new_primary = findSecondaryPlayer( true );
            if ( new_primary == NULL ) {
                return FMOD_OK;
            }

            CHECK_RESULT( new_primary->m_player->m_channelgroup->setVolume( 0.0f ) );
        }

        m_musicsync.m_fadestart = 0;
        m_musicsync.setFadeLength( target->getCrossfadeLength() );

        CHECK_RESULT( switchMasterPlayer( new_primary ) );

        m_primary_player->m_player->m_helper.setFadeout( true );

        if ( segment_id != 0 ) {
            new_primary->m_player->m_sync_style = target->getSyncStyle();
            new_primary->m_player->m_helper.setFadein( true );
            new_primary->m_player->start();
        } else {
            FMOD_UINT64P time;
            CHECK_RESULT( m_system->getDSPClock( &time.mHi, &time.mLo ) );

            time.mValue = m_musicsync.getNextSyncTime( time.mValue, target->getSyncStyle() );
            m_musicsync.m_fadestart = time.mValue;
        }

        new_primary->m_state = &m_primary_state;
        m_primary_player = new_primary;
    }

    return FMOD_OK;
} // 0x804D5D28

/*
====================
MusicEngine::switchMasterPlayer

Makes player the master player, the one whose playback sets the music sync. Evidence for the body:
MusicEngine::update, beginTheme and beginDefaultTransition inline it.
====================
*/
FMOD_RESULT MusicEngine::switchMasterPlayer( PlayerEntry *player ) {
    if ( player == NULL ) {
        return FMOD_ERR_INTERNAL;
    }

    m_master_player->m_player->m_sync_target = NULL;
    player->m_player->m_sync_target = &m_musicsync;
    m_master_player = player;

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicEngine::PlayerEntry::PlayerEntry

A player starts in its own secondary state, which follows primary; the player asks the entry for its
next segments. Evidence for the body: MusicEngine::init inlines it.
====================
*/
MusicEngine::PlayerEntry::PlayerEntry( SegmentPlayer *player, const MusicState *primary )
    : m_player( player ), m_state( &m_secondarystate ), m_secondarystate( primary ) {
    player->m_query = this;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicEngine::findSecondaryPlayer

The first player other than the primary one whose queue is empty (or not, as empty says), or NULL.
Evidence for the body: update (empty false), beginTheme and beginDefaultTransition (empty true) inline it.
====================
*/
MusicEngine::PlayerEntry *MusicEngine::findSecondaryPlayer( bool empty ) {
    for ( int i = 0; i < m_numplayers; i++ ) {
        if ( &m_players[i] != m_primary_player && m_players[i].m_player->isEmpty() == empty ) {
            return &m_players[i];
        }
    }
    return NULL;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicEngine::findSecondaryPlayerWithTheme

The first player other than the primary one that is on theme, by its own state or by the segment it
starts with, or NULL. Evidence for the body: beginTheme and beginDefaultTransition inline it.
====================
*/
MusicEngine::PlayerEntry *MusicEngine::findSecondaryPlayerWithTheme( unsigned int theme ) {
    for ( int i = 0; i < m_numplayers; i++ ) {
        PlayerEntry *player = &m_players[i];
        if ( player != m_primary_player ) {
            if ( player->m_secondarystate.getThemeStackTop() == theme ) {
                return player;
            }

            unsigned int segment_id = player->m_player->m_buffer.getStartSegment();
            Segment *segment = SegmentRepository::repository()->getSegment( segment_id );
            if ( segment != NULL && segment->getTheme() == theme ) {
                return player;
            }
        }
    }
    return NULL;
} // no copy in retail (dead-stripped or inlined)

/*
====================
MusicEngine::updatePosition
====================
*/
FMOD_RESULT MusicEngine::updatePosition( unsigned int, unsigned int ) {
    return FMOD_OK;
} // 0x804D6128

/*
====================
MusicEngine::startSegment

Reports the start of a segment to the callback.
====================
*/
FMOD_RESULT MusicEngine::startSegment( unsigned int segment ) {
    if ( m_callback != NULL ) {
        CHECK_RESULT( m_callback( FMOD_MUSIC_CALLBACKTYPE_SEGMENT_START, (void *)segment, NULL, m_callbackdata ) );
    }
    return FMOD_OK;
} // 0x804D6130

/*
====================
MusicEngine::endSegment

Reports the end of a segment to the callback.
====================
*/
FMOD_RESULT MusicEngine::endSegment( unsigned int segment ) {
    if ( m_callback != NULL ) {
        CHECK_RESULT( m_callback( FMOD_MUSIC_CALLBACKTYPE_SEGMENT_END, (void *)segment, NULL, m_callbackdata ) );
    }
    return FMOD_OK;
} // 0x804D617C

/*
====================
MusicEngine::PlayerEntry::getNextSegment

The segment to play after current_segment, or 0: with no current segment, the start segment of the theme
on top of the entry's state; otherwise the end segment of the first link from current_segment that filter
allows and whose condition holds. Without a theme, a stop segment of the segment's own theme has none.
====================
*/
FMOD_RESULT MusicEngine::PlayerEntry::getNextSegment( unsigned int current_segment, const LinkFilter &filter,
                                                      unsigned int *next_segment ) const {
    *next_segment = 0;

    if ( current_segment == 0 ) {
        unsigned int theme_id = m_state->getThemeStackTop();
        if ( theme_id != 0 ) {
            CHECK_RESULT( getStartSegment( theme_id, *m_state, next_segment ) );
        }
        return FMOD_OK;
    }

    if ( m_state->getThemeStackTop() == 0 ) {
        Segment *segment = SegmentRepository::repository()->getSegment( current_segment );
        if ( segment == NULL ) {
            return FMOD_ERR_INTERNAL;
        }

        Theme *theme = ThemeRepository::repository()->getTheme( segment->getTheme() );
        if ( theme == NULL ) {
            return FMOD_ERR_INTERNAL;
        }

        bool stopsegment;
        CHECK_RESULT( theme->isStopSegment( current_segment, stopsegment ) );
        if ( stopsegment ) {
            return FMOD_OK;
        }
    }

    unsigned int links[32];
    int count = 32;
    CHECK_RESULT( LinkRepository::repository()->getLinksFromSegment( current_segment, links, count ) );

    for ( int i = 0; i < count; i++ ) {
        Link *link = LinkRepository::repository()->getLink( links[i] );
        if ( link == NULL ) {
            return FMOD_ERR_INTERNAL;
        }

        if ( filter.allows( link ) ) {
            bool active;
            CHECK_RESULT( link->getCondition().evaluate( *m_state, active ) );

            if ( active ) {
                *next_segment = link->getEndSegment();
                return FMOD_OK;
            }
        }
    }

    return FMOD_OK;
} // 0x804D61C8

} // namespace FMOD
