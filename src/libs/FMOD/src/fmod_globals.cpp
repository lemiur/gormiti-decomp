// Reference: SHSM src/fmod/fmod_globals.cpp
/*
 * fmod_globals.cpp: FMOD's global state, the head of the list of systems and the global memory pool.
 * The static initialiser constructs the three objects; SystemI's implicit destructor is emitted here,
 * the first unit that registers one for destruction.
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_globals.obj)

#include <libs/FMOD/src/fmod_globals.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_systemi.h>

namespace FMOD {

// The objects behind the global state, file-local (Gormiti DWARF: static); gGlobal points at the first.
static Global  gGlobalMem;
static SystemI gSystemHeadMem;
static MemPool gSystemPoolMem;

Global *gGlobal = &gGlobalMem;

} // namespace FMOD

namespace FMOD {

/*
====================
Global::init

Points the state at the system list head and the pool and clears the rest. Inlined into the
constructor of gGlobalMem; its out-of-line copy is dead-stripped (Gormiti map: UNUSED).
====================
*/
// Body kept (Gormiti map: UNUSED out-of-line copy): inlined into __sinit_\fmod_globals_cpp through Global::Global (38% without it).
void Global::init() {
    mSystemHead        = &gSystemHeadMem;
    mMemPool           = &gSystemPoolMem;
    mDSPClock.mHi      = 0;
    mDSPClock.mLo      = 0;
    mDSPClockTimeStamp = 0;
    mSystemInitCount   = 0;
    mFileBusy          = 0;
    mSystemCallback    = NULL;
    mMemoryTypeFlags   = 0;
    mFileCrit          = NULL;
} // no copy in retail (inlined)

} // namespace FMOD
