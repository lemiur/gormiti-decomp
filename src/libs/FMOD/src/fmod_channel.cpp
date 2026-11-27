// Reference: SHSM src/fmod/fmod_channel.cpp
/*
 * fmod_channel.cpp: FMOD::Channel, the public handle of a channel. Each method checks
 * its handle and forwards to the internal ChannelI.
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_channel.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_channeli.h>

namespace FMOD {

/*
====================
Channel::stop
====================
*/
FMOD_RESULT Channel::stop() {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->stop();
} // 0x804A2CD4

/*
====================
Channel::setPaused
====================
*/
FMOD_RESULT Channel::setPaused( bool paused ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setPaused( paused );
} // 0x804A2D0C

/*
====================
Channel::getPaused
====================
*/
FMOD_RESULT Channel::getPaused( bool *paused ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( paused ) {
            *paused = false;
        }
        return result;
    }

    return channeli->getPaused( paused );
} // 0x804A2D54

/*
====================
Channel::setVolume
====================
*/
FMOD_RESULT Channel::setVolume( float volume ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setVolume( volume, false );
} // 0x804A2DAC

/*
====================
Channel::getVolume
====================
*/
FMOD_RESULT Channel::getVolume( float *volume ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( volume ) {
            *volume = 0.0f;
        }
        return result;
    }

    return channeli->getVolume( volume );
} // 0x804A2DF8

/*
====================
Channel::setFrequency
====================
*/
FMOD_RESULT Channel::setFrequency( float frequency ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setFrequency( frequency );
} // 0x804A2E50

/*
====================
Channel::setPan
====================
*/
FMOD_RESULT Channel::setPan( float pan ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setPan( pan, true );
} // 0x804A2E98

/*
====================
Channel::setDelay
====================
*/
FMOD_RESULT Channel::setDelay( FMOD_DELAYTYPE delaytype, unsigned int delayhi, unsigned int delaylo ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setDelay( delaytype, delayhi, delaylo );
} // 0x804A2EE4

/*
====================
Channel::getDelay
====================
*/
FMOD_RESULT Channel::getDelay( FMOD_DELAYTYPE delaytype, unsigned int *delayhi, unsigned int *delaylo ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( delayhi ) {
            *delayhi = 0;
        }
        if ( delaylo ) {
            *delaylo = 0;
        }
        return result;
    }

    return channeli->getDelay( delaytype, delayhi, delaylo );
} // 0x804A2F4C

/*
====================
Channel::setSpeakerMix
====================
*/
FMOD_RESULT Channel::setSpeakerMix( float frontleft, float frontright, float center, float lfe, float backleft,
                                    float backright, float sideleft, float sideright ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setSpeakerMix( frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright,
                                    true );
} // 0x804A2FD4

/*
====================
Channel::setSpeakerLevels
====================
*/
FMOD_RESULT Channel::setSpeakerLevels( FMOD_SPEAKER speaker, float *levels, int numlevels ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setSpeakerLevels( speaker, levels, numlevels, true );
} // 0x804A3060

/*
====================
Channel::setInputChannelMix
====================
*/
FMOD_RESULT Channel::setInputChannelMix( float *levels, int numlevels ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setInputChannelMix( levels, numlevels );
} // 0x804A30CC

/*
====================
Channel::setMute
====================
*/
FMOD_RESULT Channel::setMute( bool mute ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setMute( mute );
} // 0x804A3124

/*
====================
Channel::setPriority
====================
*/
FMOD_RESULT Channel::setPriority( int priority ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setPriority( priority );
} // 0x804A316C

/*
====================
Channel::setPosition
====================
*/
FMOD_RESULT Channel::setPosition( unsigned int position, FMOD_TIMEUNIT postype ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setPosition( position, postype );
} // 0x804A31B4

/*
====================
Channel::getPosition
====================
*/
FMOD_RESULT Channel::getPosition( unsigned int *position, FMOD_TIMEUNIT postype ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( position ) {
            *position = 0;
        }
        return result;
    }

    return channeli->getPosition( position, postype );
} // 0x804A320C

/*
====================
Channel::setReverbProperties
====================
*/
FMOD_RESULT Channel::setReverbProperties( const FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setReverbProperties( prop );
} // 0x804A3274

/*
====================
Channel::getReverbProperties
====================
*/
FMOD_RESULT Channel::getReverbProperties( FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->getReverbProperties( prop );
} // 0x804A32BC

/*
====================
Channel::setChannelGroup
====================
*/
FMOD_RESULT Channel::setChannelGroup( ChannelGroup *channelgroup ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setChannelGroup( reinterpret_cast<ChannelGroupI *>( channelgroup ) );
} // 0x804A3304

