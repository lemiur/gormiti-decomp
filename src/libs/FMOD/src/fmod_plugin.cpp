// Reference: SHSM src/fmod/fmod_plugin.cpp
/*
 * fmod_plugin.cpp: FMOD::Plugin, the base of the systems' loadable units. The allocation tag carries
 * the original file's line number (#line, from the target's constant and the Final ELF's line table).
 */
#include <libs/FMOD/src/fmod_globals.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_plugin.h>

namespace FMOD {

/*
====================
Plugin::release

Frees the unit.
====================
*/
FMOD_RESULT Plugin::release() {
#line 30
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // 0x80468530

} // namespace FMOD
