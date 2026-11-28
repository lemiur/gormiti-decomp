/*
 * FMOD::EventImplComplex: the body of a complex event (EventI::m_impl): its layers, its parameters
 * and its user properties. The Final ELF's line tables name this header (fmod_eventparameteri.cpp).
 * Layout: Gormiti DWARF (sibling.exe types EventImplComplex), size 0x2C.
 * Virtuals: retail vtable __vt__Q24FMOD16EventImplComplex: every slot of EventImpl but init is
 * overridden, in EventImpl's order. Only the members used so far are declared besides.
 */
#ifndef _FMOD_EVENTIMPL_COMPLEX_H
#define _FMOD_EVENTIMPL_COMPLEX_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_linkedlist.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventimpl.h>

namespace FMOD {

class EventImplComplex : public EventImpl {
public:
    LinkedListNode m_layerhead;         // 0x08, the EventLayers
    LinkedListNode m_parameterhead;     // 0x14, the EventParameterIs
    LinkedListNode m_userpropertyhead;  // 0x20, the EventUserPropertys

    virtual FMOD_RESULT release();
    virtual FMOD_RESULT releaseData();
    virtual FMOD_RESULT unloadAllSounds();
    virtual FMOD_RESULT updateTimeParameters( unsigned int delta );
    virtual FMOD_RESULT update( unsigned int elapsed_time, unsigned int updateflags );
    virtual FMOD_RESULT createDSPNetwork();
    virtual FMOD_RESULT releaseDSPNetwork();
    virtual FMOD_RESULT createStreams( unsigned int eventmode );
    virtual FMOD_RESULT stop();
    virtual FMOD_RESULT buildSoundBankList();
    virtual FMOD_RESULT updateEnvelopes( void *data );
    virtual FMOD_RESULT getLengthMs( int *length );
    virtual FMOD_RESULT getPositionMs( unsigned int *position );
    virtual FMOD_RESULT getChannelsPlaying( int *channelsplaying );
    virtual FMOD_RESULT getAudibility( float *volume );
    virtual FMOD_RESULT estimateAudibility( float *audibility );
    virtual FMOD_RESULT start();
    virtual FMOD_RESULT getParameter( const char *name, EventParameter **parameter );
    virtual FMOD_RESULT getParameterByIndex( int index, EventParameter **parameter );
    virtual FMOD_RESULT getParameterWithDef( EventParameterDef *def, EventParameterI **parameter );
    virtual FMOD_RESULT getNumParameters( int *numparameters );
    virtual FMOD_RESULT getProperty( const char *propertyname, void *value );
    virtual FMOD_RESULT getPropertyByIndex( int propertyindex, void *value );
    virtual FMOD_RESULT getNumProperties( int *numproperties );
    virtual FMOD_RESULT getPropertyInfo( int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type );
    virtual FMOD_RESULT getState( unsigned int *state );
    virtual FMOD_RESULT willTerminate( int *terminate ) const;
    virtual FMOD_RESULT getParameterByIndexInternal( int index, EventParameterI **parameter );
    virtual FMOD_RESULT duplicateEvent( EventI *dstevent, SimpleMemPool *mempool );
    virtual FMOD_RESULT copyProperties( EventI *dstevent );
    virtual FMOD_RESULT setupInstance();
    virtual FMOD_RESULT load( File *file, unsigned int fileversion );
    virtual FMOD_RESULT dereferenceSoundnames( SoundDef *sounddeflisthead, int fileversion );
    virtual FMOD_RESULT soundJustPlayed( EventSound *sound );
    virtual FMOD_RESULT soundJustStopped( EventSound *sound );
    virtual FMOD_RESULT useSoftware( EventSound *sound, bool *software );
    virtual FMOD_RESULT getPriority( EventSound *sound, int *priority );
    virtual FMOD_RESULT getChannelGroup( EventSound *sound, ChannelGroup **channelgroup );
    virtual FMOD_RESULT hasPanEnvelope( EventSound *sound, bool *has );
    virtual FMOD_RESULT hasSpeakerLevelEnvelope( EventSound *sound, bool *has );
    virtual FMOD_RESULT getSound( int layerindex, int soundindex, EventSound **sound );
    virtual FMOD_RESULT rescheduleSounds();
    virtual FMOD_RESULT clearPreviousSoundPointers( EventSound *sound );
    virtual FMOD_RESULT setMode();
    virtual FMOD_RESULT setMinMaxDistance();
    virtual FMOD_RESULT setProperty( const char *propertyname, void *value );
    virtual FMOD_RESULT setPropertyByIndex( int propertyindex, void *value );
    virtual FMOD_RESULT set3DAttributes();
    virtual FMOD_RESULT setReverbProperties();
    virtual FMOD_RESULT getTimeOffset( EventSound *sound, float *timeoffset );
    virtual FMOD_RESULT setReverbWetLevelDB();
    virtual FMOD_RESULT setReverbDryLevelDB();
};

} // namespace FMOD

#endif /* _FMOD_EVENTIMPL_COMPLEX_H */
