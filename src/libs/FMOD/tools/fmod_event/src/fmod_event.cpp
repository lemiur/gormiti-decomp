// Reference: SHSM src/fmod/fmod_event.cpp
// Unit name and boundary: Gormiti link map (fmod_event.a fmod_event.obj)

#include <stddef.h>
#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_event.h>

/*
====================
FMOD_EventSystem_Create
====================
*/
extern "C" FMOD_RESULT F_API FMOD_EventSystem_Create( FMOD_EVENTSYSTEM **eventsystem ) {
    return FMOD::EventSystem_CreateInternal( (FMOD::EventSystem **)eventsystem, NULL );
} // 0x804AEC6C
