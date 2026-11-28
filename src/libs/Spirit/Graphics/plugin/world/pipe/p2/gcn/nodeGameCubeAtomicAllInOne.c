// Unit name and boundary: Gormiti link map (RPworld.a nodeGameCubeAtomicAllInOne.obj)
// Names, parameters and locals: Gormiti DWARF (nodeGameCubeAtomicAllInOne.c)
/*
 * nodeGameCubeAtomicAllInOne.c: the atomic pipeline of the GameCube. One node does what the whole
 * atomic pipeline needs: it instances a geometry's vertex data into a display list, updates
 * locked or morphing vertices, finds the lights that fall on the atomic and draws it, through four
 * stages the game may replace.
 */
#include <math.h>
#include <revolution/gx/GXGeometry.h>
#include <revolution/gx/GXManage.h>
#include <revolution/os/OSCache.h>
#include <libs/Spirit/Graphics/src/RwCore/baframe.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/p2core.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/p2define.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/baresour.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bavector.h>
#include <libs/Spirit/Graphics/plugin/world/baclump.h>
#include <libs/Spirit/Graphics/plugin/world/bageomet.h>
#include <libs/Spirit/Graphics/plugin/world/balight.h>
#include <libs/Spirit/Graphics/plugin/world/baworld.h>
#include <libs/Spirit/Graphics/plugin/world/baworobj.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gclights.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/vtxfmt.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/geominst.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/instancegeom.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vtxdesc.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/nodeGameCubeAtomicAllInOne.h>

static void _rxGCDefaultReinstance(RpGeometry* geometry, RxGameCubeVertexBuffer* vbHeader, void* nodeData);
static RwBool _rxGCAtomicAllInOneNode(RxPipelineNode* self, const RxPipelineNodeParam* params);
static RwBool _rxGCAtomicAllInOnePipelineInit(RxPipelineNode* node);

/*
 * The definition of the atomic all-in-one node. Inlined into _rpDlAtomicPipelineCreate; the map
 * lists the out-of-line copy UNUSED in this object, and the node definition it owns is in .data.
 */
RxNodeDefinition* RxNodeDefinitionGetGameCubeAtomicAllInOne(void) {
    static RxNodeDefinition nodeGameCubeAtomicAllInOneCSL = {
        "GameCubeAtomicAllInOne.csl",
        {
            _rxGCAtomicAllInOneNode,
            NULL,
            NULL,
            _rxGCAtomicAllInOnePipelineInit,
            NULL,
            NULL,
            NULL,
        },
        {
            0,
            NULL,
            NULL,
            0,
            NULL,
        },
        sizeof(_rxGameCubeAllInOneNodeData),
        rxNODEDEFCONST,
        0,
    };

    return &nodeGameCubeAtomicAllInOneCSL;
} // no copy in retail (dead-stripped or inlined)

/*
 * Builds an atomic pipeline of one all-in-one node and sets its four stages. The pipeline's
 * plugin id and data are the id and type of the pipeline the caller makes.
 */
RxPipeline* _rpDlAtomicPipelineCreate(unsigned int id, unsigned int type, RxGameCubePipeCallback instance,
                                      RxGameCubePipeCallback reinstance, RxGameCubePipeCallback lighting,
                                      RxGameCubePipeCallback render) {
    RxPipeline* pipe;
    RxPipeline* lpipe;
    RxNodeDefinition* nodeDfn;
    RxPipelineNode* node;

    pipe = RxPipelineCreate();
    pipe->pluginId = id;
    pipe->pluginData = type;

    nodeDfn = RxNodeDefinitionGetGameCubeAtomicAllInOne();

    lpipe = RxPipelineLock(pipe);
    lpipe = RxLockedPipeAddFragment(lpipe, NULL, nodeDfn, NULL);
    RxLockedPipeUnlock(lpipe);

    node = RxPipelineFindNodeByName(pipe, nodeDfn->name, NULL, NULL);
    _rxGameCubeAllInOneSetInstanceCallBack(node, instance);
    _rxGameCubeAllInOneSetReinstanceCallBack(node, reinstance);
    _rxGameCubeAllInOneSetLightingCallBack(node, lighting);
    RxGameCubeAllInOneSetRenderCallBack(node, render);

    return pipe;
} // 0x80320AA0

/*
 * The atomic's default lighting stage: asks for the world's own lights when the geometry and
 * world are lit, adds up the lights in the atomic's sectors that reach its bounding sphere, and
 * clamps the ambient light to white.
 */
