// Reference: SHSM src/fmod/fmod_os_output.cpp
/*
 * fmod_os_output.cpp: FMOD's operating-system output layer for the Wii: which output exists and its
 * registration.
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_os_output.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/wii/src/fmod_output_revolution.h>
#include <libs/FMOD/src/fmod_pluginfactory.h>
#include <libs/FMOD/src/fmod_types.h>

using namespace FMOD;

/*
====================
FMOD_OS_Output_Register

Registers the Wii output with the plugin factory. Unlike SHSM's copy, this one passes the factory's
error on.
====================
*/
FMOD_RESULT FMOD_OS_Output_Register( PluginFactory *pluginfactory ) {
    CHECK_RESULT( pluginfactory->registerOutput( OutputRevolution::getDescriptionEx(), 0 ) );

    return FMOD_OK;
} // 0x8048275C

/*
====================
FMOD_OS_Output_GetDefault

The Wii has the one output.
====================
*/
FMOD_RESULT FMOD_OS_Output_GetDefault( FMOD_OUTPUTTYPE *outputtype ) {
    if ( !outputtype ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *outputtype = FMOD_OUTPUTTYPE_WII;

    return FMOD_OK;
} // 0x804827AC
