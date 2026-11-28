// Reference: SHSM src/rwsdk/src/pipe/p2/p2renderstate.c
// Unit name and boundary: Gormiti link map (RwCore.a p2renderstate.obj)
// Function and struct layouts: Gormiti DWARF (p2renderstate.c).
/*
 * p2renderstate.c: default render state vector initialisation.
 */
#include <libs/Spirit/Graphics/rwtypes.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/batextur.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bacolor.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badebug.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/baerr.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/bapipe.h>

/*
 * RxRenderStateVectorSetDefaultRenderStateVector (Gormiti DWARF): resets or initialises a render
 * state vector to its default state.
 */
RxRenderStateVector* RxRenderStateVectorSetDefaultRenderStateVector(RxRenderStateVector* rsvp) {
    if (rsvp) {
        if (RWSRCGLOBAL(engineStatus) == rwENGINESTATUSSTARTED) {
            *rsvp = RXPIPELINEGLOBAL(defaultRenderState);
        } else if (rsvp != &RXPIPELINEGLOBAL(defaultRenderState)) {
            RWERROR((E_RW_PLUGINNOTINIT));
            return (RxRenderStateVector*)NULL;
        } else {
            const RwRGBA OpaqueWhite = {0xFF, 0xFF, 0xFF, 0xFF};

            rsvp->Flags = rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE |
                          rxRENDERSTATEFLAG_ZTESTENABLE |
                          rxRENDERSTATEFLAG_ZWRITEENABLE;
            rsvp->ShadeMode = rwSHADEMODEGOURAUD;
            rsvp->SrcBlend = rwBLENDSRCALPHA;
            rsvp->DestBlend = rwBLENDINVSRCALPHA;
            rsvp->TextureRaster = (RwRaster*)NULL;
            rsvp->AddressModeU = rwTEXTUREADDRESSWRAP;
            rsvp->AddressModeV = rwTEXTUREADDRESSWRAP;
            rsvp->FilterMode = rwFILTERLINEAR;
            rsvp->BorderColor = OpaqueWhite;
            rsvp->FogType = rwFOGTYPENAFOGTYPE;
            rsvp->FogColor = OpaqueWhite;
        }
        return rsvp;
    }

    RWERROR((E_RW_NULLP));
    return (RxRenderStateVector*)NULL;
} // 0x803447F8
