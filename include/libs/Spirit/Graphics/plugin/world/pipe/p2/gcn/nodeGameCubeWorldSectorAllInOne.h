// Reference: SHSM include/rwsdk/world/nodeGameCubeWorldSectorAllInOne.h ("retail" in this file's comments is SHSM's retail build)
// Name: Gormiti link map (RPworld.a nodeGameCubeWorldSectorAllInOne, gcn/nodeGameCubeWorldSectorAllInOne.c)
#ifndef RWSDK_WORLD_NODEGAMECUBEWORLDSECTORALLINONE_H
#define RWSDK_WORLD_NODEGAMECUBEWORLDSECTORALLINONE_H

#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/p2core.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The world sector all-in-one node: instances, lights and renders a world sector in one step. */
extern RxNodeDefinition* RxNodeDefinitionGetGameCubeWorldSectorAllInOne(void);

#ifdef __cplusplus
}
#endif

#endif
