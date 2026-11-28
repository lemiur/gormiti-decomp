// Unit name and boundary: Gormiti link map (RwCore.a dlsprite); path: Gormiti DWARF (src/driver/wii/dlsprite.c)
// Names, parameters, locals and layouts: Gormiti DWARF (dlsprite.c)
/*
 * dlsprite.c: 2D raster rendering, raster/Z-buffer clearing, and raster context selection for
 * the Wii driver.
 */
#include <revolution/gx/GXCull.h>
#include <revolution/gx/GXEnum.h>
#include <revolution/gx/GXGeometry.h>
#include <revolution/gx/GXLighting.h>
#include <revolution/gx/GXPixel.h>
#include <revolution/gx/GXTev.h>
#include <revolution/gx/GXTransform.h>
#include <revolution/gx/GXVert.h>
#include <revolution/vi.h>
#include <libs/Spirit/Graphics/src/RwCore/bacamera.h>
#include <libs/Spirit/Graphics/src/RwCore/baimage.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/batextur.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bacolor.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badebug.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/baerr.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/batypes.h>
#include <libs/Spirit/Graphics/src/driver/wii/dldevice.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlraster.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlrendst.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlsprite.h>
#include <string.h>

/* Render states omitted from badevice.h (values: Gormiti DWARF RwRenderState). */
#define rwRENDERSTATETEXTUREADDRESSU ((RwRenderState)3)
#define rwRENDERSTATETEXTUREADDRESSV ((RwRenderState)4)
#define rwRENDERSTATEFOGENABLE       ((RwRenderState)14)

/* Core plugin error code 2 (name: Gormiti Debug _rwdb_errcore, before E_RW_ENDOFSTREAM = 5). */
#define E_RW_DEVICEERROR 2

static RwRaster* _RwDlRasterTarget;

/* Configures GX vertex format, TEV, viewport, scissor, and ortho projection for quad rendering. */
static void _rwDlRasterRenderQuadInit(RwRect* rect) {
    static f32 projVector[7] = { 1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f };
    static f32 posMatrix[3][4] = {
        { 1.0f, 0.0f, 0.0f, 0.5f },
        { 0.0f, 1.0f, 0.0f, 0.5f },
        { 0.0f, 0.0f, -1.0f, 0.0f },
    };

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);

    if (_RwDlRenderMode->field_rendering) {
        GXSetViewportJitter(0.0f, 0.0f, (f32)_RwDlRenderMode->fbWidth,
                            (f32)_RwDlRenderMode->xfbHeight, 0.0f, 1.0f,
                            VIGetNextField() ^ 1);
    } else {
        GXSetViewport(0.0f, 0.0f, (f32)_RwDlRenderMode->fbWidth,
                      (f32)_RwDlRenderMode->xfbHeight, 0.0f, 1.0f);
    }

    if (!_RwDlFSAA) {
        GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                     _RwDlRasterTarget->nOffsetY + rect->y,
                     rect->w, rect->h);
    } else if (_RwDlFSAATop) {
        if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y + rect->h <= _RwDlHalfHeight + 2) {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                         (_RwDlRasterTarget->nOffsetY << 1) + rect->y,
                         rect->w, rect->h);
        } else if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y > _RwDlHalfHeight + 2) {
            GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
        } else {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                         (_RwDlRasterTarget->nOffsetY << 1) + rect->y,
                         rect->w,
                         (_RwDlHalfHeight + 2) - ((_RwDlRasterTarget->nOffsetY << 1) + rect->y));
        }
        GXSetScissorBoxOffset(0, 0);
    } else {
        if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y >= _RwDlHalfHeight - 2) {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                         (_RwDlRasterTarget->nOffsetY << 1) + rect->y,
                         rect->w, rect->h);
        } else if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y + rect->h < _RwDlHalfHeight - 2) {
            GXSetScissor(0, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
        } else {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                         _RwDlHalfHeight - 2,
                         rect->w,
                         ((_RwDlRasterTarget->nOffsetY << 1) + rect->y + rect->h) - (_RwDlHalfHeight - 2));
        }
        GXSetScissorBoxOffset(0, _RwDlHalfHeight - 2);
    }

    projVector[1] = 2.0f / (f32)_RwDlRenderMode->fbWidth;
    projVector[3] = -2.0f / (f32)_RwDlRenderMode->xfbHeight;
    GXSetProjectionv(projVector);
    GXLoadPosMtxImm(posMatrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
} // 0x8033E2F0

