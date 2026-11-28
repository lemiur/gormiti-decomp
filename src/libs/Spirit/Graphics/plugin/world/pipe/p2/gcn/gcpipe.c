// Reference: SHSM src/rwsdk/world/gcpipe.c
// Unit name and boundary: Gormiti link map (RPworld.a gcpipe)
// Locals and names: Gormiti DWARF
/*
 * gcpipe.c: the GameCube instanced pipeline's resource entries and default render callback. A
 * vertex buffer's header sits right after its resource entry; before the entry is reused the
 * pipeline waits for the GX draw sync token of the last draw that read it.
 */
#include <math.h>
#include <revolution/gx/GXEnum.h>
#include <revolution/gx/GXManage.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamatrix.h>
#include <libs/Spirit/Graphics/src/driver/wii/dldevice.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlraster.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlrendst.h>
#include <libs/Spirit/Graphics/src/driver/wii/dltextur.h>
#include <libs/Spirit/Graphics/plugin/world/baworld.h>
#include <libs/Spirit/Graphics/plugin/world/basector.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/climaxplatform.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/ibuffer.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/vtxfmt.h>
#include <libs/Spirit/Graphics/plugin/world/climaxcommon.h>

RwInt32 _RwDlPreInstanceOptimize = 1;

/* Waits until the GX pipe has drawn from the resource entry's vertex buffer, asking for a draw sync if it hasn't one. */
void _rxGCResEntryWaitDone(RwResEntry* resEntry) {
    RxGameCubeVertexBuffer* vbHeader = (RxGameCubeVertexBuffer*)(resEntry + 1);

    if (vbHeader->token == _RwDlTokenCurrent) {
        GXSetDrawSync(_RwDlTokenCurrent);
        _RwDlTokenCurrent = (_RwDlTokenCurrent + 1) % rwDLTOKENMODULUS;
    }

    while (!_rwDlTokenQueryDone(vbHeader->token)) {
    }
} // 0x8031715C

/*
 * ==================== _rxGCDefaultRenderCallback ====================
 * Default render stage of the GameCube atomic and world sector all-in-one pipelines.
 */
