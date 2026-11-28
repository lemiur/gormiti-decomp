// Unit name and boundary: Gormiti link map (RpSkin2.a skingcng.obj)
// Locals and names: Gormiti DWARF (Final and Debug builds)
/*
 * skingcng.c: GameCube skinning pipeline creation, destruction, and atomic attachment.
 */
#include <libs/Spirit/Graphics/rwtypes.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/bapipe.h>
#include <libs/Spirit/Graphics/plugin/world/baclump.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.h>
#include <libs/Spirit/Graphics/include/wii/rpskin.h>

/* Creates the requested GameCube skinning pipelines. */
RwBool _rpSkinPipelinesCreate(unsigned int type) {
    RxPipeline** pipelines = _rpSkinGlobals.platform.pipelines;

    if (type & rpSKINTYPEGENERIC) {
        pipelines[rpSKINTYPEGENERIC] = _rpDlAtomicPipelineCreate(
            rwID_SKINPLUGIN, 1, _rpSkinInstanceCallback, _rpSkinAtomicReinstanceCallBack,
            _rxGCAtomicDefaultLightingCallback, _rpSkinRenderCallback);
    }

    return TRUE;
} // 0x8034E15C

/* Destroys the GameCube skinning pipelines. */
RwBool _rpSkinPipelinesDestroy(void) {
    RxPipeline** pipelines = _rpSkinGlobals.platform.pipelines;

    if (pipelines[rpSKINTYPEGENERIC] != NULL) {
        _rxPipelineDestroy(pipelines[rpSKINTYPEGENERIC]);
        pipelines[rpSKINTYPEGENERIC] = NULL;
    }

    return TRUE;
} // 0x8034E1C4

/* Attaches the GameCube skinning pipeline to an atomic and marks its geometry's skin type. */
RpAtomic* _rpSkinPipelinesAttach(RpAtomic* atomic) {
    RxPipeline* pipeline;
    RpSkin* skin;

    pipeline = _rpSkinGlobals.platform.pipelines[rpSKINTYPEGENERIC];
    atomic->pipeline = pipeline;
    skin = RpSkinGeometryGetSkin(atomic->geometry);
    skin->platformData.skinType = rpSKINTYPEGENERIC;

    return atomic;
} // 0x8034E20C
