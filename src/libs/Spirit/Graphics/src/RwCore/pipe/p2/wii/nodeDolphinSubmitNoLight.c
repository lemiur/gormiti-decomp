// Unit name and boundary: Gormiti link map (RwCore.a nodeDolphinSubmitNoLight)
// Names, parameters and locals: Gormiti DWARF (nodeDolphinSubmitNoLight.c)
/*
 * nodeDolphinSubmitNoLight.c: the platform's immediate-mode pipeline nodes. The transform node
 * caches the active immediate-mode vertex pool, and the render node configures GX for unlit
 * object-space vertices and submits indexed or non-indexed primitives directly to the FIFO.
 */
#include <revolution/gx.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/baim3d.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/p2core.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/wii/nodeDolphinSubmitNoLight.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badebug.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/baerr.h>
#include <libs/Spirit/Graphics/src/driver/wii/dldevice.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlrendst.h>

/* Maps RwPrimitiveType values to GXPrimitive equivalents. */
static GXPrimitive _rwDlPrimConvTbl[] = {
    (GXPrimitive)0,
    GX_LINES,
    GX_LINESTRIP,
    GX_TRIANGLES,
    GX_TRIANGLESTRIP,
    GX_TRIANGLEFAN,
    GX_POINTS,
};

/* Active immediate-mode pool cached by the transform instance node for submission. */
static rwIm3DPool* _rwDlImmPool;

static RwBool _rwDlImmInstanceNode(RxPipelineNode* self, const RxPipelineNodeParam* params);
static RwBool DlSubmitNode(RxPipelineNode* self, const RxPipelineNodeParam* params);

/*
 * Transform-pipeline node body: stores the current immediate-mode pool from the pipeline
 * parameter so the downstream submit node can read its vertices.
 */
static RwBool _rwDlImmInstanceNode(RxPipelineNode* self, const RxPipelineNodeParam* params) {
    (void)self;
    _rwDlImmPool = (rwIm3DPool*)params->dataParam;
    return TRUE;
} // 0x803404B0

