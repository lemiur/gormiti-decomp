// Reference: SHSM src/revolution/ax/AX.c
// Reference: doldecomp/ogws src/revolution/AX/AX.c (the init guard and AXQuit follow the later SDK, as in retail)
#include <revolution/ax.h>
#include <revolution/ax/__ax.h>
#include <revolution/os.h>

const char* __AXVersion = "<< RVL_SDK - AX \trelease build: Dec 11 2009 15:55:44 (0x4302_145) >>";

static BOOL __init = FALSE;

/*
 * AXInit
 *
 * Starts the AX library in the default output mode.
 */
// 0x803AEF40
void AXInit(void) {
    AXInitEx(0);
}

/*
 * AXInitEx
 *
 * Starts the AX library once: registers the version, then initialises the voice allocator, the voice and
 * sub-parameter blocks, the aux buses, the command list and the output.
 */
void AXInitEx(u32 mode) {
    if (!__init) {
        OSRegisterVersion(__AXVersion);

        __AXAllocInit();
        __AXVPBInit();
        __AXSPBInit();
        __AXAuxInit();
        __AXClInit();
        __AXOutInit(mode);

        __init = TRUE;
    }
} // no copy in retail

/*
 * AXInitSpecifyMem
 *
 * AXInit over a caller-supplied voice buffer (see __AXVPBInitSpecifyMem) instead of the library's own.
 */
// 0x803AEFA0
void AXInitSpecifyMem(u32 num_voices, void* mem) {
    if (!__init) {
        OSRegisterVersion(__AXVersion);

        __AXAllocInit();
        __AXVPBInitSpecifyMem(num_voices, mem);
        __AXSPBInit();
        __AXAuxInit();
        __AXClInit();
        __AXOutInit(0);

        __init = TRUE;
    }
}

/*
 * AXQuit
 *
 * Shuts the AX library down, in the reverse of the initialisation order.
 */
// 0x803AF020
void AXQuit(void) {
    if (__init) {
        __AXOutQuit();
        __AXAllocQuit();
        __AXVPBQuit();
        __AXSPBQuit();
        __AXAuxQuit();
        __AXClQuit();

        __init = FALSE;
    }
}

/*
 * AXIsInit
 *
 * Returns whether the AX library is running.
 */
// 0x803AF070
BOOL AXIsInit(void) {
    return __init;
}
