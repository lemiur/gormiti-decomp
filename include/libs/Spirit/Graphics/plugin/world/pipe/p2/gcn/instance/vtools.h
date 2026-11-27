// Reference: SHSM include/rwsdk/world/vtools.h ("retail" in this file's comments is SHSM's retail build)
// Name: Gormiti link map (RPworld.a vtools)
#ifndef RWSDK_WORLD_VTOOLS_H
#define RWSDK_WORLD_VTOOLS_H

#include <libs/Spirit/Graphics/src/RwCore/plcore/batypes.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vbuffer.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vtxdesc.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Fills an instanced vertex buffer's attribute arrays from a geometry's vertex data (_rwGCNVertexBufferFill in Gormiti). */
extern void _rwGCNVertexBufferFill(rwVertexDescriptor* vtxDesc, RxGameCubeVertexBuffer* vtxBufHeader,
                        rwGCNVertexBufferData* vtxBufData, int cmpNrm, RwV3d* posOrigin);

#ifdef __cplusplus
}
#endif

#endif
