// Reference: SHSM include/fmod/fmod_output_polled.h
/*
 * FMOD::OutputPolled, the base of the outputs whose hardware buffer is polled: a thread (or the system's
 * update) reads the ring buffer's play position and mixes into the blocks the device has played.
 * Virtuals: vtable __vt__Q24FMOD12OutputPolled (the Thread part at 0xF0 has its own table, with thunks)
 * Layout: Gormiti DWARF (sibling.exe types OutputPolled), size 0x220
 */
#ifndef _FMOD_OUTPUT_POLLED_H
#define _FMOD_OUTPUT_POLLED_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/src/fmod_output.h>
#include <libs/FMOD/src/fmod_thread.h>

namespace FMOD {

class OutputPolled : public Output, public Thread {
public:
    int                mCursorBlock;            // 0x214, the next block of the ring buffer to mix
    bool               mPolledFromMainThread;   // 0x218, the mixer runs from System::update
    FMOD_OS_SEMAPHORE *mFinishedSema;           // 0x21C, signalled when a pass has finished

    OutputPolled();

    FMOD_RESULT start();
    FMOD_RESULT stop();

    // Override of Thread (slot 0x20 of the vtable). Mixes the blocks the device has played.
    virtual FMOD_RESULT threadFunc();
    virtual ~OutputPolled() {}                  // weak
};

} // namespace FMOD

#endif /* _FMOD_OUTPUT_POLLED_H */
