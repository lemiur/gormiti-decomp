// Reference: SHSM src/revolution/os/OSSemaphore.c
#include <revolution/os.h>

/*
 * Reference: doldecomp/brawl src/revolution/OS/OSSemaphore.c (function bodies) and
 * include/OpenRVL/include/revolution/OS/OSSemaphore.h (the volatile count).
 */

/*
 * OSInitSemaphore
 *
 * Sets the count of sem, with no waiting threads.
 */
// 0x8039BDF0
void OSInitSemaphore(OSSemaphore* sem, s32 count) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    OSInitThreadQueue(&sem->queue);
    sem->count = count;
    OSRestoreInterrupts(enabled);
}

/*
 * OSWaitSemaphore
 *
 * Waits for a positive count and decrements it. Returns the count before
 * the decrement.
 */
// 0x8039BE50
s32 OSWaitSemaphore(OSSemaphore* sem) {
    BOOL enabled;
    s32 count;

    enabled = OSDisableInterrupts();
    while ((count = sem->count) <= 0) {
        OSSleepThread(&sem->queue);
    }
    sem->count--;
    OSRestoreInterrupts(enabled);
    return count;
}

/*
 * OSSignalSemaphore
 *
 * Increments the count and wakes the waiters. Returns the count before the
 * increment.
 */
// 0x8039BEC0
s32 OSSignalSemaphore(OSSemaphore* sem) {
    BOOL enabled;
    s32 count;

    enabled = OSDisableInterrupts();
    count = sem->count++;
    OSWakeupThread(&sem->queue);
    OSRestoreInterrupts(enabled);
    return count;
}

/*
 * OSGetSemaphoreCount
 *
 * Returns the count of sem.
 */
s32 OSGetSemaphoreCount(OSSemaphore* sem) {
    return sem->count;
} // no copy in retail
