// Reference: SHSM src/fmod/fmod_sound.cpp
/*
 * fmod_sound.cpp: FMOD::Sound, the public handle of a sound. Each method checks
 * its handle and forwards to the internal SoundI.
 * Names and layout: Gormiti link map and DWARF (fmodex.a fmod_sound.obj)
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_sound.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_soundi.h>

namespace FMOD {

/*
====================
Sound::release
====================
*/
FMOD_RESULT Sound::release() {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return soundi->release( true );
} // 0x804A433C

/*
====================
Sound::setDefaults
====================
*/
FMOD_RESULT Sound::setDefaults( float frequency, float volume, float pan, int priority ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->setDefaults( frequency, volume, pan, priority );
} // 0x804A4384

/*
====================
Sound::getDefaults
====================
*/
FMOD_RESULT Sound::getDefaults( float *frequency, float *volume, float *pan, int *priority ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getDefaults( frequency, volume, pan, priority );
} // 0x804A4424

/*
====================
Sound::setSubSound
====================
*/
FMOD_RESULT Sound::setSubSound( int index, Sound *subsound ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->setSubSound( index, (SoundI *)subsound );
} // 0x804A44C4

/*
====================
Sound::getSubSound
====================
*/
FMOD_RESULT Sound::getSubSound( int index, Sound **subsound ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getSubSound( index, (SoundI **)subsound );
} // 0x804A4544

/*
====================
Sound::getName

Reconstructed from the target (SHSM's link has no copy); the same check-and-forward as its neighbours.
====================
*/
FMOD_RESULT Sound::getName( char *name, int namelen ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getName( name, namelen );
} // 0x804A45C4

/*
====================
Sound::getLength
====================
*/
FMOD_RESULT Sound::getLength( unsigned int *length, FMOD_TIMEUNIT lengthtype ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getLength( length, lengthtype );
} // 0x804A4644

/*
====================
Sound::getFormat
====================
*/
FMOD_RESULT Sound::getFormat( FMOD_SOUND_TYPE *type, FMOD_SOUND_FORMAT *format, int *channels, int *bits ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getFormat( type, format, channels, bits );
} // 0x804A46C4

/*
====================
Sound::getNumSubSounds
====================
*/
FMOD_RESULT Sound::getNumSubSounds( int *numsubsounds ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getNumSubSounds( numsubsounds );
} // 0x804A4764

/*
====================
Sound::getOpenState
====================
*/
FMOD_RESULT Sound::getOpenState( FMOD_OPENSTATE *openstate, unsigned int *percentbuffered, bool *starving ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return soundi->getOpenState( openstate, percentbuffered, starving );
} // 0x804A47D4

/*
====================
Sound::getNumSyncPoints
====================
*/
FMOD_RESULT Sound::getNumSyncPoints( int *numsyncpoints ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getNumSyncPoints( numsyncpoints );
} // 0x804A4848

/*
====================
Sound::getSyncPoint
====================
*/
FMOD_RESULT Sound::getSyncPoint( int index, FMOD_SYNCPOINT **point ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getSyncPoint( index, point );
} // 0x804A48B8

/*
====================
Sound::getSyncPointInfo
====================
*/
FMOD_RESULT Sound::getSyncPointInfo( FMOD_SYNCPOINT *point, char *name, int namelen, unsigned int *offset,
                                     FMOD_TIMEUNIT offsettype ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getSyncPointInfo( point, name, namelen, offset, offsettype );
} // 0x804A4938

/*
====================
Sound::setMode
====================
*/
FMOD_RESULT Sound::setMode( FMOD_MODE mode ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->setMode( mode );
} // 0x804A49C8

/*
====================
Sound::getMode
====================
*/
FMOD_RESULT Sound::getMode( FMOD_MODE *mode ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getMode( mode );
} // 0x804A4A38

/*
====================
Sound::setLoopCount
====================
*/
FMOD_RESULT Sound::setLoopCount( int loopcount ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->setLoopCount( loopcount );
} // 0x804A4AA8

/*
====================
Sound::getMusicNumChannels
====================
*/
FMOD_RESULT Sound::getMusicNumChannels( int *numchannels ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getMusicNumChannels( numchannels );
} // no copy in retail (dead-stripped)

/*
====================
Sound::setMusicChannelVolume
====================
*/
FMOD_RESULT Sound::setMusicChannelVolume( int channel, float volume ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->setMusicChannelVolume( channel, volume );
} // no copy in retail (dead-stripped)

/*
====================
Sound::setUserData

Reconstructed from the target (SHSM's link has no copy).
====================
*/
FMOD_RESULT Sound::setUserData( void *_userdata ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->setUserData( _userdata );
} // 0x804A4B18

/*
====================
Sound::getUserData

Reconstructed from the target (SHSM's link has no copy). Unlike the others it does not check the
open state.
====================
*/
FMOD_RESULT Sound::getUserData( void **_userdata ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return soundi->getUserData( _userdata );
} // 0x804A4B88

/*
====================
Sound::getMemoryInfo
====================
*/
FMOD_RESULT Sound::getMemoryInfo( unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused,
                                  unsigned int *memoryused_array ) {
    FMOD_RESULT result;
    SoundI     *soundi;

    result = SoundI::validate( this, &soundi );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( soundi->mOpenState != FMOD_OPENSTATE_READY && soundi->mOpenState != FMOD_OPENSTATE_SETPOSITION ) {
        return FMOD_ERR_NOTREADY;
    }

    return soundi->getMemoryInfo( memorybits, event_memorybits, memoryused, memoryused_array );
} // 0x804A4BDC

} // namespace FMOD