/*
====================
Channel::setCallback
====================
*/
FMOD_RESULT Channel::setCallback( FMOD_RESULT ( F_CALLBACK *callback )( FMOD_CHANNEL *channel,
                                                                       FMOD_CHANNEL_CALLBACKTYPE type,
                                                                       void *data1, void *data2 ) ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setCallback( callback );
} // 0x804A334C

/*
====================
Channel::set3DAttributes
====================
*/
FMOD_RESULT Channel::set3DAttributes( const FMOD_VECTOR *pos, const FMOD_VECTOR *vel ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->set3DAttributes( pos, vel );
} // 0x804A3394

/*
====================
Channel::get3DAttributes
====================
*/
FMOD_RESULT Channel::get3DAttributes( FMOD_VECTOR *pos, FMOD_VECTOR *vel ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( pos ) {
            pos->z = 0.0f;
            pos->y = 0.0f;
            pos->x = 0.0f;
        }
        if ( vel ) {
            vel->z = 0.0f;
            vel->y = 0.0f;
            vel->x = 0.0f;
        }
        return result;
    }

    return channeli->get3DAttributes( pos, vel );
} // 0x804A33EC

/*
====================
Channel::set3DMinMaxDistance
====================
*/
FMOD_RESULT Channel::set3DMinMaxDistance( float mindistance, float maxdistance ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->set3DMinMaxDistance( mindistance, maxdistance );
} // 0x804A3474

/*
====================
Channel::set3DConeOrientation
====================
*/
FMOD_RESULT Channel::set3DConeOrientation( FMOD_VECTOR *orientation ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->set3DConeOrientation( orientation );
} // 0x804A34CC

/*
====================
Channel::set3DOcclusion
====================
*/
FMOD_RESULT Channel::set3DOcclusion( float directocclusion, float reverbocclusion ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->set3DOcclusion( directocclusion, reverbocclusion );
} // 0x804A3514

/*
====================
Channel::set3DSpread
====================
*/
FMOD_RESULT Channel::set3DSpread( float angle ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->set3DSpread( angle );
} // 0x804A356C

/*
====================
Channel::set3DPanLevel
====================
*/
FMOD_RESULT Channel::set3DPanLevel( float level ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->set3DPanLevel( level );
} // 0x804A35B4

/*
====================
Channel::set3DDopplerLevel
====================
*/
FMOD_RESULT Channel::set3DDopplerLevel( float level ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->set3DDopplerLevel( level );
} // 0x804A35FC

/*
====================
Channel::isPlaying
====================
*/
FMOD_RESULT Channel::isPlaying( bool *isplaying ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( isplaying ) {
            *isplaying = false;
        }
        return result;
    }

    return channeli->isPlaying( isplaying );
} // 0x804A3644

/*
====================
Channel::getAudibility
====================
*/
FMOD_RESULT Channel::getAudibility( float *audibility ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( audibility ) {
            *audibility = 0.0f;
        }
        return result;
    }

    return channeli->getAudibility( audibility );
} // 0x804A369C

/*
====================
Channel::getCurrentSound
====================
*/
FMOD_RESULT Channel::getCurrentSound( Sound **sound ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( sound ) {
            *sound = NULL;
        }
        return result;
    }

    return channeli->getCurrentSound( reinterpret_cast<SoundI **>( sound ) );
} // 0x804A36F4

/*
====================
Channel::setMode
====================
*/
FMOD_RESULT Channel::setMode( FMOD_MODE mode ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setMode( mode );
} // 0x804A374C

/*
====================
Channel::getMode
====================
*/
FMOD_RESULT Channel::getMode( FMOD_MODE *mode ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( mode ) {
            *mode = 0;
        }
        return result;
    }

    return channeli->getMode( mode );
} // 0x804A3794

/*
====================
Channel::setUserData
====================
*/
FMOD_RESULT Channel::setUserData( void *userdata ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channeli->setUserData( userdata );
} // 0x804A37EC

/*
====================
Channel::getUserData
====================
*/
FMOD_RESULT Channel::getUserData( void **userdata ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( userdata ) {
            *userdata = NULL;
        }
        return result;
    }

    return channeli->getUserData( userdata );
} // 0x804A3834

/*
====================
Channel::getMemoryInfo
====================
*/
FMOD_RESULT Channel::getMemoryInfo( unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused,
                                    unsigned int *memoryused_array ) {
    FMOD_RESULT    result;
    ChannelI      *channeli;

    result = ChannelI::validate( this, &channeli );
    if ( result != FMOD_OK ) {
        if ( memoryused ) {
            *memoryused = 0;
        }
        if ( memoryused_array ) {
            *memoryused_array = 0;
        }
        return result;
    }

    return channeli->getMemoryInfo( memorybits, event_memorybits, memoryused, memoryused_array );
} // 0x804A388C

} // namespace FMOD
