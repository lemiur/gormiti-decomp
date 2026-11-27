// Reference: SHSM src/fmod/fmod_reverb.cpp
/*
 * fmod_reverb.cpp: FMOD::Reverb, the public handle of a reverb. Each method checks its handle and
 * forwards to the internal ReverbI.
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_reverb.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_reverbi.h>

namespace FMOD {

/*
====================
Reverb::release

Frees the reverb.
====================
*/
FMOD_RESULT Reverb::release() {
    FMOD_RESULT result;
    ReverbI    *reverbi;

    result = ReverbI::validate( this, &reverbi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return reverbi->release( true );
} // 0x80469980

/*
====================
Reverb::set3DAttributes
====================
*/
FMOD_RESULT Reverb::set3DAttributes( const FMOD_VECTOR *position, float mindistance, float maxdistance ) {
    FMOD_RESULT result;
    ReverbI    *reverbi;

    result = ReverbI::validate( this, &reverbi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return reverbi->set3DAttributes( position, mindistance, maxdistance );
} // 0x804699BC

/*
====================
Reverb::get3DAttributes
====================
*/
FMOD_RESULT Reverb::get3DAttributes( FMOD_VECTOR *position, float *mindistance, float *maxdistance ) {
    FMOD_RESULT result;
    ReverbI    *reverbi;

    result = ReverbI::validate( this, &reverbi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return reverbi->get3DAttributes( position, mindistance, maxdistance );
} // 0x80469A24

/*
====================
Reverb::setProperties
====================
*/
FMOD_RESULT Reverb::setProperties( const FMOD_REVERB_PROPERTIES *prop ) {
    FMOD_RESULT result;
    ReverbI    *reverbi;

    result = ReverbI::validate( this, &reverbi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return reverbi->setProperties( prop );
} // 0x80469A8C

/*
====================
Reverb::getProperties
====================
*/
FMOD_RESULT Reverb::getProperties( FMOD_REVERB_PROPERTIES *prop ) {
    FMOD_RESULT result;
    ReverbI    *reverbi;

    result = ReverbI::validate( this, &reverbi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return reverbi->getProperties( prop );
} // 0x80469AD4

/*
====================
Reverb::setActive
====================
*/
FMOD_RESULT Reverb::setActive( bool active ) {
    FMOD_RESULT result;
    ReverbI    *reverbi;

    result = ReverbI::validate( this, &reverbi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return reverbi->setActive( active );
} // 0x80469B1C

/*
====================
Reverb::getActive
====================
*/
FMOD_RESULT Reverb::getActive( bool *active ) {
    FMOD_RESULT result;
    ReverbI    *reverbi;

    result = ReverbI::validate( this, &reverbi );
    if ( result != FMOD_OK ) {
        return result;
    }

    return reverbi->getActive( active );
} // 0x80469B64

} // namespace FMOD
