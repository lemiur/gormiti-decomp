/*
 * fmod_segmentplayer.cpp: plays a queue of music segments through a double buffer of segment instances
 * (FMOD::SegmentPlayer, SegmentBuffer, SegmentQueue, PlaybackHelperI, SimpleLinkFilter).
 * Allocation tags carry the original file's line numbers (#line, from the target's constants).
 */
// Unit name and boundary: Gormiti Final DWARF (fmod_segmentplayer.cpp).

#include <new>

#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositioncore.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_musicengine.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_musicsystemi.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_segmentplayer.h>

namespace FMOD {

/*
====================
SegmentQueue::SegmentQueue
====================
*/
inline SegmentQueue::SegmentQueue() : m_queue( NULL ), m_max_length( 0 ), m_length( 0 ), m_current( 0 ) {
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentQueue::SegmentQueue
====================
*/
inline SegmentQueue::SegmentQueue( int max_length ) {
    init( max_length );
} // no copy in retail (dead-stripped)

/*
====================
SegmentQueue::init
====================
*/
inline FMOD_RESULT SegmentQueue::init( int max_length ) {
    m_max_length = max_length;
    m_length     = 0;
    m_current    = 0;

    if ( m_max_length != 0 ) {
#line 64
        m_queue = (Segment **)FMOD_Memory_Calloc( m_max_length * sizeof( Segment * ) );
        if ( m_queue == NULL ) {
            return FMOD_ERR_MEMORY;
        }
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentQueue::release
====================
*/
inline FMOD_RESULT SegmentQueue::release() {
    if ( m_queue != NULL ) {
#line 79
        FMOD_Memory_Free( m_queue );
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentQueue::enqueue
====================
*/
inline FMOD_RESULT SegmentQueue::enqueue( Segment *segment ) {
    if ( m_length < m_max_length ) {
        m_queue[endPos()] = segment;
        m_length++;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentQueue::dequeue
====================
*/
inline FMOD_RESULT SegmentQueue::dequeue( Segment **segment ) {
    if ( m_length == 0 ) {
        *segment = NULL;
    } else {
        *segment           = m_queue[m_current];
        m_queue[m_current] = NULL;
        m_current          = ( m_current + 1 ) % m_max_length;
        m_length--;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentQueue::pop_back
====================
*/
inline FMOD_RESULT SegmentQueue::pop_back( Segment **segment ) {
    if ( segment == NULL ) {
        return FMOD_ERR_INTERNAL;
    }

    if ( m_length == 0 ) {
        *segment = NULL;
    } else {
        m_length--;
        unsigned int pos   = endPos();
        *segment           = m_queue[pos];
        m_queue[pos]       = NULL;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentQueue::clear
====================
*/
inline FMOD_RESULT SegmentQueue::clear() {
    while ( m_length != 0 ) {
        m_queue[m_current] = NULL;
        m_current          = ( m_current + 1 ) % m_max_length;
        m_length--;
    }
    m_current = 0;

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentQueue::endPos
====================
*/
inline unsigned int SegmentQueue::endPos() const {
    return ( m_current + m_length ) % m_max_length;
} // no copy in retail (dead-stripped or inlined)

/*
====================
PlaybackHelperI::PlaybackHelperI
====================
*/
PlaybackHelperI::PlaybackHelperI()
    : m_player( NULL ),
      m_paused( false ),
      m_pausetime( 0 ),
      m_current_time( 0 ),
      m_lookahead_delay( 0 ),
      m_cache_delay( 0 ),
      m_minimumdelay( 0 ),
      m_outputrate( 0 ),
      m_fadeout( false ),
      m_fadein( false ),
      m_fadestart( 0 ),
      m_fadelength( 0 ),
      m_fadestart_volume( 1.0f ),
      m_musicsettings( NULL ) {
} // 0x804D791C

/*
====================
PlaybackHelperI::init
====================
*/
FMOD_RESULT PlaybackHelperI::init( SegmentPlayer *player, MusicSettings *musicsettings ) {
    m_player = player;

    CHECK_RESULT( m_player->m_system->getDSPBufferSize( &m_minimumdelay, NULL ) );
    m_minimumdelay *= 2;
    int tmp;
    CHECK_RESULT( m_player->m_system->getSoftwareFormat( &tmp, NULL, NULL, NULL, NULL, NULL ) );
    m_outputrate = tmp;

    m_cache_delay     = (unsigned int)( 0.5f + 0.4f * m_outputrate );
    m_lookahead_delay = (unsigned int)( 0.5f + 0.1f * m_outputrate );

    m_fadeout          = false;
    m_fadein           = false;
    m_fadestart        = 0;
    m_fadelength       = 0;
    m_fadestart_volume = 1.0f;
    m_musicsettings    = musicsettings;

    return FMOD_OK;
} // 0x804D797C

/*
====================
PlaybackHelperI::setFadeout
====================
*/
void PlaybackHelperI::setFadeout( bool fadeout ) {
    if ( fadeout == m_fadeout ) {
        return;
    }

    m_fadein     = false;
    m_fadelength = 0;
    m_fadestart  = 0;
    m_fadeout    = fadeout;
} // 0x804D7AA8

/*
====================
PlaybackHelperI::setFadein
====================
*/
void PlaybackHelperI::setFadein( bool fadein ) {
    if ( fadein == m_fadein ) {
        return;
    }

    m_fadeout    = false;
    m_fadelength = 0;
    m_fadestart  = 0;
    m_fadein     = fadein;
} // 0x804D7AD4

/*
====================
PlaybackHelperI::clearFadeState
====================
*/
inline void PlaybackHelperI::clearFadeState() {
    m_fadein     = false;
    m_fadeout    = false;
    m_fadelength = 0;
    m_fadestart  = 0;
} // no copy in retail (dead-stripped or inlined)

static inline float calcFadeProgress( unsigned long long current_time, unsigned long long fade_start,
                                      unsigned long long fade_length ) {
    float progress = 0.0f;
    if ( fade_start != 0 && current_time >= fade_start ) {
        if ( fade_length != 0 ) {
            progress = (float)( current_time - fade_start ) / (float)fade_length;
            progress = progress < 1.0f ? progress : 1.0f;
        } else {
            progress = 1.0f;
        }
    }
    return progress;
}

/*
====================
PlaybackHelperI::updateFadeState
====================
*/
FMOD_RESULT PlaybackHelperI::updateFadeState() {
    if ( m_player->m_buffer.isPlaying() ) {
        if ( m_fadeout ) {
            MusicSync *sync            = m_player->m_sync_source;
            ChannelGroup *channelgroup = m_player->m_channelgroup;

            if ( m_fadestart == 0 && sync != NULL ) {
                m_fadestart  = sync->m_fadestart;
                m_fadelength = sync->m_fadelength;
                CHECK_RESULT( channelgroup->getVolume( &m_fadestart_volume ) );
            }

            if ( m_fadestart != 0 ) {
                float volume = calcFadeProgress( m_current_time, m_fadestart, m_fadelength );
                volume       = ( 1.0f - volume ) * m_fadestart_volume;
                CHECK_RESULT( channelgroup->setVolume( volume ) );

                if ( volume == 0.0f ) {
                    CHECK_RESULT( m_player->stopAll() );
                }
            }
        } else if ( m_fadein ) {
            MusicSync *sync            = m_player->m_sync_target;
            ChannelGroup *channelgroup = m_player->m_channelgroup;

            if ( m_fadestart == 0 && sync != NULL ) {
                m_fadestart  = sync->m_fadestart;
                m_fadelength = sync->m_fadelength;
                CHECK_RESULT( channelgroup->getVolume( &m_fadestart_volume ) );
            }

            if ( m_fadestart != 0 ) {
                unsigned long long FADE_OFFSET = calcSamples( 0.05f );
                float volume = calcFadeProgress( m_current_time + FADE_OFFSET, m_fadestart, m_fadelength );
                volume       = volume + ( 1.0f - volume ) * m_fadestart_volume;
                CHECK_RESULT( channelgroup->setVolume( volume ) );

                if ( volume == 1.0f ) {
                    clearFadeState();
                }
            }
        }
    }

    return FMOD_OK;
} // 0x804D7B00

/*
====================
PlaybackHelperI::fireSegmentStart
====================
*/
FMOD_RESULT PlaybackHelperI::fireSegmentStart( unsigned int segment ) const {
    if ( m_player->m_observer != NULL ) {
        CHECK_RESULT( m_player->m_observer->startSegment( segment ) );
    }

    return FMOD_OK;
} // 0x804D7F34

/*
====================
PlaybackHelperI::fireSegmentEnd
====================
*/
FMOD_RESULT PlaybackHelperI::fireSegmentEnd( unsigned int segment ) const {
    if ( m_player->m_observer != NULL ) {
        CHECK_RESULT( m_player->m_observer->endSegment( segment ) );
    }

    return FMOD_OK;
} // 0x804D7F80

/*
====================
PlaybackHelperI::firePositionChange
====================
*/
FMOD_RESULT PlaybackHelperI::firePositionChange( unsigned int bar, unsigned int beat ) const {
    if ( m_player->m_observer != NULL ) {
        CHECK_RESULT( m_player->m_observer->updatePosition( bar, beat ) );
    }

    return FMOD_OK;
} // 0x804D7FCC

/*
====================
PlaybackHelperI::getLookAheadTime
====================
*/
unsigned long long PlaybackHelperI::getLookAheadTime() const {
    return getCacheTime() + m_lookahead_delay;
} // 0x804D8018

/*
====================
PlaybackHelperI::getCacheTime
====================
*/
unsigned long long PlaybackHelperI::getCacheTime() const {
    return m_current_time + m_cache_delay;
} // 0x804D805C

/*
====================
PlaybackHelperI::calcSamples
====================
*/
unsigned long long PlaybackHelperI::calcSamples( float seconds ) const {
    return (unsigned long long)( 0.5f + seconds * m_outputrate );
} // 0x804D8074

/*
====================
PlaybackHelperI::calcSeconds
====================
*/
float PlaybackHelperI::calcSeconds( unsigned long long samples ) const {
    return (float)samples / (float)m_outputrate;
} // 0x804D80BC

/*
====================
PlaybackHelperI::getFadeEnd
====================
*/
unsigned long long PlaybackHelperI::getFadeEnd() const {
    return m_fadestart + m_fadelength;
} // 0x804D8110

/*
====================
PlaybackHelperI::startFade
====================
*/
void PlaybackHelperI::startFade( unsigned long long time ) const {
    if ( m_player->m_sync_target != NULL ) {
        m_player->m_sync_target->m_fadestart = time;
    }
} // 0x804D812C

/*
====================
PlaybackHelperI::delaySyncStart
====================
*/
void PlaybackHelperI::delaySyncStart( unsigned long long time ) const {
    if ( m_player->m_sync_target != NULL ) {
        unsigned long long start_time = m_player->m_sync_target->m_start_time;

        start_time += time;
        m_player->m_sync_target->m_start_time = start_time;
    }
} // 0x804D8148

/*
====================
PlaybackHelperI::updateSync
====================
*/
void PlaybackHelperI::updateSync( unsigned long long start_time, const Segment *segment, bool force ) const {
    MusicSync *sync = m_player->m_sync_target;
    if ( sync != NULL ) {
        float beats_per_min             = segment->getBeatsPerMinute();
        Segment::TimeSignature time_sig;
        time_sig = segment->getTimeSignature();

        if ( force || time_sig != sync->m_time_signature || beats_per_min != sync->m_beatsperminute ) {
            sync->m_start_time = start_time;
            sync->m_time_signature.set( time_sig );
            sync->m_beatsperminute = beats_per_min;
        }

        sync->m_stepsequence = segment->getStepSequence();
        sync->m_outputrate   = m_outputrate;
    }
} // 0x804D8174

/*
====================
PlaybackHelperI::getNextSyncTime
====================
*/
unsigned long long PlaybackHelperI::getNextSyncTime( unsigned long long time ) const {
    if ( m_player->m_sync_source != NULL ) {
        return m_player->m_sync_source->getNextSyncTime( time, m_player->m_sync_style );
    }

    return time;
} // 0x804D82C0

/*
====================
PlaybackHelperI::getDSPClock
====================
*/
FMOD_RESULT PlaybackHelperI::getDSPClock( unsigned long long *time ) const {
    if ( time == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    FMOD_UINT64P tmp;
    CHECK_RESULT( m_player->m_system->getDSPClock( &tmp.mHi, &tmp.mLo ) );
    *time = tmp.mValue;

    return FMOD_OK;
} // 0x804D82E4

/*
====================
PlaybackHelperI::playSound
====================
*/
FMOD_RESULT PlaybackHelperI::playSound( Sound *sound, Channel **channel ) const {
    CHECK_RESULT( m_player->m_system->playSound( FMOD_CHANNEL_FREE, sound, true, channel ) );
    CHECK_RESULT( m_musicsettings->applyReverbProperties( *channel ) );
    CHECK_RESULT( ( *channel )->setChannelGroup( m_player->m_channelgroup ) );

    return FMOD_OK;
} // 0x804D8350

/*
====================
SimpleLinkFilter::allows
====================
*/
bool SimpleLinkFilter::allows( const Link *link ) const {
    unsigned int bits = link->getTransitionType().m_bits;
    return ( bits & m_allowed_transitions.m_bits ) != 0;
} // 0x804D83F4

/*
====================
SegmentBuffer::Entry methods
====================
*/
inline FMOD_RESULT SegmentBuffer::Entry::init() {
    m_instance = NULL;
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::update( const Entry *prev ) {
    if ( m_instance != NULL ) {
        CHECK_RESULT( m_instance->update( prev ? prev->m_instance : NULL ) );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline bool isQuantized( const TransitionType &type ) {
    return ( type.m_bits & TransitionType::BEAT_FLAG.m_bits ) ||
           ( type.m_bits & TransitionType::BAR_FLAG.m_bits );
}

inline FMOD_RESULT SegmentBuffer::Entry::cache( const PlaybackHelper *helper, const Entry *prev,
                                                const TransitionInfo &transition, Segment *segment ) {
    if ( segment == NULL ) {
        return FMOD_OK;
    }

    if ( helper == NULL ) {
        return FMOD_ERR_INTERNAL;
    }

    SegmentInstance *prev_instance = prev ? prev->m_instance : NULL;
    CHECK_RESULT( segment->createInstance( helper, &m_instance, prev_instance ) );

    if ( prev_instance != NULL && isQuantized( transition.m_type ) ) {
        prev_instance->setEndTime( transition.m_time );
    }

    CHECK_RESULT( m_instance->cache( transition.m_time ) );

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::stop() {
    if ( m_instance != NULL ) {
        CHECK_RESULT( m_instance->stop() );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::clear() {
    if ( m_instance != NULL ) {
        CHECK_RESULT( m_instance->release() );
    }
    m_instance = NULL;
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::getPosition( unsigned long long time, unsigned long long &position ) const {
    if ( m_instance != NULL ) {
        return m_instance->getPosition( time, position );
    }
    position = 0;
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::getLength( unsigned long long &length ) {
    if ( m_instance != NULL ) {
        return m_instance->getLength( length );
    }
    length = 0;
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::pause() {
    if ( m_instance != NULL ) {
        return m_instance->pause();
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::unpause( unsigned long long unpause_time ) {
    if ( m_instance != NULL ) {
        return m_instance->unpause( unpause_time );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::seek( long long delta, unsigned long long seek_time,
                                               unsigned long long min_delay ) {
    if ( m_instance != NULL ) {
        return m_instance->seek( delta, seek_time, min_delay );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline FMOD_RESULT SegmentBuffer::Entry::getStarving( bool *starving ) const {
    *starving = false;
    if ( m_instance != NULL ) {
        CHECK_RESULT( m_instance->getStarving( starving ) );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

inline SegmentInstance::State SegmentBuffer::Entry::getState() const {
    if ( m_instance != NULL ) {
        return m_instance->m_state;
    }
    return SegmentInstance::Empty;
} // no copy in retail (dead-stripped or inlined)

inline const Segment *SegmentBuffer::Entry::getSegment() const {
    if ( m_instance != NULL ) {
        return m_instance->m_segment;
    }
    return NULL;
} // no copy in retail (dead-stripped or inlined)

inline unsigned long long SegmentBuffer::Entry::getStartTime() const {
    if ( m_instance != NULL ) {
        return m_instance->m_start_time;
    }
    return 0;
} // no copy in retail (dead-stripped or inlined)

inline TransitionInfo SegmentBuffer::Entry::getTransition() const {
    if ( m_instance != NULL ) {
        return m_instance->getTransition();
    }
    TransitionType none = { 0 };
    return TransitionInfo( none, 0 );
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::SegmentBuffer
====================
*/
inline SegmentBuffer::SegmentBuffer()
    : m_start( 0 ), m_count( 1 ), m_state( Stopped ), m_helper( NULL ), m_start_position( 0 ) {
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::init
====================
*/
inline FMOD_RESULT SegmentBuffer::init( PlaybackHelperI *helper ) {
    if ( helper == NULL ) {
        return FMOD_ERR_INTERNAL;
    }

    m_helper = helper;

    for ( int i = 0; i < 2; i++ ) {
        CHECK_RESULT( m_buffer[i].init() );
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::release
====================
*/
inline FMOD_RESULT SegmentBuffer::release() {
    CHECK_RESULT( clear() );
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::cacheNextSegment
====================
*/
FMOD_RESULT SegmentBuffer::cacheNextSegment() {
    TransitionType none = { 0 };
    TransitionInfo transition( none, 0 );

    if ( getEntry( m_count - 1 )->getState() != SegmentInstance::Empty ) {
        transition = getEntry( m_count - 1 )->getTransition();
    } else {
        transition = TransitionInfo( TransitionType::END_FLAG, m_helper->getNextSyncTime( m_helper->getCacheTime() ) );
    }

    if ( transition.m_type.m_bits == 0 ) {
        return FMOD_OK;
    }

    SimpleLinkFilter filter( transition.m_type );
    Segment *segment;
    CHECK_RESULT( m_helper->m_player->getNextSegment( &segment, filter ) );

    if ( segment == NULL && !( transition.m_type.m_bits & TransitionType::END_FLAG.m_bits ) ) {
        return FMOD_OK;
    }

    if ( segment != NULL && getEndSegment() == segment->m_id && segment->getTimeline() != 0 &&
         !( transition.m_type.m_bits & TransitionType::END_FLAG.m_bits ) ) {
        return FMOD_OK;
    }

    if ( segment != NULL ) {
        CHECK_RESULT( cacheSegment( transition, segment ) );
    } else {
        m_state = StopPending;
    }

    return FMOD_OK;
} // 0x804D8444

/*
====================
SegmentBuffer::cacheSegment
====================
*/
inline FMOD_RESULT SegmentBuffer::cacheSegment( const TransitionInfo &transition, Segment *segment ) {
    Entry *prev = getEnd();

    if ( getEnd()->getState() != SegmentInstance::ZeroLength ) {
        if ( !advanceEnd() ) {
            return FMOD_OK;
        }
    }

    Entry *end = getEnd();
    CHECK_RESULT( end->clear() );
    CHECK_RESULT( end->cache( m_helper, prev, transition, segment ) );

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::clear
====================
*/
inline FMOD_RESULT SegmentBuffer::clear() {
    for ( int i = 0; i < 2; i++ ) {
        CHECK_RESULT( m_buffer[i].clear() );
    }
    m_start = 0;
    m_count = 1;
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::start
====================
*/
inline FMOD_RESULT SegmentBuffer::start() {
    m_state = StartPending;
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::stop
====================
*/
inline FMOD_RESULT SegmentBuffer::stop() {
    return stopEntries();
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::advanceStart
====================
*/
inline FMOD_RESULT SegmentBuffer::advanceStart() {
    CHECK_RESULT( m_buffer[m_start].clear() );

    if ( m_count > 1 ) {
        m_count--;
        m_start = ( m_start + 1 ) % 2;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::advanceEnd
====================
*/
inline bool SegmentBuffer::advanceEnd() {
    if ( m_count < 2 ) {
        m_count++;
        return true;
    }
    return false;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::getEnd
====================
*/
inline const SegmentBuffer::Entry *SegmentBuffer::getEnd() const {
    return getEntry( m_count - 1 );
} // no copy in retail (dead-stripped or inlined)

inline SegmentBuffer::Entry *SegmentBuffer::getEnd() {
    return getEntry( m_count - 1 );
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::getEntry
====================
*/
inline const SegmentBuffer::Entry *SegmentBuffer::getEntry( int index ) const {
    return &m_buffer[calcIndex( index )];
} // no copy in retail (dead-stripped or inlined)

inline SegmentBuffer::Entry *SegmentBuffer::getEntry( int index ) {
    return &m_buffer[calcIndex( index )];
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::stopEntries
====================
*/
inline FMOD_RESULT SegmentBuffer::stopEntries() {
    for ( unsigned int i = 0; i < m_count; i++ ) {
        CHECK_RESULT( getEntry( i )->stop() );
    }
    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::calcIndex
====================
*/
inline unsigned int SegmentBuffer::calcIndex( int index ) const {
    int i = m_start + index;
    if ( i < 0 ) {
        i += ( -i / 2 + 1 ) * 2;
    } else {
        i = i % 2;
    }
    return i;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::update
====================
*/
FMOD_RESULT SegmentBuffer::update() {
    {
        Entry *prev = NULL;
        for ( unsigned int i = 0; i < m_count; i++ ) {
            CHECK_RESULT( getEntry( i )->update( prev ) );
            prev = getEntry( i );
        }
    }

    while ( m_buffer[m_start].getState() == SegmentInstance::Finished ) {
        CHECK_RESULT( advanceStart() );
    }

    if ( m_state == StartPending ) {
        m_state = Playing;

        if ( m_buffer[m_start].getState() == SegmentInstance::Empty ) {
            CHECK_RESULT( cacheNextSegment() );
            CHECK_RESULT( advanceStart() );
        } else {
            m_helper->startFade( m_helper->getCurrentTime() );
        }
    }

    if ( m_state == Playing ) {
        if ( getEnd()->getState() == SegmentInstance::ZeroLength ) {
            CHECK_RESULT( cacheNextSegment() );
        }

        if ( m_buffer[m_start].getState() == SegmentInstance::Playing ) {
            m_helper->updateSync( m_buffer[m_start].getStartTime(), m_buffer[m_start].getSegment(), false );

            if ( m_start_position != 0 ) {
                CHECK_RESULT( setPosition( m_start_position ) );
                m_start_position = 0;
            }
        }

        if ( !m_helper->getPaused() &&
             ( m_buffer[m_start].getState() == SegmentInstance::Loading ||
               m_buffer[m_start].getState() == SegmentInstance::Playing ) &&
             m_count < 2 ) {
            CHECK_RESULT( cacheNextSegment() );
        }

        {
            unsigned int segment_id = 0;
            unsigned int position   = 0;

            if ( m_buffer[m_start].getSegment() != NULL ) {
                segment_id = m_buffer[m_start].getSegment()->m_id;
            }

            CHECK_RESULT( getPosition( &position ) );
            CHECK_RESULT( m_helper->firePositionChange( segment_id, position ) );
        }
    }

    if ( m_state == StopPending ) {
        while ( m_buffer[m_start].getState() == SegmentInstance::ZeroLength ) {
            CHECK_RESULT( advanceStart() );
        }

        if ( m_buffer[m_start].getState() == SegmentInstance::Empty ) {
            m_state = Stopped;
        }
    }

    return FMOD_OK;
} // 0x804D89E0

/*
====================
SegmentBuffer::setPaused
====================
*/
FMOD_RESULT SegmentBuffer::setPaused( bool paused ) {
    if ( paused != m_helper->getPaused() ) {
        unsigned long long current_time;
        CHECK_RESULT( m_helper->getDSPClock( &current_time ) );

        if ( !paused ) {
            unsigned long long unpause_time = current_time + m_helper->getMinimumDelay();

            for ( unsigned int i = 0; i < m_count; i++ ) {
                getEntry( i )->unpause( unpause_time );
            }

            m_helper->delaySyncStart( unpause_time - m_helper->getPauseTime() );
        } else {
            for ( unsigned int i = 0; i < m_count; i++ ) {
                getEntry( i )->pause();
            }

            m_helper->m_pausetime = current_time;
        }

        m_helper->m_paused = paused;
    }

    return FMOD_OK;
} // 0x804D8F9C

/*
====================
SegmentBuffer::setPosition
====================
*/
FMOD_RESULT SegmentBuffer::setPosition( unsigned int position ) {
    if ( m_buffer[m_start].getState() == SegmentInstance::Playing ) {
        unsigned long long time;
        if ( m_helper->getPaused() ) {
            time = m_helper->getPauseTime();
        } else {
            CHECK_RESULT( m_helper->getDSPClock( &time ) );
        }

        unsigned long long length;
        unsigned long long old_position;
        CHECK_RESULT( m_buffer[m_start].getLength( length ) );
        CHECK_RESULT( m_buffer[m_start].getPosition( time, old_position ) );

        unsigned long long position_dsp = m_helper->calcSamples( (float)position / 1000.0f );
        if ( position_dsp >= length - 1 ) {
            position_dsp = length - 1;
        }

        long long delta = (long long)( position_dsp - old_position );

        if ( m_helper->getPaused() ) {
            for ( unsigned int i = 0; i < m_count; i++ ) {
                CHECK_RESULT( getEntry( i )->seek( delta, m_helper->getPauseTime(), m_helper->getPauseTime() ) );
            }
        } else {
            for ( unsigned int i = 0; i < m_count; i++ ) {
                CHECK_RESULT( getEntry( i )->seek( delta, time, time + m_helper->getMinimumDelay() ) );
            }
        }
    } else {
        m_start_position = position;
    }

    return FMOD_OK;
} // 0x804D9178

/*
====================
SegmentBuffer::getPosition
====================
*/
FMOD_RESULT SegmentBuffer::getPosition( unsigned int *position ) const {
    if ( position == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( m_buffer[m_start].getState() == SegmentInstance::Playing ) {
        unsigned long long time;
        if ( m_helper->getPaused() ) {
            time = m_helper->getPauseTime();
        } else {
            CHECK_RESULT( m_helper->getDSPClock( &time ) );
        }

        unsigned long long pos_dsp;
        CHECK_RESULT( m_buffer[m_start].getPosition( time, pos_dsp ) );

        float pos = m_helper->calcSeconds( pos_dsp );
        *position = (unsigned int)( 0.5f + 1000.0f * pos );
    } else {
        *position = m_start_position;
    }

    return FMOD_OK;
} // 0x804D94C4

/*
====================
SegmentBuffer::isPlaying
====================
*/
bool SegmentBuffer::isPlaying() const {
    return m_state == Playing || m_state == StartPending || m_state == StopPending;
} // 0x804D9618

/*
====================
SegmentBuffer::isEmpty
====================
*/
inline bool SegmentBuffer::isEmpty() const {
    return m_buffer[m_start].getState() == SegmentInstance::Empty;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentBuffer::getStarving
====================
*/
FMOD_RESULT SegmentBuffer::getStarving( bool *starving ) const {
    *starving = false;

    for ( unsigned int i = 0; i < m_count; i++ ) {
        bool tmp;
        CHECK_RESULT( getEntry( i )->getStarving( &tmp ) );
        if ( tmp ) {
            *starving = true;
        }
    }

    return FMOD_OK;
} // 0x804D9640

/*
====================
SegmentBuffer::getStartSegment
====================
*/
unsigned int SegmentBuffer::getStartSegment() const {
    if ( m_buffer[m_start].getSegment() != NULL ) {
        return m_buffer[m_start].getSegment()->m_id;
    }
    return 0;
} // 0x804D9718

/*
====================
SegmentBuffer::getEndSegment
====================
*/
inline unsigned int SegmentBuffer::getEndSegment() const {
    if ( getEnd()->getSegment() != NULL ) {
        return getEnd()->getSegment()->m_id;
    }
    return 0;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentPlayer::SegmentPlayer
====================
*/
SegmentPlayer::SegmentPlayer()
    : m_system( NULL ),
      m_channelgroup( NULL ),
      m_sync_source( NULL ),
      m_sync_target( NULL ),
      m_sync_style( Theme::NoSync ),
      m_query( NULL ),
      m_observer( NULL ) {
} // 0x804D9768

/*
====================
SegmentPlayer::init
====================
*/
FMOD_RESULT SegmentPlayer::init( System *system, ChannelGroup *channelgroup, int queue_length,
                                 MusicSettings *musicsettings ) {
    m_system = system;
    CHECK_RESULT( m_system->createChannelGroup( "segment player", &m_channelgroup ) );

    if ( channelgroup != NULL ) {
        CHECK_RESULT( channelgroup->addGroup( m_channelgroup ) );
    }

    CHECK_RESULT( m_queue.init( queue_length ) );
    CHECK_RESULT( m_helper.init( this, musicsettings ) );
    CHECK_RESULT( m_buffer.init( &m_helper ) );

    m_sync_source = NULL;
    m_sync_target = NULL;
    m_sync_style  = Theme::NoSync;
    m_query       = NULL;
    m_observer    = NULL;

    return FMOD_OK;
} // 0x804D98FC

/*
====================
SegmentPlayer::release
====================
*/
FMOD_RESULT SegmentPlayer::release() {
    CHECK_RESULT( m_queue.release() );
    CHECK_RESULT( m_buffer.release() );
    CHECK_RESULT( m_channelgroup->release() );
#line 1064
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // 0x804D9A70

/*
====================
SegmentPlayer::start
====================
*/
FMOD_RESULT SegmentPlayer::start() {
    return m_buffer.start();
} // 0x804D9BA4

/*
====================
SegmentPlayer::stop
====================
*/
FMOD_RESULT SegmentPlayer::stop() {
    CHECK_RESULT( clearAll() );
    m_buffer.m_state = SegmentBuffer::Stopped;

    return FMOD_OK;
} // 0x804D9BB4

/*
====================
SegmentPlayer::update
====================
*/
FMOD_RESULT SegmentPlayer::update() {
    if ( !m_buffer.isPlaying() ) {
        return FMOD_OK;
    }

    unsigned long long time;
    CHECK_RESULT( m_helper.getDSPClock( &time ) );
    m_helper.m_current_time = time;

    CHECK_RESULT( m_helper.updateFadeState() );
    CHECK_RESULT( m_buffer.update() );

    if ( m_buffer.isEmpty() ) {
        CHECK_RESULT( stop() );
    }

    return FMOD_OK;
} // 0x804D9D14

/*
====================
SegmentPlayer::isEmpty
====================
*/
bool SegmentPlayer::isEmpty() const {
    return m_buffer.isEmpty() && m_queue.m_length == 0;
} // 0x804D9F3C

/*
====================
SegmentPlayer::addSegment
====================
*/
FMOD_RESULT SegmentPlayer::addSegment( unsigned int id ) {
    Segment *segment = SegmentRepository::repository()->getSegment( id );
    if ( segment == NULL ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    CHECK_RESULT( m_queue.enqueue( segment ) );

    return FMOD_OK;
} // 0x804D9F84

/*
====================
SegmentPlayer::clearQueue
====================
*/
FMOD_RESULT SegmentPlayer::clearQueue() {
    return m_queue.clear();
} // 0x804DA028

/*
====================
SegmentPlayer::stopAll
====================
*/
inline FMOD_RESULT SegmentPlayer::stopAll() {
    CHECK_RESULT( clearQueue() );
    CHECK_RESULT( m_buffer.stop() );
    m_helper.clearFadeState();
    CHECK_RESULT( m_channelgroup->setVolume( 1.0f ) );

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
SegmentPlayer::clearAll
====================
*/
inline FMOD_RESULT SegmentPlayer::clearAll() {
    CHECK_RESULT( clearQueue() );
    CHECK_RESULT( m_buffer.clear() );
    m_helper.clearFadeState();
    CHECK_RESULT( m_channelgroup->setVolume( 1.0f ) );

    return FMOD_OK;
} // no copy in retail (dead-stripped or inlined)

/*
====================
hasLength
====================
*/
inline bool hasLength( const Segment *segment ) {
    return segment->getLengthInSeconds() > 0.0f;
}

/*
====================
SegmentPlayer::getNextSegment
====================
*/
FMOD_RESULT SegmentPlayer::getNextSegment( Segment **segment, const LinkFilter &filter ) {
    if ( segment == NULL ) {
        return FMOD_ERR_INTERNAL;
    }

    if ( m_queue.m_length == 0 && m_query != NULL ) {
        unsigned int next_segment;
        CHECK_RESULT( m_query->getNextSegment(
            m_buffer.getEnd()->getSegment() ? m_buffer.getEnd()->getSegment()->m_id : 0, filter, &next_segment ) );
        if ( next_segment != 0 ) {
            Segment *seg = SegmentRepository::repository()->getSegment( next_segment );
            if ( seg != NULL ) {
                m_queue.enqueue( seg );
            }
        }
    }

    Segment *tmp = NULL;
    m_queue.dequeue( &tmp );

    if ( tmp != NULL && !hasLength( tmp ) ) {
        int callbacks_left    = 10;
        Segment *prev_segment = tmp;

        while ( tmp != NULL && !hasLength( tmp ) ) {
            if ( m_queue.m_length == 0 && callbacks_left > 0 ) {
                if ( m_query != NULL ) {
                    unsigned int next_segment;
                    CHECK_RESULT( m_query->getNextSegment( tmp->m_id, filter, &next_segment ) );
                    if ( next_segment != 0 ) {
                        Segment *seg = SegmentRepository::repository()->getSegment( next_segment );
                        if ( seg != NULL ) {
                            m_queue.enqueue( seg );
                        }
                    }
                }
                callbacks_left--;
            }
            prev_segment = tmp;
            m_queue.dequeue( &tmp );
        }

        if ( tmp == NULL ) {
            tmp = prev_segment;
        }
    }

    *segment = tmp;
    return FMOD_OK;
} // 0x804DA084

} // namespace FMOD