/* Renders raster as a textured screen-space quad into rect, saving and restoring render state. */
static void _rwDlRasterRenderQuad(RwRaster* raster, RwRect* rect, int scaled, int alpha) {
    int fogEnable;
    RwTextureFilterMode filterMode;
    RwTextureAddressMode addressModeU;
    RwTextureAddressMode addressModeV;
    RwRaster* curRaster;
    RwRaster* parentRaster;

    parentRaster = RwRasterGetParent(raster);

    _rwDlGetRenderState(rwRENDERSTATEFOGENABLE, &fogEnable);
    _rwDlGetRenderState(rwRENDERSTATETEXTUREFILTER, &filterMode);
    _rwDlGetRenderState(rwRENDERSTATETEXTUREADDRESSU, &addressModeU);
    _rwDlGetRenderState(rwRENDERSTATETEXTUREADDRESSV, &addressModeV);
    _rwDlGetRenderState(rwRENDERSTATETEXTURERASTER, &curRaster);

    GXSetCullMode(GX_CULL_NONE);

    if (alpha) {
        _rwDlSetRenderStateSrcDestBlend(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
    } else {
        _rwDlSetRenderStateSrcDestBlend(rwBLENDONE, rwBLENDZERO);
    }

    _rwDlSetRenderState(rwRENDERSTATEFOGENABLE, (void*)FALSE);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREFILTER, (void*)(scaled ? rwFILTERLINEAR : rwFILTERNEAREST));
    _rwDlSetRenderState(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
    _rwDlSetRenderState(rwRENDERSTATETEXTURERASTER, parentRaster);
    _rwDlTextureRasterFlush();
    _rwDlRasterRenderQuadInit(rect);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    if (scaled) {
        float recipWidth = 1.0f / (float)parentRaster->width;
        float recipHeight = 1.0f / (float)parentRaster->height;

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32((float)raster->nOffsetX * recipWidth,
                       (float)raster->nOffsetY * recipHeight);

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y + rect->h);
        GXTexCoord2f32((float)raster->nOffsetX * recipWidth,
                       recipHeight * (float)(raster->nOffsetY + raster->height));

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + rect->w,
                       _RwDlRasterTarget->nOffsetY + rect->y + rect->h);
        GXTexCoord2f32(recipWidth * (float)(raster->nOffsetX + raster->width),
                       recipHeight * (float)(raster->nOffsetY + raster->height));

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + rect->w,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32(recipWidth * (float)(raster->nOffsetX + raster->width),
                       (float)raster->nOffsetY * recipHeight);
    } else {
        float recipWidth = 1.0f / (float)parentRaster->width;
        float recipHeight = 1.0f / (float)parentRaster->height;

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32((float)raster->nOffsetX * recipWidth,
                       (float)raster->nOffsetY * recipHeight);

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y + raster->height);
        GXTexCoord2f32((float)raster->nOffsetX * recipWidth,
                       recipHeight * (float)(raster->nOffsetY + raster->height));

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + raster->width,
                       _RwDlRasterTarget->nOffsetY + rect->y + raster->height);
        GXTexCoord2f32(recipWidth * (float)(raster->nOffsetX + raster->width),
                       recipHeight * (float)(raster->nOffsetY + raster->height));

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + raster->width,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32(recipWidth * (float)(raster->nOffsetX + raster->width),
                       (float)raster->nOffsetY * recipHeight);
    }
    GXEnd();

    GXSetCullMode((GXCullMode)(_RwDlStateCache.cullMode - 1));
    _rwDlSetRenderStateSrcDestBlend(_RwDlStateCache.srcBlend, _RwDlStateCache.dstBlend);
    _rwDlSetRenderState(rwRENDERSTATEFOGENABLE, (void*)fogEnable);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREFILTER, (void*)filterMode);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREADDRESSU, (void*)addressModeU);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREADDRESSV, (void*)addressModeV);
    _rwDlSetRenderState(rwRENDERSTATETEXTURERASTER, curRaster);
} // 0x8033E668

