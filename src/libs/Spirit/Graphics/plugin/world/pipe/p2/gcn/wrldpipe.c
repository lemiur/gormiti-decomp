// Reference: SHSM src/rwsdk/world/wrldpipe.c
// Unit name and boundary: Gormiti link map (RPworld.a wrldpipe)
// Locals and names: Gormiti DWARF
/*
 * wrldpipe.c: the GameCube half of the world plugin's start-up. It attaches the vertex format
 * and light plugins, and builds and destroys the platform pipelines the world sectors and the
 * atomics render through.
 */
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/bapipe.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/bapipew.h>
#include <libs/Spirit/Graphics/plugin/world/baworld.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/wrldpipe.h>

/* Attaches the GameCube vertex format and light plugins; 0 if either one fails. */
RwBool _rxWorldDevicePluginAttach(void) {
    if (!_rpDlVtxFmtPluginAttach()) {
        return FALSE;
    }

    if (!_rpDlLightPluginAttach()) {
        return FALSE;
    }

    return TRUE;
} // 0x80323F68

/* Creates the platform material pipelines; the GameCube has none. */
RwBool _rpCreatePlatformMaterialPipelines(void) {
    return TRUE;
} // 0x80323FA8

/* Destroys the platform material pipelines; the GameCube has none. */
void _rpDestroyPlatformMaterialPipelines(void) {
} // 0x80323FB0

/* Creates the world sector pipeline and makes it the default one. */
RwBool _rpCreatePlatformWorldSectorPipelines(void) {
    RxPipeline* pipe = _rpDlSectorPipelineCreate(2, 0, _rxGCSectorDefaultInstanceCallback, NULL,
                                                 _rxGCSectorDefaultLightingCallback, _rxGCDefaultRenderCallback);

    if (pipe != NULL) {
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = pipe;
        RpWorldSetDefaultSectorPipeline(pipe);
        return TRUE;
    }

    return FALSE;
} // 0x80323FB4

/* Drops the default world sector pipeline and destroys the platform one. */
void _rpDestroyPlatformWorldSectorPipelines(void) {
    RpWorldSetDefaultSectorPipeline(NULL);

    if (RXPIPELINEGLOBAL(platformWorldSectorPipeline) != NULL) {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformWorldSectorPipeline));
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = NULL;
    }
} // 0x80324020

/* Creates the atomic pipeline and makes it the default one. */
RwBool _rpCreatePlatformAtomicPipelines(void) {
    RxPipeline* pipe = _rpDlAtomicPipelineCreate(2, 0, _rxGCAtomicDefaultInstanceCallback,
                                                 _rxGCAtomicDefaultReinstanceCallback, _rxGCAtomicDefaultLightingCallback, _rxGCDefaultRenderCallback);

    if (pipe != NULL) {
        RXPIPELINEGLOBAL(platformAtomicPipeline) = pipe;
        RpAtomicSetDefaultPipeline(pipe);
        return TRUE;
    }

    return FALSE;
} // 0x80324074

/* Drops the default atomic pipeline and destroys the platform one. */
void _rpDestroyPlatformAtomicPipelines(void) {
    RpAtomicSetDefaultPipeline(NULL);

    if (RXPIPELINEGLOBAL(platformAtomicPipeline) != NULL) {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformAtomicPipeline));
        RXPIPELINEGLOBAL(platformAtomicPipeline) = NULL;
    }
} // 0x803240E4