void* _rxGCAtomicDefaultLightingCallback(void* object, RxGameCubePipeData* pipeData) {
    RpAtomic* atomic = (RpAtomic*)object;
    int flags = atomic->geometry->flags;

    pipeData->lightMask = 0;
    pipeData->ambientLightColor.red = 0.0f;
    pipeData->ambientLightColor.green = 0.0f;
    pipeData->ambientLightColor.blue = 0.0f;
    pipeData->ambientLightColor.alpha = 1.0f;
    pipeData->ambientLight = 0;
    pipeData->numActiveLights = 0;
    pipeData->numConsideredLights = 0;

    if ((flags & rpGEOMETRYLIGHT) && (RWSRCGLOBAL(curWorld) != NULL)) {
        RwLLLink* cur;
        RwLLLink* end;

        _rwGCLightsGlobalEnable((RpLightFlag)atomic->pad, pipeData);

        RWSRCGLOBAL(lightFrame)++;

        end = rwLinkListGetTerminator(&atomic->llWorldSectorsInAtomic);
        cur = rwLinkListGetFirstLLLink(&atomic->llWorldSectorsInAtomic);

        _rwGCLightsListInit();

        while (cur != end) {
            RpTie* tpTie = rwLLLinkGetData(cur, RpTie, lWorldSectorInAtomic);
            RwLLLink* curLight = rwLinkListGetFirstLLLink(&tpTie->worldSector->lightsInWorldSector);
            RwLLLink* endLight = rwLinkListGetTerminator(&tpTie->worldSector->lightsInWorldSector);

            while (curLight != endLight) {
                RpLightTie* lightTie = rwLLLinkGetData(curLight, RpLightTie, lightInWorldSector);
                RpLight* theLight = lightTie->light;

                if (theLight != NULL && theLight->lightFrame != RWSRCGLOBAL(lightFrame) &&
                    (RpLightGetFlags(theLight) & (atomic->pad & 0xFF))) {
                    RwMatrix* matrixLight;
                    RwV3d* pos;
                    const RwSphere* sphere;
                    RwV3d distanceVector;
                    float distanceSquare;
                    float distanceCollision;

                    theLight->lightFrame = RWSRCGLOBAL(lightFrame);
                    matrixLight = RwFrameGetLTM(RpLightGetFrame(theLight));
                    pos = RwMatrixGetPos(matrixLight);
                    sphere = RpAtomicGetWorldBoundingSphere(atomic);

                    RwV3dSubMacro(&distanceVector, &sphere->center, pos);
                    distanceSquare = RwV3dDotProductMacro(&distanceVector, &distanceVector);
                    distanceCollision = sphere->radius + theLight->radius;

                    if (distanceSquare < distanceCollision * distanceCollision) {
                        float inten = rwGCLIGHTINTENSITYSHARE *
                                      (lightTie->light->color.red + lightTie->light->color.green +
                                       lightTie->light->color.blue);
                        float distance = (float)sqrt(distanceSquare);

                        inten *= 1.0f - (distance / distanceCollision);
                        _rwGCLightsLocalQueue(lightTie->light, inten);
                    }
                }

                curLight = rwLLLinkGetNext(curLight);
            }

            cur = rwLLLinkGetNext(cur);
        }

        _rwGCLightsListFlush(pipeData);
    }

    if (pipeData->ambientLight) {
        if (pipeData->ambientLightColor.red > 1.0f) {
            pipeData->ambientLightColor.red = 1.0f;
        }

        if (pipeData->ambientLightColor.green > 1.0f) {
            pipeData->ambientLightColor.green = 1.0f;
        }

        if (pipeData->ambientLightColor.blue > 1.0f) {
            pipeData->ambientLightColor.blue = 1.0f;
        }
    }

    return object;
} // 0x80320B54

/*
 * Reinstances the locked vertex attribute streams of a geometry into its vertex buffer, flushing
 * each updated attribute array and invalidating the vertex cache.
 */