/* Dispatches raster rendering to _rwDlRasterRenderQuad if the source/target types are supported. */
static int _rwDlRasterRenderGeneric(RwRaster* raster, RwRect* rect, int scaled, int alpha) {
    RwRect scissorRect;

    scissorRect.x = rect->x;
    scissorRect.y = rect->y;
    if (scaled) {
        scissorRect.w = rect->w;
        scissorRect.h = rect->h;
    } else {
        scissorRect.w = raster->width;
        scissorRect.h = raster->height;
    }

    switch (_RwDlRasterTarget->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            switch (raster->cType) {
                case rwRASTERTYPENORMAL:
                case rwRASTERTYPEZBUFFER:
                case rwRASTERTYPECAMERA:
                case rwRASTERTYPETEXTURE:
                case rwRASTERTYPECAMERATEXTURE:
                    RWERROR((E_RW_DEVICEERROR, "SRC, DST Raster render combination not supported"));
                    return FALSE;
            }
            break;
        case rwRASTERTYPECAMERA:
            switch (raster->cType) {
                case rwRASTERTYPENORMAL:
                case rwRASTERTYPETEXTURE:
                case rwRASTERTYPECAMERATEXTURE:
                    _rwDlRasterRenderQuad(raster, &scissorRect, scaled, alpha);
                    break;
                case rwRASTERTYPEZBUFFER:
                case rwRASTERTYPECAMERA:
                    RWERROR((E_RW_DEVICEERROR, "SRC, DST Raster render combination not supported"));
                    return FALSE;
            }
            break;
        default:
            RWERROR((E_RW_DEVICEERROR, "SRC, DST Raster render combination not supported"));
            return FALSE;
    }

    return TRUE;
} // 0x8033EB9C

/* Renders rasterIn at rectIn with alpha blending enabled. */
RwBool _rwDlRasterRender(void* rasterIn, void* rectIn) {
    return _rwDlRasterRenderGeneric((RwRaster*)rasterIn, (RwRect*)rectIn, FALSE, TRUE);
} // 0x8033ECF4

/* Renders rasterIn at rectIn without alpha blending. */
RwBool _rwDlRasterRenderFast(void* rasterIn, void* rectIn) {
    return _rwDlRasterRenderGeneric((RwRaster*)rasterIn, (RwRect*)rectIn, FALSE, FALSE);
} // 0x8033ED00

/* Renders rasterIn scaled to rectIn with alpha blending enabled. */
RwBool _rwDlRasterRenderScaled(void* rasterIn, void* rectIn) {
    return _rwDlRasterRenderGeneric((RwRaster*)rasterIn, (RwRect*)rectIn, TRUE, TRUE);
} // 0x8033ED0C

/* Configures GX pixel format, vertex format, TEV, viewport, scissor, and ortho projection for Z/clear quads. */
static void _rwDlRasterCamera_ZClearRectInit(RwRaster* raster) {
    static f32 projVector[7] = { 1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f };
    static f32 posMatrix[3][4] = {
        { 1.0f, 0.0f, 0.0f, 0.5f },
        { 0.0f, 1.0f, 0.0f, 0.5f },
        { 0.0f, 0.0f, -1.0f, 0.0f },
    };

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);

    if (raster->cType == rwRASTERTYPECAMERATEXTURE) {
        RwGameCubeRasterExtension* rasExt = RASTEREXTFROMRASTER(raster->parent);

        if (rasExt->flags & rwGAMECUBERASTERALPHA) {
            if (_RwDlPixelFormat != GX_PF_RGBA6_Z24) {
                GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
                _RwDlCurPixelFormat = GX_PF_RGBA6_Z24;
            }
        } else {
            if (_RwDlPixelFormat != GX_PF_RGB8_Z24) {
                GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
                _RwDlCurPixelFormat = GX_PF_RGB8_Z24;
            }
        }

        GXSetViewport(0.0f, 0.0f, 640.0f, 528.0f, 0.0f, 1.0f);
        GXSetScissor(0, 0, 640, 528);
        projVector[1] = 2.0f / 639.0f;
        projVector[3] = -2.0f / 527.0f;
    } else {
        if (_RwDlCurPixelFormat != _RwDlPixelFormat) {
            GXSetPixelFmt(_RwDlPixelFormat, GX_ZC_LINEAR);
            _RwDlCurPixelFormat = _RwDlPixelFormat;
        }

        if (_RwDlRenderMode->field_rendering) {
            GXSetViewportJitter(0.0f, 0.0f, (f32)_RwDlRenderMode->fbWidth,
                                (f32)_RwDlRenderMode->xfbHeight, 0.0f, 1.0f,
                                VIGetNextField() ^ 1);
        } else {
            GXSetViewport(0.0f, 0.0f, (f32)_RwDlRenderMode->fbWidth,
                          (f32)_RwDlRenderMode->xfbHeight, 0.0f, 1.0f);
        }

        if (!_RwDlFSAA) {
            GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight);
        } else if (_RwDlFSAATop) {
            GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
            GXSetScissorBoxOffset(0, 0);
        } else {
            GXSetScissor(0, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
            GXSetScissorBoxOffset(0, _RwDlHalfHeight - 2);
        }

        projVector[1] = 2.0f / (f32)_RwDlRenderMode->fbWidth;
        projVector[3] = -2.0f / (f32)_RwDlRenderMode->xfbHeight;
    }

    GXSetProjectionv(projVector);
    GXLoadPosMtxImm(posMatrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
} // 0x8033ED18

