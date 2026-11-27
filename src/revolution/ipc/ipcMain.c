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
// 0x803C0160
void IPCInit(void) {
    if (!Initialized) {
        IPCBufferHi = __OSGetIPCBufferHi();
        IPCBufferLo = __OSGetIPCBufferLo();
        IPCCurrentBufferHi = IPCBufferHi;
        IPCCurrentBufferLo = IPCBufferLo;
        Initialized = TRUE;
    }
}

/*
 * IPCReInit
 *
 * Unconditionally resets the IPC buffer to its full OS bounds.
 */
// 0x803C01B0
void IPCReInit(void) {
    Initialized = FALSE;
    IPCBufferHi = __OSGetIPCBufferHi();
    IPCBufferLo = __OSGetIPCBufferLo();
    IPCCurrentBufferHi = IPCBufferHi;
    IPCCurrentBufferLo = IPCBufferLo;
    Initialized = TRUE;
}

// 0x803C0200
u32 IPCReadReg(u32 regIdx) {
    return __IPCRegs[regIdx];
}

// 0x803C0210
void IPCWriteReg(u32 regIdx, u32 data) {
    __IPCRegs[regIdx] = data;
}

// 0x803C0220
void* IPCGetBufferHi(void) {
    return IPCCurrentBufferHi;
}

// 0x803C0230
void* IPCGetBufferLo(void) {
    return IPCCurrentBufferLo;
}

// 0x803C0240
void IPCSetBufferLo(void* newLo) {
    IPCCurrentBufferLo = newLo;
}