static void _rxGCDefaultReinstance(RpGeometry* geometry, RxGameCubeVertexBuffer* vbHeader, void* nodeData) {
    unsigned int numVerts;
    unsigned int size;
    unsigned int geomFlags;
    unsigned int count;
    unsigned short lockedFlags;
    RpGameCubeVtxFmt* vtxFmt;

    (void)nodeData;
    count = 0;
    lockedFlags = geometry->lockedSinceLastInst;
    geomFlags = geometry->flags | rpGEOMETRYPOSITIONS;
    numVerts = geometry->numVertices;
    vtxFmt = RpGeometryGetGameCubeVtxFmt(geometry);
    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    if (geomFlags & rpGEOMETRYPOSITIONS) {
        if (lockedFlags & rpGEOMETRYLOCKVERTICES) {
            size = _rwGCNVtxFmtInstPos3D(vbHeader->attr[count].array, geometry->morphTarget->verts, vtxFmt->pos,
                                         (float)(1 << vtxFmt->posFrac), geometry->numVertices,
                                         vbHeader->attr[count].stride, NULL);
            DCFlushRange(vbHeader->attr[count].array, size);
        }
        count++;
    }

    if (geomFlags & rpGEOMETRYNORMALS) {
        if (lockedFlags & rpGEOMETRYLOCKNORMALS) {
            size = _rwGCNVtxFmtInstNrm(vbHeader->attr[count].array, geometry->morphTarget->normals, vtxFmt->norm,
                                       geometry->numVertices, vbHeader->attr[count].stride);
            DCFlushRange(vbHeader->attr[count].array, size);
        }
        count++;
    }

    if (geomFlags & rpGEOMETRYPRELIT) {
        if (lockedFlags & rpGEOMETRYLOCKPRELIGHT) {
            if (RpGeometryGetGameCubeVtxFmt(geometry) == NULL) {
                unsigned int i;

                vbHeader->flags &= ~1;
                for (i = 0; i < numVerts; i++) {
                    if (geometry->preLitLum[i].alpha < 255) {
                        vbHeader->flags |= 1;
                        break;
                    }
                }
            } else if (vtxFmt->preLight > rwGCNCT_RGBX8) {
                vbHeader->flags |= 1;
            } else {
                vbHeader->flags &= ~1;
            }

            size = _rwGCNVtxFmtInstClr(vbHeader->attr[count].array, geometry->preLitLum, vtxFmt->preLight,
                                       geometry->numVertices, vbHeader->attr[count].stride);
            DCFlushRange(vbHeader->attr[count].array, size);
        }
        count++;
    }

    if (geomFlags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        int i;

        for (i = 0; i < geometry->numTexCoordSets; i++) {
            if ((rpGEOMETRYLOCKTEXCOORDS1 << i) & lockedFlags) {
                size = _rwGCNVtxFmtInstTex(vbHeader->attr[count].array, geometry->texCoords[i], vtxFmt->texCoord[i],
                                           (float)(1 << vtxFmt->texCoordFrac[i]), geometry->numVertices,
                                           vbHeader->attr[count].stride);
                DCFlushRange(vbHeader->attr[count].array, size);
            }
            count++;
        }
    }

    GXInvalidateVtxCache();
} // 0x80320DA0

/*
 * The atomic's default reinstance stage: reinstates locked geometry streams and updates morph
 * target interpolation when needed, waiting on the GX draw sync token before touching the buffer.
 */
void* _rxGCAtomicDefaultReinstanceCallback(void* object, RxGameCubePipeData* pipeData) {
    RpAtomic* atomic = (RpAtomic*)object;
    RpGeometry* geometry = atomic->geometry;
    RxGameCubeVertexBuffer* vbHeader = (RxGameCubeVertexBuffer*)(pipeData->resEntry + 1);

    if (geometry->lockedSinceLastInst != 0) {
        if (vbHeader->token == _RwDlTokenCurrent) {
            GXSetDrawSync(_RwDlTokenCurrent);
            _RwDlTokenCurrent = (_RwDlTokenCurrent + 1) % rwDLTOKENMODULUS;
        }
        while (!_rwDlTokenQueryDone(vbHeader->token)) {
        }

        _rxGCDefaultReinstance(geometry, vbHeader, pipeData->nodeData);
        geometry->lockedSinceLastInst = 0;
    }

    if (geometry->numMorphTargets != 1 && (atomic->interpolator.flags & rpINTERPOLATORDIRTYINSTANCE)) {
        if (vbHeader->token == _RwDlTokenCurrent) {
            GXSetDrawSync(_RwDlTokenCurrent);
            _RwDlTokenCurrent = (_RwDlTokenCurrent + 1) % rwDLTOKENMODULUS;
        }
        while (!_rwDlTokenQueryDone(vbHeader->token)) {
        }

        _rxGCInstanceMorphUpdate(geometry, vbHeader, &atomic->interpolator);
        atomic->interpolator.flags &= ~rpINTERPOLATORDIRTYINSTANCE;
    }

    return object;
} // 0x80321018