/* Clears a camera colour and/or Z rectangle in the EFB by drawing a full-Z quad. */
void _rwDlRasterCamera_ZClearRect(RwRaster* raster, RwRect* rect, RwRGBA* color, int clearFlags) {
    int enableFog = 0;
    GXColor clearColor;

    if (clearFlags & rwCAMERACLEARIMAGE) {
        clearColor.r = color->red;
        clearColor.g = color->green;
        clearColor.b = color->blue;
        clearColor.a = color->alpha;
        if (clearFlags & rwCAMERACLEARZ) {
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
        } else {
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
        }
    } else if (clearFlags & rwCAMERACLEARZ) {
        clearColor.r = 0;
        clearColor.g = 0;
        clearColor.b = 0;
        clearColor.a = 0xFF;
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
        GXSetColorUpdate(GX_FALSE);
    } else {
        return;
    }

    GXSetChanMatColor(GX_COLOR0A0, clearColor);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetCullMode(GX_CULL_NONE);
    _rwDlRenderStateSetZCompLoc(TRUE);

    if (_RwDlStateCache.fogEnable) {
        _rwDlRenderStateFogEnable(FALSE);
        enableFog = 1;
    }

    _rwDlRasterCamera_ZClearRectInit(raster);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32((f32)rect->x, (f32)rect->y, 0.99999994f);
    GXPosition3f32((f32)rect->x, (f32)(rect->y + rect->h), 0.99999994f);
    GXPosition3f32((f32)(rect->x + rect->w), (f32)(rect->y + rect->h), 0.99999994f);
    GXPosition3f32((f32)(rect->x + rect->w), (f32)rect->y, 0.99999994f);
    GXEnd();

    if (enableFog) {
        _rwDlRenderStateFogEnable(TRUE);
    }

    _rwDlSetRenderStateSrcDestBlend(_RwDlStateCache.srcBlend, _RwDlStateCache.dstBlend);
    GXSetZMode(GX_TRUE, _RwDlStateCache.zCompare, (GXBool)_RwDlStateCache.zWriteEnable);
    GXSetCullMode((GXCullMode)(_RwDlStateCache.cullMode - 1));
    GXSetColorUpdate(GX_TRUE);
} // 0x8033F044

