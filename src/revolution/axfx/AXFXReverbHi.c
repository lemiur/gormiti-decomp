// Reference: SHSM src/revolution/axfx/AXFXReverbHi.c
// Reference: doldecomp/ogws src/revolution/AXFX/AXFXReverbHi.c, zeldaret/tp libs/revolution/src/axfx/AXFXReverbHi.c
#include <revolution/axfx.h>

static void __ParamConvert(AXFX_REVERBHI* fx);

/*
 * AXFXReverbHiGetMemSize
 *
 * Bytes of delay line memory Init will allocate for these parameters. The game never calls it: the Final map
 * lists it UNUSED in AXFXReverbHi.o (0xC bytes), so it has no retail copy.
 */
u32 AXFXReverbHiGetMemSize(AXFX_REVERBHI* fx) {
    fx->exp.preDelayTimeMax = fx->preDelay;
    return AXFXReverbHiExpGetMemSize(&fx->exp);
} // no copy in retail (dead-stripped)

/*
 * AXFXReverbHiInit
 *
 * Derives the expert reverb's parameters from the simple ones and starts it.
 */
// 0x803B29F0
BOOL AXFXReverbHiInit(AXFX_REVERBHI* fx) {
    __ParamConvert(fx);
    return AXFXReverbHiExpInit(&fx->exp);
}

// 0x803B2A60
BOOL AXFXReverbHiShutdown(AXFX_REVERBHI* fx) {
    AXFXReverbHiExpShutdown(&fx->exp);
    return TRUE;
}

/*
 * AXFXReverbHiSettings
 *
 * Applies changed parameters to a running reverb. The Final map lists it UNUSED in AXFXReverbHi.o (0x64
 * bytes), so it has no retail copy.
 */
BOOL AXFXReverbHiSettings(AXFX_REVERBHI* fx) {
    __ParamConvert(fx);
    return AXFXReverbHiExpSettings(&fx->exp);
} // no copy in retail (dead-stripped)

// 0x803B2A90
void AXFXReverbHiCallback(void* chans, void* context) {
    AXFXReverbHiExpCallback((AXFX_BUFFERUPDATE*)chans, (AXFX_REVERBHI_EXP*)context);
}

static void __ParamConvert(AXFX_REVERBHI* fx) {
    fx->exp.earlyMode = 5;
    fx->exp.preDelayTimeMax = fx->preDelay;
    fx->exp.preDelayTime = fx->preDelay;
    fx->exp.fusedMode = 0;
    fx->exp.fusedTime = fx->time;
    fx->exp.coloration = fx->coloration;
    fx->exp.damping = fx->damping;
    fx->exp.crosstalk = fx->crosstalk;
    fx->exp.earlyGain = 0.0f;
    fx->exp.fusedGain = 1.0f;
    fx->exp.busIn = NULL;
    fx->exp.busOut = NULL;
    fx->exp.outGain = fx->mix;
    fx->exp.sendGain = 0.0f;
}
