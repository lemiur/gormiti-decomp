// Reference: SHSM src/revolution/os/OSIpc.c
// Reference: zeldaret/tp libs/revolution/src/os/OSIpc.c
#include <revolution/os.h>

/* Low-memory block where the boot code publishes the IPC buffer bounds. */
#define OS_IPC_BUFFER_LO_ADDR 0x3130
#define OS_IPC_BUFFER_HI_ADDR 0x3134

/* Bounds of the MEM2 area reserved for IPC with Starlet, read from low memory by __OSInitIPCBuffer. */
static void* IpcBufferHi;
static void* IpcBufferLo = (void*)0xFFFFFFFF;

/*
 * __OSGetIPCBufferHi
 *
 * Returns the end of the IPC buffer area.
 */
// 0x8039E3D0
void* __OSGetIPCBufferHi(void) {
    return IpcBufferHi;
}

/*
 * __OSGetIPCBufferLo
 *
 * Returns the start of the IPC buffer area (0xFFFFFFFF until initialised).
 */
// 0x8039E3E0
void* __OSGetIPCBufferLo(void) {
    return IpcBufferLo;
}

/*
 * __OSInitIPCBuffer
 *
 * Reads the IPC buffer bounds the boot code left in low memory.
 */
// 0x8039E3F0
void __OSInitIPCBuffer(void) {
    IpcBufferLo = (void*)*(u32*)OSPhysicalToCached(OS_IPC_BUFFER_LO_ADDR);
    IpcBufferHi = (void*)*(u32*)OSPhysicalToCached(OS_IPC_BUFFER_HI_ADDR);
}