/* Clears rect of _RwDlRasterTarget to packedColor (EFB quad for camera/Z, pixel fill otherwise). */
static int _rwDlRasterClearGeneric(RwRaster* raster, RwRect* rect, int packedColor) {
    switch (_RwDlRasterTarget->cType) {
        case rwRASTERTYPECAMERA: {
            RwRGBA color;

            RwRGBASetFromPixel(&color, packedColor, RwRasterGetFormat(_RwDlRasterTarget));
            rect->x += _RwDlRasterTarget->nOffsetX;
            rect->y += _RwDlRasterTarget->nOffsetY;
            _rwDlRasterCamera_ZClearRect(raster, rect, &color, rwCAMERACLEARIMAGE);
            break;
        }
        case rwRASTERTYPEZBUFFER:
            rect->x += _RwDlRasterTarget->nOffsetX;
            rect->y += _RwDlRasterTarget->nOffsetY;
            _rwDlRasterCamera_ZClearRect(raster, rect, NULL, rwCAMERACLEARZ);
            break;
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE: {
            int rasterLocked = FALSE;

            if (_RwDlRasterTarget->parent == _RwDlRasterTarget &&
                _RwDlRasterTarget->nOffsetX == 0 &&
                _RwDlRasterTarget->nOffsetY == 0 &&
                _RwDlRasterTarget->width == rect->w &&
                _RwDlRasterTarget->height == rect->h) {
                if (!(_RwDlRasterTarget->privateFlags & rwRASTERPIXELLOCKEDWRITE)) {
                    rasterLocked = TRUE;
                    RwRasterLock(_RwDlRasterTarget, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
                }

                if (packedColor == 0 || packedColor == -1) {
                    memset(_RwDlRasterTarget->cpPixels, packedColor,
                           _RwDlRasterTarget->stride * _RwDlRasterTarget->height);
                    if (rasterLocked) {
                        RwRasterUnlock(_RwDlRasterTarget);
                    }
                    return TRUE;
                }
            } else {
                if (!(_RwDlRasterTarget->privateFlags & rwRASTERPIXELLOCKEDWRITE)) {
                    rasterLocked = TRUE;
                    RwRasterLock(_RwDlRasterTarget, 0, rwRASTERLOCKWRITE | rwRASTERLOCKREAD);
                }
            }

            switch (_RwDlRasterTarget->depth) {
                case 4: {
                    int y;
                    unsigned char color = (unsigned char)(((packedColor << 4) & 0xF0) | (packedColor & 0xF));

                    for (y = 0; y < rect->h; y++) {
                        unsigned char* pixel =
                            _RwDlRasterTarget->cpPixels +
                            _RwDlRasterTarget->stride * (rect->y + y) +
                            (rect->x >> 1);
                        memset(pixel, color, rect->w >> 1);
                    }
                    break;
                }
                case 8: {
                    int y;

                    for (y = 0; y < rect->h; y++) {
                        unsigned char* pixel =
                            _RwDlRasterTarget->cpPixels +
                            _RwDlRasterTarget->stride * (rect->y + y) +
                            rect->x;
                        memset(pixel, (unsigned char)packedColor, rect->w);
                    }
                    break;
                }
                case 16: {
                    int y;
                    unsigned short color = (unsigned short)packedColor;

                    for (y = 0; y < rect->h; y++) {
                        int x;
                        unsigned short* pixel =
                            (unsigned short*)(_RwDlRasterTarget->cpPixels +
                                              _RwDlRasterTarget->stride * (rect->y + y)) +
                            rect->x;

                        for (x = 0; x < rect->w; x++) {
                            *pixel++ = color;
                        }
                    }
                    break;
                }
                case 32: {
                    int y;

                    for (y = 0; y < rect->h; y++) {
                        int x;
                        unsigned int* pixel =
                            (unsigned int*)(_RwDlRasterTarget->cpPixels +
                                            _RwDlRasterTarget->stride * (rect->y + y)) +
                            rect->x;

                        for (x = 0; x < rect->w; x++) {
                            *pixel++ = (unsigned int)packedColor;
                        }
                    }
                    break;
                }
                default:
                    RWERROR((E_RW_INVRASTERDEPTH));
                    break;
            }

            if (rasterLocked) {
                RwRasterUnlock(_RwDlRasterTarget);
            }
            break;
        }
        default:
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
    }

    return TRUE;
} // 0x8033F2EC

/* Clears the rectangle rectIn of the current raster context to packedColor. */
RwBool _rwDlRasterClearRect(void* pOut, void* rectIn, RwInt32 packedColor) {
    return _rwDlRasterClearGeneric(_RwDlRasterTarget, (RwRect*)rectIn, packedColor);
} // 0x8033F6A8

/* Clears the entire current raster context to packedColor. */
RwBool _rwDlRasterClear(void* pOut, void* pInOut, RwInt32 packedColor) {
    RwRect rect;

    rect.x = 0;
    rect.y = 0;
    rect.w = _RwDlRasterTarget->width;
    rect.h = _RwDlRasterTarget->height;

    return _rwDlRasterClearGeneric(_RwDlRasterTarget, &rect, packedColor);
} // 0x8033F6B0

/* Sets the current raster render target to rasIn. */
RwBool _rwDlSetRasterContext(void* pOut, void* rasIn) {
    _RwDlRasterTarget = (RwRaster*)rasIn;
    return TRUE;
} // 0x8033F6F4