/* Returns the node definition for the GameCube immediate-mode instance node. */
RxNodeDefinition* RxNodeDefinitionGetGameCubeImmInstance(void) {
    static RxNodeDefinition nodeImmInstanceCSL = {
        "ImmInstance.csl",
        {
            _rwDlImmInstanceNode,
            NULL,
            NULL,
            NULL,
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
        0,
        rxNODEDEFCONST,
        0,
    };

    return &nodeImmInstanceCSL;
} // 0x803404C0

/*
 * Configures the GX transform, color channels, TEV stage 0, and vertex descriptor/attribute
 * formats for submitting unlit immediate-mode primitives, then flushes the write-gather pipe.
 */
static void _rw3DRenderPrimitiveInit(_rwIm3DPoolStash* stash) {
    _rwDlTransformSetup(stash->ltm, FALSE);

    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetNumTevStages(1);

    if (stash->flags & rwIM3D_VERTEXUV) {
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        _rwDlTextureRasterFlush();
    } else {
        GXSetNumTexGens(0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    }

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);

    if (stash->flags & rwIM3D_VERTEXUV) {
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    }

    GXFlush();
    GXWGFifo.u32 = 0;
    GXWGFifo.u32 = 0;
    GXWGFifo.u32 = 0;
    GXWGFifo.u32 = 0;
} // 0x803404CC

/*
 * Submits all primitives from the cached immediate-mode pool to GX, handling both indexed and
 * non-indexed triangle lists, strips, fans, line lists, and polylines.
 */
static RwBool DlSubmitNode(RxPipelineNode* self, const RxPipelineNodeParam* params) {
    RxObjSpace3DVertex* verts;
    _rwIm3DPoolStash* stash;

    (void)self;
    (void)params;

    stash = &_rwDlImmPool->stash;
    verts = (RxObjSpace3DVertex*)_rwDlImmPool->elements;

    if (stash->indices) {
        RwUInt16* indices = stash->indices;

        _rw3DRenderPrimitiveInit(stash);
        GXBegin(_rwDlPrimConvTbl[stash->primType], GX_VTXFMT0, (RwUInt16)stash->numIndices);

        switch (stash->primType) {
        case rwPRIMTYPEPOLYLINE:
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN: {
            RwUInt16 numVertices = (RwUInt16)stash->numIndices;

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numVertices--) {
                    RxObjSpace3DVertex* vert = &verts[*indices++];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    GXTexCoord2f32(vert->u, vert->v);
                }
            } else {
                while (numVertices--) {
                    RxObjSpace3DVertex* vert = &verts[*indices++];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                }
            }
            break;
        }
        case rwPRIMTYPETRILIST: {
            RwUInt16 numTriangles = (RwUInt16)(stash->numIndices / 3);

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numTriangles--) {
                    RxObjSpace3DVertex* vert;

                    vert = &verts[indices[0]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    GXTexCoord2f32(vert->u, vert->v);

                    vert = &verts[indices[1]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    GXTexCoord2f32(vert->u, vert->v);

                    vert = &verts[indices[2]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    GXTexCoord2f32(vert->u, vert->v);
                    indices += 3;
                }
            } else {
                while (numTriangles--) {
                    RxObjSpace3DVertex* vert;

                    vert = &verts[indices[0]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);

                    vert = &verts[indices[1]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);

                    vert = &verts[indices[2]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    indices += 3;
                }
            }
            break;
        }
        case rwPRIMTYPELINELIST: {
            RwUInt16 numLines = (RwUInt16)(stash->numIndices / 2);

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numLines--) {
                    RxObjSpace3DVertex* vert;

                    vert = &verts[indices[0]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    GXTexCoord2f32(vert->u, vert->v);

                    vert = &verts[indices[1]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    GXTexCoord2f32(vert->u, vert->v);
                    indices += 2;
                }
            } else {
                while (numLines--) {
                    RxObjSpace3DVertex* vert;

                    vert = &verts[indices[0]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);

                    vert = &verts[indices[1]];
                    GXPosition3f32(vert->x, vert->y, vert->z);
                    GXColor4u8(vert->r, vert->g, vert->b, vert->a);
                    indices += 2;
                }
            }
            break;
        }
        default:
            RWERROR((E_RX_INVALIDPRIMTYPE));
            break;
        }
    } else {
        _rw3DRenderPrimitiveInit(stash);
        GXBegin(_rwDlPrimConvTbl[stash->primType], GX_VTXFMT0, _rwDlImmPool->numElements);

        switch (stash->primType) {
        case rwPRIMTYPEPOLYLINE:
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN: {
            RwUInt16 numVertices = _rwDlImmPool->numElements;

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numVertices--) {
                    GXPosition3f32(verts->x, verts->y, verts->z);
                    GXColor4u8(verts->r, verts->g, verts->b, verts->a);
                    GXTexCoord2f32(verts->u, verts->v);
                    verts++;
                }
            } else {
                while (numVertices--) {
                    GXPosition3f32(verts->x, verts->y, verts->z);
                    GXColor4u8(verts->r, verts->g, verts->b, verts->a);
                    verts++;
                }
            }
            break;
        }
        case rwPRIMTYPETRILIST: {
            RwUInt16 numTriangles = (RwUInt16)(_rwDlImmPool->numElements / 3);

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numTriangles--) {
                    GXPosition3f32(verts[0].x, verts[0].y, verts[0].z);
                    GXColor4u8(verts[0].r, verts[0].g, verts[0].b, verts[0].a);
                    GXTexCoord2f32(verts[0].u, verts[0].v);

                    GXPosition3f32(verts[1].x, verts[1].y, verts[1].z);
                    GXColor4u8(verts[1].r, verts[1].g, verts[1].b, verts[1].a);
                    GXTexCoord2f32(verts[1].u, verts[1].v);

                    GXPosition3f32(verts[2].x, verts[2].y, verts[2].z);
                    GXColor4u8(verts[2].r, verts[2].g, verts[2].b, verts[2].a);
                    GXTexCoord2f32(verts[2].u, verts[2].v);
                    verts += 3;
                }
            } else {
                while (numTriangles--) {
                    GXPosition3f32(verts[0].x, verts[0].y, verts[0].z);
                    GXColor4u8(verts[0].r, verts[0].g, verts[0].b, verts[0].a);

                    GXPosition3f32(verts[1].x, verts[1].y, verts[1].z);
                    GXColor4u8(verts[1].r, verts[1].g, verts[1].b, verts[1].a);

                    GXPosition3f32(verts[2].x, verts[2].y, verts[2].z);
                    GXColor4u8(verts[2].r, verts[2].g, verts[2].b, verts[2].a);
                    verts += 3;
                }
            }
            break;
        }
        case rwPRIMTYPELINELIST: {
            RwUInt16 numLines = (RwUInt16)(_rwDlImmPool->numElements >> 1);

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numLines--) {
                    GXPosition3f32(verts[0].x, verts[0].y, verts[0].z);
                    GXColor4u8(verts[0].r, verts[0].g, verts[0].b, verts[0].a);
                    GXTexCoord2f32(verts[0].u, verts[0].v);

                    GXPosition3f32(verts[1].x, verts[1].y, verts[1].z);
                    GXColor4u8(verts[1].r, verts[1].g, verts[1].b, verts[1].a);
                    GXTexCoord2f32(verts[1].u, verts[1].v);
                    verts += 2;
                }
            } else {
                while (numLines--) {
                    GXPosition3f32(verts[0].x, verts[0].y, verts[0].z);
                    GXColor4u8(verts[0].r, verts[0].g, verts[0].b, verts[0].a);

                    GXPosition3f32(verts[1].x, verts[1].y, verts[1].z);
                    GXColor4u8(verts[1].r, verts[1].g, verts[1].b, verts[1].a);
                    verts += 2;
                }
            }
            break;
        }
        default:
            RWERROR((E_RX_INVALIDPRIMTYPE));
            break;
        }
    }

    GXEnd();
    return TRUE;
} // 0x80340668

/* Returns the node definition for the GameCube unlit immediate-mode submit node. */
RxNodeDefinition* RxNodeDefinitionGetGameCubeSubmitNoLight(void) {
    static RxNodeDefinition nodeDlSubmitNoLightCSL = {
        "SubmitNoLight.csl",
        {
            DlSubmitNode,
            NULL,
            NULL,
            NULL,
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
        0,
        rxNODEDEFCONST,
        0,
    };

    return &nodeDlSubmitNoLightCSL;
} // 0x8034102C
