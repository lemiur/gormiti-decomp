/*
 * fmod_globals.h: FMOD's global state, one object reached through FMOD::gGlobal (fmod_globals.cpp).
 * Header name: Gormiti DWARF (the FMOD units' line tables list fmod_globals.h); the struct moved here from
 * SHSM's fmod_memory.h.
 */
// Reference: SHSM include/fmod/fmod_memory.h
#ifndef _FMOD_GLOBALS_H
#define _FMOD_GLOBALS_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_linkedlist.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/lib/dlmalloc/dlmalloc.h>

namespace FMOD {

class MemPool;

/*
 * FMOD's global state, reached through one pointer (FMOD::gGlobal), defined in fmod_globals.cpp.
 * Layout: Gormiti DWARF (Global, size 0x58); members past 0x38 keep placeholder names.
 */
struct Global {
    LinkedListNode  *mSystemHead;       // 0x0, head of the list of created systems
    MemPool         *mMemPool;          // 0x4
    int              mSystemInitCount;  // 0x8
    unsigned char    field_0xC[0x10 - 0xC];
    FMOD_UINT64P     mDSPClock;         // 0x10
    unsigned int     mDSPClockTimeStamp; // 0x18
    int              mFileBusy;         // 0x1C
    FMOD_SYSTEM_CALLBACK mSystemCallback; // 0x20, NULL until the application sets one
    FMOD_MEMORY_TYPE mMemoryTypeFlags;  // 0x24, set by FMOD_Memory_Initialize
    LinkedListNode   mFileThreadHead;   // 0x28
    FMOD_OS_CRITICALSECTION *mFileCrit; // 0x34
    FMOD_OS_CRITICALSECTION *mAsyncCrit; // 0x38, guards the async thread list
    malloc_params    mDLMallocParams;   // 0x3C, dlmalloc's parameters (dlmalloc.cpp points mparams here)
    int              mRandomValue;      // 0x54

    Global() {
        init();
    }

    void init();                        // sets the state up (fmod_globals.cpp)
};

// The global state (fmod_globals.cpp: gGlobal, pointing at gGlobalMem).
extern Global *gGlobal;

} // namespace FMOD

#endif /* _FMOD_GLOBALS_H */
