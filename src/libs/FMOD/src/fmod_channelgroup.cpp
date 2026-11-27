// Reference: SHSM src/fmod/fmod_channelgroup.cpp
/*
 * fmod_channelgroup.cpp: FMOD::ChannelGroup, the public handle of a channel group. Each method checks
 * its handle and forwards to the internal ChannelGroupI.
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_channelgroup.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_channelgroupi.h>

namespace FMOD {

/*
====================
ChannelGroup::release
====================
*/
FMOD_RESULT ChannelGroup::release() {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->release();
} // 0x8045EAD0

/*
====================
ChannelGroup::setVolume
====================
*/
FMOD_RESULT ChannelGroup::setVolume( float volume ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->setVolume( volume );
} // 0x8045EB08

/*
====================
ChannelGroup::getVolume
====================
*/
FMOD_RESULT ChannelGroup::getVolume( float *volume ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->getVolume( volume );
} // 0x8045EB50

/*
====================
ChannelGroup::setPitch
====================
*/
FMOD_RESULT ChannelGroup::setPitch( float pitch ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->setPitch( pitch );
} // 0x8045EB98

/*
====================
ChannelGroup::setPaused
====================
*/
FMOD_RESULT ChannelGroup::setPaused( bool paused ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->setPaused( paused, true );
} // 0x8045EBE0

/*
====================
ChannelGroup::setMute
====================
*/
FMOD_RESULT ChannelGroup::setMute( bool mute ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->setMute( mute, true );
} // 0x8045EC2C

/*
====================
ChannelGroup::getMute
====================
*/
FMOD_RESULT ChannelGroup::getMute( bool *mute ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->getMute( mute );
} // 0x8045EC78

/*
====================
ChannelGroup::stop
====================
*/
FMOD_RESULT ChannelGroup::stop() {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->stop();
} // 0x8045ECC0

/*
====================
ChannelGroup::overrideReverbProperties
====================
*/
FMOD_RESULT ChannelGroup::overrideReverbProperties( const FMOD_REVERB_CHANNELPROPERTIES *prop ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->overrideReverbProperties( prop );
} // 0x8045ECF8

/*
====================
ChannelGroup::overrideSpeakerMix
====================
*/
FMOD_RESULT ChannelGroup::overrideSpeakerMix( float frontleft, float frontright, float center, float lfe, float backleft, float backright, float sideleft, float sideright ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->overrideSpeakerMix( frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright );
} // 0x8045ED40

/*
====================
ChannelGroup::addGroup
====================
*/
FMOD_RESULT ChannelGroup::addGroup( ChannelGroup *group ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->addGroup( reinterpret_cast<ChannelGroupI *>( group ) );
} // 0x8045EDC8

/*
====================
ChannelGroup::getDSPHead
====================
*/
FMOD_RESULT ChannelGroup::getDSPHead( DSP **dsp ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->getDSPHead( reinterpret_cast<DSPI **>( dsp ) );
} // 0x8045EE10

/*
====================
ChannelGroup::addDSP
====================
*/
FMOD_RESULT ChannelGroup::addDSP( DSP *dsp, DSPConnection **connection ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->addDSP( reinterpret_cast<DSPI *>( dsp ), reinterpret_cast<DSPConnectionI **>( connection ) );
} // 0x8045EE58

/*
====================
ChannelGroup::getNumChannels
====================
*/
FMOD_RESULT ChannelGroup::getNumChannels( int *numchannels ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->getNumChannels( numchannels );
} // 0x8045EEB0

/*
====================
ChannelGroup::getChannel
====================
*/
FMOD_RESULT ChannelGroup::getChannel( int index, Channel **channel ) {
    FMOD_RESULT    result;
    ChannelGroupI *channelgroupi;

    result = ChannelGroupI::validate( this, &channelgroupi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return channelgroupi->getChannel( index, channel );
} // 0x8045EEF8

} // namespace FMOD