/* The atomic's default instance stage: builds the display list of the atomic's geometry data. */
void* _rxGCAtomicDefaultInstanceCallback(void* object, RxGameCubePipeData* pipeData) {
    void* owner;
    RpAtomic* atomic = (RpAtomic*)object;
    RpGeometry* geometry = atomic->geometry;
    RwResEntry** resEntryOwner;

    if (geometry->numMorphTargets != 1) {
        owner = atomic;
        resEntryOwner = &atomic->repEntry;
    } else {
        owner = geometry;
        resEntryOwner = &geometry->repEntry;
    }

    if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        if (_RwDlPreInstanceOptimize == 1) {
            pipeData->resEntry = _rwDlGeometryInstanceOptimized(geometry, owner, resEntryOwner);
        } else {
            pipeData->resEntry = _rwDlGeometryInstanceFast(geometry, owner, resEntryOwner);
        }
    } else {
        pipeData->resEntry = _rwDlGeometryInstanceFast(geometry, owner, resEntryOwner);
    }

    geometry->lockedSinceLastInst = 0;

    return object;
} // 0x80321184

/*
 * The node's body: takes the atomic's or geometry's display list if it has a current one (and
 * drops it if the meshes were rebuilt since), otherwise has the instance stage make it, then runs
 * the reinstance, lighting and render stages. Any stage that does not hand back the atomic fails
 * the node.
 */
static RwBool _rxGCAtomicAllInOneNode(RxPipelineNode* self, const RxPipelineNodeParam* params) {
    RpAtomic* atomic;
    RpGeometry* geometry;
    RxGameCubeVertexBuffer* vbHeader;
    RpMeshHeader* meshHeader;
    unsigned int numMeshes;
    unsigned int numVerts;
    RxGameCubePipeData pipeData;
    _rxGameCubeAllInOneNodeData* nodeData;

    atomic = (RpAtomic*)params->dataParam;
    geometry = atomic->geometry;
    nodeData = (_rxGameCubeAllInOneNodeData*)self->privateData;
    pipeData.nodeData = nodeData;

    if (!(geometry->flags & rpGEOMETRYNATIVE)) {
        numVerts = geometry->numVertices;
        if (numVerts == 0) {
            return TRUE;
        }

        meshHeader = geometry->mesh;
        numMeshes = meshHeader->numMeshes;
        if (numMeshes == 0) {
            return TRUE;
        }

        if (geometry->numMorphTargets != 1) {
            pipeData.resEntry = atomic->repEntry;
        } else {
            pipeData.resEntry = geometry->repEntry;
        }
        pipeData.meshHeader = geometry->mesh;
        pipeData.flags = geometry->flags;

        if (pipeData.resEntry != NULL) {
            vbHeader = (RxGameCubeVertexBuffer*)(pipeData.resEntry + 1);
            if (vbHeader->serialNumber != meshHeader->serialNum) {
                RwResourcesFreeResEntry(pipeData.resEntry);
                pipeData.resEntry = NULL;
            }
        }

        if (pipeData.resEntry != NULL) {
            if (nodeData->reinstanceCallback != NULL) {
                if (nodeData->reinstanceCallback(atomic, &pipeData) != atomic) {
                    return FALSE;
                }
            }
            RwResourcesUseResEntry(pipeData.resEntry);
        } else {
            if (nodeData->instanceCallback != NULL) {
                if (nodeData->instanceCallback(atomic, &pipeData) != atomic) {
                    return FALSE;
                }
            }
            if (nodeData->reinstanceCallback != NULL) {
                if (nodeData->reinstanceCallback(atomic, &pipeData) != atomic) {
                    return FALSE;
                }
            }
        }
    } else {
        pipeData.resEntry = geometry->repEntry;
        pipeData.meshHeader = geometry->mesh;
        pipeData.flags = geometry->flags;

        if (nodeData->reinstanceCallback != NULL) {
            if (nodeData->reinstanceCallback(atomic, &pipeData) != atomic) {
                return FALSE;
            }
        }
    }

    if (nodeData->lightingCallback != NULL) {
        if (nodeData->lightingCallback(atomic, &pipeData) != atomic) {
            return FALSE;
        }
    }

    if (nodeData->renderCallback != NULL) {
        if (nodeData->renderCallback(atomic, &pipeData) != atomic) {
            return FALSE;
        }
    }

    return TRUE;
} // 0x80321234

/* Gives a new node of this kind the atomic pipeline's default stages. */
static RwBool _rxGCAtomicAllInOnePipelineInit(RxPipelineNode* node) {
    _rxGameCubeAllInOneNodeData* nodeData = (_rxGameCubeAllInOneNodeData*)node->privateData;

    nodeData->instanceCallback = _rxGCAtomicDefaultInstanceCallback;
    nodeData->reinstanceCallback = _rxGCAtomicDefaultReinstanceCallback;
    nodeData->lightingCallback = _rxGCAtomicDefaultLightingCallback;
    nodeData->renderCallback = _rxGCDefaultRenderCallback;

    return TRUE;
} // 0x803214BC
