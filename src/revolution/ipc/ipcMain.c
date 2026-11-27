// Reference: SHSM src/revolution/ipc/ipcMain.c
#include <revolution/ipc.h>
#include <revolution/os.h>

static void* IPCBufferHi;
static void* IPCBufferLo;
static void* IPCCurrentBufferHi;
static void* IPCCurrentBufferLo;
static u8 Initialized;

/*
 * IPCInit
 *
 * Takes the IPC buffer bounds from OS on first use.
 */
void IPCInit(void) {
    if (!Initialized) {
        IPCBufferHi = __OSGetIPCBufferHi();
        IPCBufferLo = __OSGetIPCBufferLo();
        IPCCurrentBufferHi = IPCBufferHi;
        IPCCurrentBufferLo = IPCBufferLo;
        Initialized = TRUE;
    }
} // 0x803C0160

/*
 * IPCReInit
 *
 * Unconditionally resets the IPC buffer to its full OS bounds.
 */
void IPCReInit(void) {
    Initialized = FALSE;
    IPCBufferHi = __OSGetIPCBufferHi();
    IPCBufferLo = __OSGetIPCBufferLo();
    IPCCurrentBufferHi = IPCBufferHi;
    IPCCurrentBufferLo = IPCBufferLo;
    Initialized = TRUE;
} // 0x803C01B0

u32 IPCReadReg(u32 regIdx) {
    return __IPCRegs[regIdx];
} // 0x803C0200

void IPCWriteReg(u32 regIdx, u32 data) {
    __IPCRegs[regIdx] = data;
} // 0x803C0210

void* IPCGetBufferHi(void) {
    return IPCCurrentBufferHi;
} // 0x803C0220

void* IPCGetBufferLo(void) {
    return IPCCurrentBufferLo;
} // 0x803C0230

void IPCSetBufferLo(void* newLo) {
    IPCCurrentBufferLo = newLo;
} // 0x803C0240
