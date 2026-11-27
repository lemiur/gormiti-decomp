// Reference: zeldaret/tp libs/revolution/src/wpad/WPADMem.c
// Reference: SHSM src/revolution/wpad/WPADMem.c
// Reference: yannicksuter/mscharged-decomp src/RVL_SDK/wpad/R4QK01/WPADMem.c (function names)
//
// Retail is the Dec 2009 SDK: the pending memory access of a channel (tp's global _wmb array) lives in the control
// block (WPADControlBlock::memBlock), and the unit carries the two functions below.
#include <revolution/wpad/__wpad.h>

// Marks the channel's pending memory access as free. Name from the mscharged R4QK01 reference.
// 0x80385810
void WPADiClearMemBlock(s32 chan) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];

    cb->memBlock.used = FALSE;
    cb->memBlock.buf = NULL;
    cb->memBlock.length = 0;
    cb->memBlock.address = 0;
    cb->memBlock.callback = NULL;
}

// Writes to a register of the extension controller or another I2C device, selected by `type` (a WPAD_EXT_REG_*
// value; this revision takes it as a parameter). Name from the mscharged R4QK01 reference. Callback reports a failed
// or refused queueing.
// 0x80385840
s32 WPADWriteExtReg(s32 chan, void* buf, u16 len, u8 type, u16 addr, WPADCallback callback) {
    WPADControlBlock* cb = __rvl_p_wpadcb[chan];
    BOOL enabled;
    BOOL setup;
    s32 status;

    enabled = OSDisableInterrupts();
    status = cb->status;
    setup = cb->handshakeFinished;
    OSRestoreInterrupts(enabled);

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!setup) {
            status = WPAD_ERR_BUSY;
        } else if (WPADiSendWriteData(&cb->stdCmdQueue, buf, len, WM_EXT_REG_ADDR_DYN(type, addr), callback)) {
            status = WPAD_ERR_OK;
        } else {
            status = WPAD_ERR_BUSY;
        }
    }

    if (status != WPAD_ERR_OK && callback != NULL) {
        callback(chan, status);
    }
    return status;
}
