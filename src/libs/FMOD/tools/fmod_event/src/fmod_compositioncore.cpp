// Parked (NonMatching): 39/45 exact; SegmentInstance::release, getTransition, update and stop, calcBeatTime and Segment::quantizeTime stop at register/schedule walls (see their header comments).
/*
 * fmod_compositioncore.cpp: the composition core of the Event system's music player. Sample containers pick
 * the sample each instance plays (SampleContainerState) and their instances schedule it on the DSP clock;
 * segments create their instances and quantize times to their bars and beats; the repositories that find
 * the composition entities come from the installed CoreFactory. Small helpers are inlined into their callers;
 * their out-of-line copies are dead-stripped in retail (Gormiti map: UNUSED, in the order kept here).
 * Parts reconstructed by two workers: the sample container and segment functions, and the segment instance
 * and timeline functions.
 */
// Unit name and boundary: Gormiti link map (fmod_event.a fmod_compositioncore.obj)

#include <alloca.h>
#include <new>
#include <stdlib.h>

#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_string.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositioncore.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_segmentplayer.h>

namespace FMOD {

static CoreFactory *g_corefactory;

/*
====================
Timeline::startInstance

One more segment instance runs on the timeline; the first one starts it at start_time. Evidence for the
body: SegmentInstance::start inlines it (through startTimeline).
====================
*/
void Timeline::startInstance( unsigned long long start_time ) {
    if ( m_numinstances == 0 ) {
        m_start_time = start_time;
    }
    m_numinstances++;
} // no copy in retail (dead-stripped or inlined)

/*
====================
Timeline::endInstance

Evidence for the body: SegmentInstance::release, stop and update inline it (through endTimeline).
====================
*/
void Timeline::endInstance() {
    m_numinstances--;
} // no copy in retail (dead-stripped or inlined)

/*
====================
Timeline::getPosition

How far the timeline has run at time, or 0 while no instance runs it or before it started. Evidence for
the body: SegmentInstance::cache inlines it.
====================
*/
unsigned long long Timeline::getPosition( unsigned long long time ) const {
    if ( m_numinstances > 0 && time >= m_start_time ) {
        return time - m_start_time;
    }
    return 0;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerState::init

Evidence for the body: SampleContainer::calcNextState inlines it.
====================
*/
FMOD_RESULT SampleContainerState::init( const SampleContainer *container, const SampleContainerState *prev ) {
    m_container = container;

    if ( prev != NULL && prev->m_container != m_container ) {
        return FMOD_ERR_INTERNAL;
    }

    CHECK_RESULT( calcNextState( prev ) );

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerState::release

Frees the shuffle list and the state itself. Evidence for the body: SampleContainerInstance::release inlines it.
====================
*/
FMOD_RESULT SampleContainerState::release() {
    if ( m_shufflelist != NULL ) {
#line 122
        FMOD_Memory_Free( m_shufflelist );
    }

#line 125
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerState::getSampleIndex

The index of the container's sample to play: through the shuffle list when there is one.
====================
*/
int SampleContainerState::getSampleIndex() const {
    if ( m_sampleindex < 0 ) {
        return m_sampleindex;
    }

    if ( m_shufflelist != NULL ) {
        return m_shufflelist[m_sampleindex];
    }

    return m_sampleindex;
} // 0x804A64D0

/*
====================
SampleContainerState::setShuffleList

Keeps a copy of shufflelist (one entry per sample of the container), or none when it is NULL. Evidence for the
body: SampleContainerState::calcNextState inlines it twice.
====================
*/
FMOD_RESULT SampleContainerState::setShuffleList( const int *shufflelist ) {
    if ( m_shufflelist != NULL ) {
#line 151
        FMOD_Memory_Free( m_shufflelist );
    }

    if ( shufflelist != NULL ) {
#line 157
        m_shufflelist = (int *)FMOD_Memory_Alloc( m_container->sampleCount() * sizeof( int ) );
        if ( m_shufflelist == NULL ) {
            return FMOD_ERR_MEMORY;
        }

        for ( unsigned int i = 0; i < m_container->sampleCount(); i++ ) {
            m_shufflelist[i] = shufflelist[i];
        }
    } else {
        m_shufflelist = NULL;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
shuffle

Fills list with 0 .. count - 1 in a random order. Name invented: the loops are inlined into
SampleContainerState::calcNextState and have no copy of their own.
====================
*/
static inline void shuffle( int *list, unsigned int count ) {
    unsigned int i;
    for ( i = 0; i < count; i++ ) {
        list[i] = i;
    }

    for ( i = count - 1; i != 0; i-- ) {
        unsigned int j = rand() % i;
        int swap = list[i];
        list[i] = list[j];
        list[j] = swap;
    }
}

/*
====================
SampleContainerState::calcNextState

Picks the sample that follows prev (NULL: the first one) in the container's play mode.
====================
*/
FMOD_RESULT SampleContainerState::calcNextState( const SampleContainerState *prev ) {
    unsigned int count = m_container->sampleCount();

    m_sampleindex = -1;

    if ( count == 0 ) {
        return FMOD_OK;
    }

    switch ( m_container->getPlayMode() ) {
        case SampleContainer::Sequential:
            if ( prev != NULL ) {
                m_sampleindex = ( prev->m_sampleindex + 1 ) % count;
            } else {
                m_sampleindex = 0;
            }
            break;

        case SampleContainer::Random:
        case SampleContainer::RandomNoRepeat:
            m_sampleindex = rand() % count;

            if ( m_container->getPlayMode() == SampleContainer::RandomNoRepeat && prev != NULL &&
                 m_sampleindex == prev->m_sampleindex ) {
                m_sampleindex = ( m_sampleindex + 1 ) % count;
            }
            break;

        case SampleContainer::Shuffled:
            if ( prev == NULL || prev->m_shufflelist == NULL || prev->m_sampleindex >= count - 1 ) {
                int *shufflelist = (int *)alloca( count * sizeof( int ) );

                shuffle( shufflelist, count );

                CHECK_RESULT( setShuffleList( shufflelist ) );
                m_sampleindex = 0;
            } else {
                CHECK_RESULT( setShuffleList( prev->m_shufflelist ) );
                m_sampleindex = prev->m_sampleindex + 1;
            }
            break;
    }

    return FMOD_OK;
} // 0x804A6504

/*
====================
SampleContainerInstance::isChannelValid

Whether the sample's channel is still valid: a channel that has stopped no longer answers getMode. Name
invented; evidence for an inline helper: release, stop, pause and setEndTime each materialise its bool
before they test it.
====================
*/
inline bool SampleContainerInstance::isChannelValid() const {
    if ( m_channel == NULL ) {
        return false;
    }
    FMOD_MODE mode;
    return m_channel->getMode( &mode ) == FMOD_OK;
}

/*
====================
SampleContainerInstance::init
====================
*/
FMOD_RESULT SampleContainerInstance::init( SampleContainerState *state ) {
    m_state = state;
    m_openstate = FMOD_OPENSTATE_READY;
    m_starving = false;

    return FMOD_OK;
} // 0x804A691C

/*
====================
SampleContainerInstance::release

Releases the state and stops the channel if it still plays.
====================
*/
FMOD_RESULT SampleContainerInstance::release() {
    if ( m_state != NULL ) {
        CHECK_RESULT( m_state->release() );
    }

    if ( isChannelValid() ) {
        CHECK_RESULT( m_channel->stop() );
    }

    return FMOD_OK;
} // 0x804A6934

const FMOD_MODE SampleContainerInstance::SOUND_MODE = FMOD_LOOP_OFF | FMOD_2D | FMOD_SOFTWARE | FMOD_CREATESTREAM |
                                                      FMOD_NONBLOCKING | FMOD_IGNORETAGS;

/*
====================
SampleContainerInstance::cache

Records when the sample plays and from where, and has the sound opened from that position (in
milliseconds). Evidence for the body: SegmentInstance::cache inlines it.
====================
*/
FMOD_RESULT SampleContainerInstance::cache( unsigned long long start_time, unsigned long long end_time,
                                            unsigned long long start_position ) {
    m_start_time = start_time;
    m_end_time = end_time;
    m_start_position = start_position;

    CHECK_RESULT( cacheSound( (unsigned int)( m_helper->calcSeconds( m_start_position ) * 1000.0f + 0.5f ) ) );
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerInstance::start

Plays the sound from start_position (in output samples), delayed to start on the DSP clock at start_time.
====================
*/
FMOD_RESULT SampleContainerInstance::start( unsigned long long start_time, unsigned long long end_time,
                                            unsigned long long start_position ) {
    m_start_time = start_time;
    m_end_time = end_time;
    m_start_position = start_position;

    CHECK_RESULT( playSound( m_helper, &m_channel ) );

    if ( m_channel != NULL ) {
        unsigned int mode;
        CHECK_RESULT( getSoundMode( &mode ) );
        if ( ( mode & FMOD_CREATESAMPLE ) || ( mode & FMOD_CREATECOMPRESSEDSAMPLE ) ) {
            unsigned int position_max;
            CHECK_RESULT( getSoundLength( &position_max, FMOD_TIMEUNIT_MS ) );
            position_max -= 1;

            float position_sec = m_helper->calcSeconds( m_start_position );
            unsigned int position_ms = (unsigned int)( position_sec * 1000.0f + 0.5f );

            CHECK_RESULT( m_channel->setPosition( position_ms < position_max ? position_ms : position_max,
                                                  FMOD_TIMEUNIT_MS ) );
        }

        FMOD_UINT64P tmp;
        tmp.mValue = m_start_time + m_start_position;
        CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_START, tmp.mHi, tmp.mLo ) );

        CHECK_RESULT( m_channel->setPaused( m_helper->getPaused() ) );
    }

    return FMOD_OK;
} // 0x804A6A04

/*
====================
SampleContainerInstance::stop

Stops the channel while it is still valid. Evidence for the body: SegmentInstance::stop inlines it.
====================
*/
FMOD_RESULT SampleContainerInstance::stop() {
    if ( isChannelValid() ) {
        CHECK_RESULT( m_channel->stop() );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerInstance::update

Updates the sound's open state; a sample that has no channel past its start time is starving. Evidence
for the body: SegmentInstance::update inlines it.
====================
*/
FMOD_RESULT SampleContainerInstance::update() {
    CHECK_RESULT( updateSound( &m_openstate, &m_starving ) );
    if ( m_channel == NULL && m_start_time < m_helper->getCurrentTime() ) {
        m_starving = true;
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerInstance::pause

Pauses the channel while it is still valid. Evidence for the body: SegmentInstance::pause inlines it.
====================
*/
FMOD_RESULT SampleContainerInstance::pause() {
    if ( isChannelValid() ) {
        CHECK_RESULT( m_channel->setPaused( true ) );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerInstance::unpause

Resumes the sound at unpause_time: a sound that had not started yet starts later by the pause's length, one
that played resumes where it was paused.
====================
*/
FMOD_RESULT SampleContainerInstance::unpause( unsigned long long unpause_time ) {
    unsigned long long delta = unpause_time - m_helper->getPauseTime();

    if ( isChannelValid() ) {
        if ( m_start_time > m_helper->getPauseTime() ) {
            FMOD_UINT64P delay;
            delay.mValue = m_start_time + delta;
            CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_START, delay.mHi, delay.mLo ) );
        } else {
            unsigned long long pause_pos = m_helper->getPauseTime() - m_start_time;

            float frequency;
            CHECK_RESULT( getFrequency( &frequency ) );

            unsigned int pos;
            CHECK_RESULT( m_channel->getPosition( &pos, FMOD_TIMEUNIT_PCM ) );

            unsigned long long real_pos = m_helper->calcSamples( pos / frequency );

            FMOD_UINT64P delay;
            delay.mValue = unpause_time + real_pos - pause_pos;
            CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_START, delay.mHi, delay.mLo ) );
        }
    }

    m_start_time += delta;
    m_end_time += delta;

    if ( isChannelValid() ) {
        CHECK_RESULT( m_channel->setPaused( false ) );
    }

    return FMOD_OK;
} // 0x804A6BA4

/*
====================
SampleContainerInstance::seek

Moves the sound by delta output samples, the change taking effect at seek_time; a start the seek would put
before min_delay starts at min_delay instead.
====================
*/
FMOD_RESULT SampleContainerInstance::seek( long long delta, unsigned long long seek_time,
                                           unsigned long long min_delay ) {
    if ( min_delay < seek_time ) {
        return FMOD_ERR_INTERNAL;
    }

    if ( !isChannelValid() ) {
        return FMOD_OK;
    }

    unsigned long long seek_gap = min_delay - seek_time;

    if ( seek_time < m_start_time ) {
        FMOD_UINT64P start;
        start.mValue = m_start_time - delta;
        start.mValue += seek_gap;

        if ( start.mValue >= min_delay ) {
            CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_START, start.mHi, start.mLo ) );
        } else {
            start.mValue = min_delay;
            CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_START, start.mHi, start.mLo ) );
        }
    } else {
        unsigned long long position_dsp = seek_time - m_start_time;
        if ( delta >= 0 || position_dsp >= (unsigned long long)-delta ) {
            position_dsp += delta;
        } else {
            position_dsp = 0;
        }

        float frequency;
        unsigned int position, length;
        CHECK_RESULT( getSoundLength( &length, FMOD_TIMEUNIT_PCM ) );
        CHECK_RESULT( getFrequency( &frequency ) );

        position = (unsigned int)( m_helper->calcSeconds( position_dsp ) * frequency + 0.5f );

        CHECK_RESULT( m_channel->setPosition( position < length - 1 ? position : length - 1, FMOD_TIMEUNIT_PCM ) );

        FMOD_UINT64P start;
        start.mValue = min_delay;
        CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_START, start.mHi, start.mLo ) );
    }

    m_start_time -= delta;
    m_end_time -= delta;

    m_start_time += seek_gap;
    m_end_time += seek_gap;

    return FMOD_OK;
} // 0x804A6DC4

/*
====================
SampleContainerInstance::setEndTime

Moves the end time (never before the start time) and the channel's end delay with it. Evidence for the
body: SegmentInstance::setEndTime inlines it.
====================
*/
FMOD_RESULT SampleContainerInstance::setEndTime( unsigned long long end_time ) {
    m_end_time = end_time;
    if ( m_end_time < m_start_time ) {
        m_end_time = m_start_time;
    }

    if ( isChannelValid() ) {
        FMOD_UINT64P end;
        end.mValue = m_end_time;
        CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_END, end.mHi, end.mLo ) );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainerInstance::getOpenState

Evidence for the body: SegmentInstance::getStarving and update inline it.
====================
*/
FMOD_RESULT SampleContainerInstance::getOpenState( FMOD_OPENSTATE *openstate, bool *starving ) {
    if ( openstate != NULL ) {
        *openstate = m_openstate;
    }
    if ( starving != NULL ) {
        *starving = m_starving;
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SampleContainer::init
====================
*/
FMOD_RESULT SampleContainer::init( PlayMode playmode ) {
    m_playmode = playmode;

    return FMOD_OK;
} // 0x804A705C

/*
====================
SampleContainer::createInstance

Creates the instance that follows prev (NULL: the first one), playing the sample its state picks.
====================
*/
FMOD_RESULT SampleContainer::createInstance( SampleContainerInstance **instance,
                                             const SampleContainerInstance *prev ) const {
    SampleContainerState *state;

    if ( prev != NULL ) {
        CHECK_RESULT( calcNextState( &state, prev->getState() ) );
    } else {
        CHECK_RESULT( calcNextState( &state, NULL ) );
    }

    return createInstance( state, instance );
} // 0x804A7068

/*
====================
SampleContainer::calcNextState

Creates the state that follows prev (NULL: the first one).
====================
*/
FMOD_RESULT SampleContainer::calcNextState( SampleContainerState **state, const SampleContainerState *prev ) const {
    if ( state == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }

#line 606
    *state = new ( FMOD_Memory_Alloc( sizeof( SampleContainerState ) ) ) SampleContainerState;
    if ( *state == NULL ) {
        return FMOD_ERR_MEMORY;
    }

    CHECK_RESULT( ( *state )->init( this, prev ) );

    return FMOD_OK;
} // 0x804A7128

/*
====================
SegmentInstance::SegmentInstance

Evidence for the body: Segment::createInstance inlines it.
====================
*/
SegmentInstance::SegmentInstance()
    : m_helper( NULL ), m_container( NULL ), m_segment( NULL ), m_start_time( 0 ), m_end_time( 0 ),
      m_start_position( 0 ), m_state( Empty ) {
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentInstance::init
====================
*/
FMOD_RESULT SegmentInstance::init( const PlaybackHelper *helper, const Segment *segment,
                                   SampleContainerInstance *container ) {
    m_helper = helper;
    m_segment = segment;
    m_container = container;

    m_container->m_helper = helper;

    return FMOD_OK;
} // 0x804A7218

/*
====================
SegmentInstance::release

Leaves the timeline and ends the segment if it was still scheduled or playing, then frees the instance.
segment_id is a local the DWARF does not list (an eliminated local of the if scope; name invented).
Stops at a register/schedule wall (wall.exe): retail loads m_helper after the segment-id branch, this
source before it (inline wrappers, a const accessor and other spellings of the id tried).
====================
*/
FMOD_RESULT SegmentInstance::release() {
    if ( m_state == Playing || m_state == ScheduledToPlay ) {
        CHECK_RESULT( endTimeline() );
    }

    if ( m_state == Playing ) {
        unsigned int segment_id = m_segment ? m_segment->m_id : 0;
        CHECK_RESULT( m_helper->fireSegmentEnd( segment_id ) );
    }

    CHECK_RESULT( m_container->release() );

#line 652
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // 0x804A7230

/*
====================
SegmentInstance::getPosition

How far the segment has played at time (0 unless it is playing).
====================
*/
FMOD_RESULT SegmentInstance::getPosition( unsigned long long time, unsigned long long &position ) const {
    position = 0;

    if ( m_state == Playing ) {
        if ( time < m_start_time ) {
            position = 0;
        } else if ( time < m_end_time ) {
            position = time - m_start_time;
        } else {
            position = m_end_time - m_start_time;
        }
    }

    return FMOD_OK;
} // 0x804A7390

/*
====================
SegmentInstance::getLength

The segment's length in samples once it is loading, scheduled or playing, 0 otherwise.
====================
*/
FMOD_RESULT SegmentInstance::getLength( unsigned long long &length ) {
    length = 0;

    if ( m_state >= Loading && m_state <= Playing ) {
        length = m_helper->calcSamples( m_segment->getLengthInSeconds() );
    }

    return FMOD_OK;
} // 0x804A7418

/*
====================
SegmentInstance::pause
====================
*/
FMOD_RESULT SegmentInstance::pause() {
    CHECK_RESULT( m_container->pause() );
    return FMOD_OK;
} // 0x804A74A0

/*
====================
SegmentInstance::unpause

Moves the segment's times on by the time it was paused for.
====================
*/
FMOD_RESULT SegmentInstance::unpause( unsigned long long unpause_time ) {
    if ( m_state != Playing && m_state != ScheduledToPlay ) {
        return FMOD_OK;
    }

    CHECK_RESULT( m_container->unpause( unpause_time ) );

    unsigned long long delta = unpause_time - m_helper->getPauseTime();
    m_start_time += delta;
    m_end_time += delta;

    return FMOD_OK;
} // 0x804A7520

/*
====================
SegmentInstance::seek

Moves the segment's times back by delta and on by the gap between seek_time and min_delay.
====================
*/
FMOD_RESULT SegmentInstance::seek( long long delta, unsigned long long seek_time, unsigned long long min_delay ) {
    if ( min_delay < seek_time ) {
        return FMOD_ERR_INTERNAL;
    }

    if ( m_state != ScheduledToPlay && m_state != Playing ) {
        return FMOD_OK;
    }

    CHECK_RESULT( m_container->seek( delta, seek_time, min_delay ) );

    m_start_time -= delta;
    m_end_time -= delta;

    unsigned long long seek_gap = min_delay - seek_time;
    m_start_time += seek_gap;
    m_end_time += seek_gap;

    return FMOD_OK;
} // 0x804A75E8

const TransitionType TransitionType::BEAT_FLAG = { 1 };
const TransitionType TransitionType::BAR_FLAG  = { 2 };
const TransitionType TransitionType::END_FLAG  = { 4 };

const Quantization Quantization::BEAT_FLAG = { 1 };
const Quantization Quantization::BAR_FLAG  = { 2 };
const Quantization Quantization::FREE_FLAG = { 4 };

/*
====================
TransitionType::fromQuantization

The transition points a quantization allows: its beats and bars. Evidence for the body:
SegmentInstance::getTransition inlines it.
====================
*/
TransitionType TransitionType::fromQuantization( const Quantization &quantization ) {
    TransitionType type = { 0 };

    bool beat = ( quantization.m_bits & Quantization::BEAT_FLAG.m_bits ) != 0;
    bool bar = ( quantization.m_bits & Quantization::BAR_FLAG.m_bits ) != 0;

    if ( beat ) {
        type.m_bits |= BEAT_FLAG.m_bits;
    } else {
        type.m_bits &= ~BEAT_FLAG.m_bits;
    }

    if ( bar ) {
        type.m_bits |= BAR_FLAG.m_bits;
    } else {
        type.m_bits &= ~BAR_FLAG.m_bits;
    }

    return type;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentInstance::getStarving
====================
*/
FMOD_RESULT SegmentInstance::getStarving( bool *starving ) const {
    CHECK_RESULT( m_container->getOpenState( NULL, starving ) );
    return FMOD_OK;
} // 0x804A76D8

/*
====================
SegmentInstance::getTransition

The next point the segment can hand over to the next one at: the first beat or bar after the cache
time when it falls before the look-ahead time, else the segment's end when that does; none otherwise.
Stops at a 5-row schedule residue: retail builds the beat-or-bar quantization argument after the time
signature call, this source before it.
====================
*/
TransitionInfo SegmentInstance::getTransition() const {
    unsigned long long transitiontime;
    Quantization quantization = { 0 };

    if ( m_start_time >= m_helper->getCacheTime() ) {
        TransitionType none = { 0 };
        return TransitionInfo( none, 0 );
    }

    Quantization allowed = { 0 };
    allowed.m_bits |= Quantization::BEAT_FLAG.m_bits | Quantization::BAR_FLAG.m_bits;
    transitiontime = Segment::quantizeTime( true, m_helper->getCacheTime(), allowed, m_start_time,
                                            m_segment->getBeatsPerMinute(), m_helper->getOutputRate(),
                                            m_segment->getTimeSignature(), m_segment->getStepSequence(),
                                            &quantization );

    unsigned long long lookaheadtime = m_helper->getLookAheadTime();

    if ( transitiontime < lookaheadtime && transitiontime <= m_end_time ) {
        TransitionType type = TransitionType::fromQuantization( quantization );
        if ( transitiontime == m_end_time ) {
            type.m_bits |= TransitionType::END_FLAG.m_bits;
        }
        return TransitionInfo( type, transitiontime );
    }

    if ( m_end_time < lookaheadtime ) {
        TransitionType end = { 0 };
        end.m_bits |= TransitionType::END_FLAG.m_bits;
        return TransitionInfo( end, m_end_time );
    }

    TransitionType none = { 0 };
    return TransitionInfo( none, 0 );
} // 0x804A76F4

// PROVISIONAL: owner A. Whether the segment has any length. Name invented; evidence for an inline helper:
// SegmentInstance::cache (and fmod_segmentplayer's SegmentPlayer::getNextSegment) materialise the compare
// as a bool before testing it. Belongs in Segment as an inline member.
inline bool hasLength( const Segment *segment ) {
    return segment->getLengthInSeconds() > 0.0f;
}

/*
====================
SegmentInstance::cache

Schedules the segment from time on: on its timeline's position when it has one, and opens its sample.
====================
*/
FMOD_RESULT SegmentInstance::cache( unsigned long long time ) {
    m_start_time = time;

    unsigned long long length_dsp = m_helper->calcSamples( m_segment->getLengthInSeconds() );
    m_start_position = 0;

    if ( m_segment->getTimeline() ) {
        Timeline *timeline = TimelineRepository::repository()->getTimeline( m_segment->getTimeline() );

        if ( timeline == NULL ) {
            return FMOD_ERR_INTERNAL;
        }

        m_start_position = timeline->getPosition( m_start_time );

        if ( m_start_position >= length_dsp ) {
            if ( length_dsp != 0 ) {
                m_start_position %= length_dsp;
            } else {
                m_start_position = 0;
            }
        }
    }

    m_start_time -= m_start_position;
    m_end_time = m_start_time + length_dsp;

    if ( hasLength( m_segment ) ) {
        if ( !m_segment->getContainer()->isEmpty() ) {
            m_state = Loading;
        } else {
            m_state = ScheduledToPlay;
        }
    } else {
        m_state = ZeroLength;
    }

    CHECK_RESULT( m_container->cache( m_start_time, m_end_time, m_start_position ) );

    return FMOD_OK;
} // 0x804A790C

/*
====================
SegmentInstance::update

Moves the segment through its states at the helper's current (or pause) time. segment_id is a local the
DWARF does not list (an eliminated local of the if scope; name invented).
Stops at a register/schedule wall (wall.exe): retail loads m_helper after the segment-id branch, this
source before it (inline wrappers, a const accessor and other spellings of the id tried).
====================
*/
FMOD_RESULT SegmentInstance::update( const SegmentInstance *prev ) {
    unsigned long long time = m_helper->getCurrentTime();

    if ( m_helper->getPaused() ) {
        time = m_helper->getPauseTime();
    }

    CHECK_RESULT( m_container->update() );

    if ( m_state == ScheduledToPlay && m_start_time < time ) {
        m_state = Playing;

        unsigned int segment_id = m_segment ? m_segment->m_id : 0;
        CHECK_RESULT( m_helper->fireSegmentStart( segment_id ) );
    }

    if ( m_state == Playing && m_end_time < time ) {
        CHECK_RESULT( stop() );
    }

    if ( m_state == Ending ) {
        FMOD_OPENSTATE state;
        CHECK_RESULT( m_container->getOpenState( state ) );

        if ( state == FMOD_OPENSTATE_READY ) {
            m_state = Finished;
        }
    }

    if ( m_state == Loading ) {
        syncToEnd( prev );

        FMOD_OPENSTATE state;
        CHECK_RESULT( m_container->getOpenState( state ) );

        if ( state == FMOD_OPENSTATE_READY ) {
            CHECK_RESULT( start( prev ) );
        }
    }

    if ( m_state == ZeroLength ) {
        syncToEnd( prev );
    }

    return FMOD_OK;
} // 0x804A7BC8

/*
====================
SegmentInstance::start

Schedules a loaded segment: after prev when prev is still scheduled or playing, else at the next sync
time after the minimum delay (or the pause time); a segment on a timeline keeps the times cache gave it.
====================
*/
FMOD_RESULT SegmentInstance::start( const SegmentInstance *prev ) {
    if ( m_state != Loading ) {
        return FMOD_ERR_INTERNAL;
    }

    m_state = ScheduledToPlay;

    if ( prev != NULL && prev->m_state != Playing && prev->m_state != ScheduledToPlay ) {
        prev = NULL;
    }

    if ( m_segment == NULL || m_segment->getTimeline() == 0 ) {
        if ( prev != NULL ) {
            m_start_time = prev->m_end_time;
        } else {
            if ( m_helper->getPaused() ) {
                m_start_time = m_helper->getPauseTime();
            } else {
                CHECK_RESULT( m_helper->getDSPClock( &m_start_time ) );
                m_start_time += m_helper->getMinimumDelay();
            }
            m_start_time = m_helper->getNextSyncTime( m_start_time );
        }

        unsigned long long length_dsp = m_helper->calcSamples( m_segment->getLengthInSeconds() );
        m_end_time = m_start_time + length_dsp;
    }

    if ( prev == NULL ) {
        m_helper->updateSync( m_start_time, m_segment, true );

        if ( m_helper->getFadein() ) {
            m_helper->startFade( m_start_time + m_start_position );
        }
    }

    CHECK_RESULT( startTimeline() );

    CHECK_RESULT( m_container->start( m_start_time, m_end_time, m_start_position ) );

    return FMOD_OK;
} // 0x804A7FF4

/*
====================
SegmentInstance::stop

Ends a playing segment, leaves its timeline and stops its sample. segment_id is a local the DWARF does
not list (an eliminated local of the if scope; name invented).
Stops at a register/schedule wall (wall.exe): retail loads m_helper after the segment-id branch, this
source before it (inline wrappers, a const accessor and other spellings of the id tried).
====================
*/
FMOD_RESULT SegmentInstance::stop() {
    if ( m_state == Playing ) {
        unsigned int segment_id = m_segment ? m_segment->m_id : 0;
        CHECK_RESULT( m_helper->fireSegmentEnd( segment_id ) );
    }

    m_state = Ending;

    CHECK_RESULT( endTimeline() );

    if ( m_container != NULL ) {
        CHECK_RESULT( m_container->stop() );
    }

    return FMOD_OK;
} // 0x804A82EC

/*
====================
SegmentInstance::syncToEnd

A loading (or zero-length) segment follows a scheduled, playing or zero-length prev: it keeps its length
and starts where prev ends, less its start position. Evidence for the body: SegmentInstance::update
inlines it.
====================
*/
void SegmentInstance::syncToEnd( const SegmentInstance *prev ) {
    if ( prev != NULL && ( m_state == Loading || m_state == ZeroLength ) &&
         prev->m_state >= ScheduledToPlay && prev->m_state <= ZeroLength ) {
        unsigned long long length = m_end_time - m_start_time;
        m_start_time = prev->m_end_time - m_start_position;
        m_end_time = m_start_time + length;
    }
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentInstance::setEndTime

Moves the end time (never before the start time); the sample gets end_time itself.
====================
*/
FMOD_RESULT SegmentInstance::setEndTime( unsigned long long end_time ) {
    m_end_time = end_time;

    if ( m_end_time < m_start_time ) {
        m_end_time = m_start_time;
    }

    CHECK_RESULT( m_container->setEndTime( end_time ) );

    return FMOD_OK;
} // 0x804A845C

/*
====================
SegmentInstance::startTimeline

Evidence for the body: SegmentInstance::start inlines it.
====================
*/
FMOD_RESULT SegmentInstance::startTimeline() {
    if ( m_segment != NULL && m_segment->getTimeline() ) {
        Timeline *timeline = TimelineRepository::repository()->getTimeline( m_segment->getTimeline() );
        if ( timeline == NULL ) {
            return FMOD_ERR_INTERNAL;
        }
        timeline->startInstance( m_start_time );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentInstance::endTimeline

Evidence for the body: SegmentInstance::release, stop and update inline it.
====================
*/
FMOD_RESULT SegmentInstance::endTimeline() {
    if ( m_segment != NULL && m_segment->getTimeline() ) {
        Timeline *timeline = TimelineRepository::repository()->getTimeline( m_segment->getTimeline() );
        if ( timeline == NULL ) {
            return FMOD_ERR_INTERNAL;
        }
        timeline->endInstance();
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
Segment::init
====================
*/
FMOD_RESULT Segment::init() {
    return FMOD_OK;
} // 0x804A8544

/*
====================
Segment::release
====================
*/
FMOD_RESULT Segment::release() {
    return FMOD_OK;
} // 0x804A854C

/*
====================
Segment::createInstance

Creates the instance of this segment that follows prev (NULL: none); its sample container instance follows
prev's when prev plays this segment too.

The new instance is held in a local the Final DWARF does not list (MWCC drops it); it is stored to *instance
only once it is initialised.
====================
*/
FMOD_RESULT Segment::createInstance( const PlaybackHelper *helper, SegmentInstance **instance,
                                     const SegmentInstance *prev ) const {
    if ( instance == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }

#line 1129
    SegmentInstance *segmentinstance = new ( FMOD_Memory_Alloc( sizeof( SegmentInstance ) ) ) SegmentInstance;
    if ( segmentinstance == NULL ) {
        return FMOD_ERR_MEMORY;
    }

    SampleContainerInstance *container;
    if ( prev != NULL && prev->m_segment == this ) {
        CHECK_RESULT( getContainer()->createInstance( &container, prev->m_container ) );
    } else {
        CHECK_RESULT( getContainer()->createInstance( &container, NULL ) );
    }

    CHECK_RESULT( segmentinstance->init( helper, this, container ) );

    *instance = segmentinstance;

    return FMOD_OK;
} // 0x804A8554

/*
====================
calcBeatTime

The offset (like sync_delta, from the segment start) of the step sequence's next beat from sync_delta on
(next) or of its last beat up to sync_delta, looking through the bar sync_delta falls in and the one after it
(next) or before it. A step is an eighth note; the sequence holds one bit per step of the bar.
Wall: register/schedule, 1 row (the operands of the step test's and. are swapped; wall.exe).
====================
*/
static unsigned long long calcBeatTime( bool next, unsigned long long sync_delta, float beats_per_second,
                                        unsigned int outputrate, const Segment::TimeSignature &time_signature,
                                        unsigned int stepsequence ) {
    float notes_per_second = beats_per_second * time_signature.lower / 4.0f;
    float bars_per_second = notes_per_second / time_signature.upper;
    unsigned long long samples_per_bar = (unsigned long long)( outputrate / bars_per_second + 0.5f );

    float steps_per_second = beats_per_second * 8.0f / 4.0f;
    float notes_per_bar = (float)time_signature.upper / time_signature.lower * 8.0f;
    int steps_per_bar = (int)( notes_per_bar + 0.5f );
    unsigned long long samples_per_step = (unsigned long long)( outputrate / steps_per_second + 0.5f );

    unsigned long long bar_start = sync_delta / samples_per_bar;
    if ( !next ) {
        if ( bar_start > 0 ) {
            bar_start--;
        }
    }
    bar_start *= samples_per_bar;

    unsigned long long beat_delta = sync_delta - bar_start;
    unsigned long long beat_time = 0;
    unsigned long long last_beat_time = 0;

    for ( int i = 0; i < steps_per_bar * 2; i++ ) {
        if ( stepsequence & ( 1 << ( i % steps_per_bar ) ) ) {
            if ( next ) {
                if ( beat_time >= beat_delta ) {
                    break;
                }
            } else {
                last_beat_time = beat_time;
            }
        }

        beat_time += samples_per_step;

        if ( !next && beat_time > beat_delta ) {
            beat_time = last_beat_time;
            break;
        }
    }

    return bar_start + beat_time;
} // 0x804A86C8

/*
====================
calcBarTime

The start of the bar from sync_delta on (next) or up to sync_delta. Name invented: inlined into
Segment::quantizeTime, no copy of its own.
====================
*/
static inline void quantizeToBar( unsigned long long &delta, bool next, float beats_per_second,
                                   unsigned int outputrate, const Segment::TimeSignature &time_signature ) {
    float notes_per_second = beats_per_second * time_signature.lower / 4.0f;
    float bars_per_second = notes_per_second / time_signature.upper;
    unsigned long long samples_per_bar = (unsigned long long)( outputrate / bars_per_second + 0.5f );

    if ( delta % samples_per_bar != 0 ) {
        unsigned long long bars = delta / samples_per_bar;
        if ( next ) {
            delta = ( bars + 1 ) * samples_per_bar;
        } else {
            delta = bars * samples_per_bar;
        }
    }
}

/*
====================
Segment::quantizeTime

The earliest of the times the quantization allows from time on (next) or up to time, counted in the bars and
beats of a segment started at start_time; matches receives the flags that give that time.

The flags found are held in a local the Final DWARF does not list (MWCC drops it).
Wall: register/schedule, 10 rows (the flags found and the CSE'd quantization bits swap r28 and r29; wall.exe).
====================
*/
unsigned long long Segment::quantizeTime( bool next, unsigned long long time, Quantization quantization,
                                          unsigned long long start_time, float beats_per_minute,
                                          unsigned int outputrate, const TimeSignature &time_signature,
                                          unsigned int stepsequence, Quantization *matches ) {
    float beats_per_second = beats_per_minute / 60.0f;
    unsigned int found;

    unsigned long long sync_delta = 0;

    if ( time > start_time ) {
        sync_delta = time - start_time;
    }

    // a step sequence without a beat in the bar: quantize to the bar instead
    unsigned int mask = 0xFFFFFFFF >> ( 32 - time_signature.upper * ( 8 / time_signature.lower ) );
    if ( quantization.isSet( Quantization::BEAT_FLAG ) && !( stepsequence & mask ) ) {
        quantization.m_bits &= ~Quantization::BEAT_FLAG.m_bits;
        quantization.m_bits |= Quantization::BAR_FLAG.m_bits;
    }

    bool delta_set = false;
    unsigned long long earliest_delta = sync_delta;
    found = 0;

    if ( quantization.isSet( Quantization::BAR_FLAG ) ) {
        quantizeToBar( earliest_delta, next, beats_per_second, outputrate, time_signature );
        found |= Quantization::BAR_FLAG.m_bits;
        delta_set = true;
    }

    if ( quantization.isSet( Quantization::BEAT_FLAG ) ) {
        unsigned long long temp = calcBeatTime( next, sync_delta, beats_per_second, outputrate, time_signature,
                                                stepsequence );
        if ( !delta_set || temp < earliest_delta ) {
            earliest_delta = temp;
            found = 0;
        }
        if ( temp == earliest_delta ) {
            found |= Quantization::BEAT_FLAG.m_bits;
        }
        delta_set = true;
    }

    if ( quantization.isSet( Quantization::FREE_FLAG ) ) {
        unsigned long long temp = time - start_time;
        if ( !delta_set || temp < earliest_delta ) {
            earliest_delta = temp;
            found = 0;
        }
        if ( temp == earliest_delta ) {
            found |= Quantization::FREE_FLAG.m_bits;
        }
        delta_set = true;
    }

    if ( matches != NULL ) {
        matches->m_bits = found;
    }

    return earliest_delta + start_time;
} // 0x804A88DC

/*
====================
MusicEntityListing::validate

Whether entity points at one of the listing's entries.
====================
*/
bool MusicEntityListing::validate( const FMOD_MUSIC_ENTITY *entity ) const {
    // the original's bug: the end of the listing (one past the last entry) passes
    if ( entity == NULL || entity < m_listing || entity > m_listing + m_count ||
         ( (const char *)entity - (const char *)m_listing ) % sizeof( FMOD_MUSIC_ENTITY ) != 0 ) {
        return false;
    }

    return true;
} // 0x804A8B84

/*
====================
MusicEntityListing::find
====================
*/
FMOD_MUSIC_ENTITY *MusicEntityListing::find( const FMOD_MUSIC_ENTITY *start, const char *filter ) const {
    // RULE-EXCEPTION: R30, end is declared before i (the Final DWARF has i on the line before end): the
    // target gives i the lower saved register, which only this order reproduces
    const FMOD_MUSIC_ENTITY *end = m_listing + m_count;
    const FMOD_MUSIC_ENTITY *i = start;

    while ( i < end ) {
        if ( filter == NULL || FMOD_strcmp( filter, i->name ) == 0 ) {
            return (FMOD_MUSIC_ENTITY *)i;
        }

        i++;
    }

    return NULL;
} // 0x804A8BC8

/*
====================
CueRepository::repository
====================
*/
CueRepository *CueRepository::repository() {
    return g_corefactory->getCueRepository();
} // 0x804A8C4C

/*
====================
ParameterRepository::repository
====================
*/
ParameterRepository *ParameterRepository::repository() {
    return g_corefactory->getParameterRepository();
} // 0x804A8C60

/*
====================
SceneRepository::repository
====================
*/
SceneRepository *SceneRepository::repository() {
    return g_corefactory->getSceneRepository();
} // 0x804A8C74

/*
====================
ThemeRepository::repository
====================
*/
ThemeRepository *ThemeRepository::repository() {
    return g_corefactory->getThemeRepository();
} // 0x804A8C88

/*
====================
TimelineRepository::repository

Evidence for the body: SegmentInstance::cache, startTimeline and endTimeline inline it.
====================
*/
TimelineRepository *TimelineRepository::repository() {
    return g_corefactory->getTimelineRepository();
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentRepository::repository

NULL before a core factory is installed.
====================
*/
SegmentRepository *SegmentRepository::repository() {
    if ( g_corefactory != NULL ) {
        return g_corefactory->getSegmentRepository();
    }

    return NULL;
} // 0x804A8C9C

/*
====================
LinkRepository::repository
====================
*/
LinkRepository *LinkRepository::repository() {
    return g_corefactory->getLinkRepository();
} // 0x804A8CC0

/*
====================
Composition_SetCoreFactory
====================
*/
void Composition_SetCoreFactory( CoreFactory *factory ) {
    g_corefactory = factory;
} // 0x804A8CD4

/*
====================
Composition_GetCoreFactory
====================
*/
CoreFactory *Composition_GetCoreFactory() {
    return g_corefactory;
} // 0x804A8CDC

} // namespace FMOD
