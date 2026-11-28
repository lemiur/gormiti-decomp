// Reference: SHSM include/revolution/os/OSReset.h
#ifndef REVOLUTION_OS_OSRESET_H
#define REVOLUTION_OS_OSRESET_H

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef BOOL (*OSShutdownFunction)(BOOL final, u32 event);

typedef struct OSShutdownFunctionInfo {
    OSShutdownFunction func;
    u32 priority;               /* lower runs first */
    struct OSShutdownFunctionInfo* next;
    struct OSShutdownFunctionInfo* prev;
} OSShutdownFunctionInfo;

typedef struct OSShutdownFunctionQueue {
    OSShutdownFunctionInfo* head;
    OSShutdownFunctionInfo* tail;
} OSShutdownFunctionQueue;

/* Events handed to the shutdown functions (names after robojumper/sdk_2009-12-11; events 1 and 3 are unnamed). */
#define OS_SHUTDOWN_EVENT_FATAL          0
#define OS_SHUTDOWN_EVENT_1              1
#define OS_SHUTDOWN_EVENT_SHUTDOWN       2
#define OS_SHUTDOWN_EVENT_3              3
#define OS_SHUTDOWN_EVENT_RESTART        4
#define OS_SHUTDOWN_EVENT_RETURN_TO_MENU 5
#define OS_SHUTDOWN_EVENT_LAUNCH_APP     6

/* TRUE once the idle-mode shutdown has chosen to return to the system menu instead of standby. */
extern BOOL __OSIsReturnToIdle;

void OSRegisterShutdownFunction(OSShutdownFunctionInfo* info);
BOOL __OSCallShutdownFunctions(BOOL final, u32 event);
void __OSShutdownDevices(u32 event);
void OSShutdownSystem(void);
void OSRestart(u32 resetCode);
void OSReturnToMenu(void);
void OSReturnToDataManager(void);
void __OSReturnToMenuForError(void);
void __OSHotResetForError(void);
u32 OSGetResetCode(void);
void OSResetSystem(int reset, u32 resetCode, int forceMenu);

/* Flag in the reset code that marks a restart (as opposed to a cold boot). */
#define OS_RESET_RESTART 0x80000000

/* TRUE when the program was started by a restart (reset code bit 31) rather than a cold boot. */
#define OSIsRestart() ((OSGetResetCode() & OS_RESET_RESTART) ? TRUE : FALSE)

#ifdef __cplusplus
}
#endif

#endif