void* _rxGCDefaultRenderCallback(void* object, RxGameCubePipeData* pipeData) {
    unsigned int numMeshes;
    RxGameCubeVertexBuffer* vbHeader;
    RxGameCubeVertexAttr* vAttr;
    RxGameCubeDisplayList* dList;
    RpMesh* mesh;
    RwMatrix* ltm;
    RpGameCubeVtxFmt* vtxFmt;
    void (*matFunc)(RwRGBAReal*, RwRGBA*, float);
    RwMatrix offsetMatrix;

    vbHeader = (RxGameCubeVertexBuffer*)(pipeData->resEntry + 1);
    vAttr = vbHeader->attr;
    dList = (RxGameCubeDisplayList*)(&vAttr[vbHeader->numAttrArrays]);
    vbHeader->token = _RwDlTokenCurrent;

    {
        RwObject* obj = (RwObject*)object;

        if (obj->type == rpATOMIC) {
            RpAtomic* atomic = (RpAtomic*)object;

            ltm = RwFrameGetLTM(RpAtomicGetFrame(atomic));
            vtxFmt = RpGeometryGetGameCubeVtxFmt(atomic->geometry);
        } else {
            RpWorldSector* sector = (RpWorldSector*)object;

            vtxFmt = *RWPLUGINOFFSET(RpGameCubeVtxFmt*, RWSRCGLOBAL(curWorld), _rpDlWorldVtxFmtOffset);
            if (vtxFmt != NULL && vtxFmt->pos != GX_F32) {
                float scale;
                float recipScale;
                RwV3d* inf;

                RwMatrixSetIdentity(&offsetMatrix);
                scale = (float)(1 << vtxFmt->posFrac);
                recipScale = 1.0f / scale;
                inf = &sector->tightBoundingBox.inf;
                offsetMatrix.pos.x = inf->x - fmod(inf->x, recipScale);
                offsetMatrix.pos.y = inf->y - fmod(inf->y, recipScale);
                offsetMatrix.pos.z = inf->z - fmod(inf->z, recipScale);
                ltm = &offsetMatrix;
            } else {
                ltm = NULL;
            }
        }
    }

    if (_Current_RwClimaxVertexProcCB) {
        RpGameCubeVtxFmt* Fmt = vtxFmt;

        if (!Fmt) {
            Fmt = _rpGameCubeVtxFmtGetDefault();
        }
        if (_Current_RwClimaxVertexProcCB(ltm, Fmt, vbHeader, pipeData->flags, 0)) {
            _rwDlVtxFmtSetup(vtxFmt, pipeData);
        }
    } else {
        _rwDlVtxFmtSetup(vtxFmt, pipeData);
    }

    if (pipeData->flags & rpGEOMETRYNORMALS) {
        _rwDlTransformSetup(ltm, 1);
    } else {
        _rwDlTransformSetup(ltm, 0);
    }

    matFunc = _rwDlObjectRenderSetup(pipeData->flags, pipeData->lightMask, pipeData->ambientLight,
                                     vbHeader->flags & 1, vbHeader, pipeData);

    numMeshes = pipeData->meshHeader->numMeshes;
    mesh = (RpMesh*)(pipeData->meshHeader + 1);

    if (pipeData->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        while (numMeshes--) {
            if (mesh->material->pad & RwClimaxMaterialMask) {
                RwTexture* texture = mesh->material->texture;

                _rwDlTextureSet(texture, 0);
                if (texture && texture->raster) {
                    RwGameCubeRasterExtension* rasExt = RASTEREXTFROMRASTER(texture->raster->parent);

                    _rwDlRenderStateSetZCompLoc((rasExt->flags & rwGAMECUBERASTERALPHA) ? 0 : 1);
                } else {
                    _rwDlRenderStateSetZCompLoc(1);
                }

                if (NULL != matFunc) {
                    RwRGBA color = mesh->material->color;

                    color.alpha = RpAtomicOverrideAlphaCurrent(color.alpha);
                    matFunc(&pipeData->ambientLightColor, &color, mesh->material->surfaceProps.ambient);
                }

                cxGXCallDisplayList(dList->displayList, dList->size);
            }
            dList++;
            mesh++;
        }
    } else {
        _rwDlRenderStateSetZCompLoc(1);
        while (numMeshes--) {
            if (mesh->material->pad & RwClimaxMaterialMask) {
                if (matFunc) {
                    RwRGBA color = mesh->material->color;

                    color.alpha = RpAtomicOverrideAlphaCurrent(color.alpha);
                    matFunc(&pipeData->ambientLightColor, &color, mesh->material->surfaceProps.ambient);
                }

                cxGXCallDisplayList(dList->displayList, dList->size);
            }
            dList++;
            mesh++;
        }
    }

    vbHeader->token = _RwDlTokenCurrent;
    return object;
} // 0x803171E4

/* Sets the instance stage callback of an all-in-one node. */
void _rxGameCubeAllInOneSetInstanceCallBack(RxPipelineNode* node, RxGameCubePipeCallback callback) {
    ((_rxGameCubeAllInOneNodeData*)node->privateData)->instanceCallback = callback;
} // 0x80317588

/* Sets the reinstance stage callback of an all-in-one node. */
void _rxGameCubeAllInOneSetReinstanceCallBack(RxPipelineNode* node, RxGameCubePipeCallback callback) {
    ((_rxGameCubeAllInOneNodeData*)node->privateData)->reinstanceCallback = callback;
} // 0x80317594

/* Sets the lighting stage callback of an all-in-one node. */
void _rxGameCubeAllInOneSetLightingCallBack(RxPipelineNode* node, RxGameCubePipeCallback callback) {
    ((_rxGameCubeAllInOneNodeData*)node->privateData)->lightingCallback = callback;
} // 0x803175A0

/* Sets the render stage callback of an all-in-one node. */
void RxGameCubeAllInOneSetRenderCallBack(RxPipelineNode* node, RxGameCubePipeCallback callback) {
    ((_rxGameCubeAllInOneNodeData*)node->privateData)->renderCallback = callback;
} // 0x803175AC

/* Sets whether the world sector instancer uses the optimized path. */
void RxGameCubePreInstanceSetOptimize(RwInt32 optimize) {
    _RwDlPreInstanceOptimize = optimize;
} // 0x803175B8

/* Returns whether the world sector instancer uses the optimized path. */
RwInt32 RxGameCubePreInstanceGetOptimize(void) {
    return _RwDlPreInstanceOptimize;
} // 0x803175C0
