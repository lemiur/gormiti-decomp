// Unit name and boundary: Gormiti link map (RwCore.a dlrendst); path: Gormiti DWARF (src/driver/wii/dlrendst.c)
// Names, parameters, locals and layouts: Gormiti DWARF (dlrendst.c)
/*
 * dlrendst.c: GX render-state cache, RenderWare render-state get/set dispatch, and the fallback
 * 4x4 white texture/raster used when drawing untextured geometry.
 */
#include <revolution/gx.h>
#include <libs/Spirit/Graphics/src/RwCore/bacamera.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/batextur.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/bapipe.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlraster.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlrendst.h>
#include <libs/Spirit/Graphics/src/driver/wii/dltextur.h>
#include <string.h>

static GXFogType _RwDlFogConvTable[] = {
    GX_FOG_NONE,
    GX_FOG_PERSP_LIN,
    GX_FOG_PERSP_EXP,
    GX_FOG_PERSP_EXP2,
};

static GXBlendFactor _RwDlBlendConvTable[] = {
    GX_BL_ZERO,
    GX_BL_ZERO,
    GX_BL_ONE,
    GX_BL_SRCCLR,
    GX_BL_INVSRCCLR,
    GX_BL_SRCALPHA,
    GX_BL_INVSRCALPHA,
    GX_BL_DSTALPHA,
    GX_BL_INVDSTALPHA,
    GX_BL_DSTCLR,
    GX_BL_INVDSTCLR,
    GX_BL_ZERO,
};

struct _rwDlStateCache _RwDlStateCache;
RwTexture* _RwDlTexture;
RwRaster* _RwDlRasterWhite;

/* Initializes GX render state, the state cache, and the default 4x4 white texture. */
void _rwDlRenderStateOpen(void) {
    GXColor white = { 0xFF, 0xFF, 0xFF, 0xFF };
    unsigned char* pixels;

    _RwDlStateCache.fogEnable = FALSE;
    _RwDlStateCache.fogType = rwFOGTYPELINEAR;
    _RwDlStateCache.packedFogColor = 0;
    _RwDlStateCache.fogColor.red = 0;
    _RwDlStateCache.fogColor.green = 0;
    _RwDlStateCache.fogColor.blue = 0;
    _RwDlStateCache.fogColor.alpha = 0;
    _RwDlStateCache.nearFogPlane = 5.0f;
    _RwDlStateCache.farFogPlane = 10.0f;
    _RwDlStateCache.nearPlane = 0.05f;
    _RwDlStateCache.farPlane = 10.0f;
    _RwDlStateCache.userFarFogPlane = FALSE;

    _RwDlStateCache.zWriteEnable = TRUE;
    _RwDlStateCache.zTestEnable = TRUE;
    _RwDlStateCache.zBeforeTex = TRUE;

    _RwDlStateCache.srcBlend = rwBLENDSRCALPHA;
    _RwDlStateCache.dstBlend = rwBLENDINVSRCALPHA;
    _RwDlStateCache.cullMode = rwCULLMODECULLBACK;
    _RwDlStateCache.zCompare = GX_LEQUAL;

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_TRUE);

    _RwDlStateCache.comp0 = GX_LEQUAL;
    _RwDlStateCache.ref0 = 0;
    _RwDlStateCache.op = GX_AOP_AND;
    _RwDlStateCache.comp1 = GX_ALWAYS;
    _RwDlStateCache.ref1 = 0;
    _RwDlStateCache.userDefined = 0;

    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetCullMode(GX_CULL_FRONT);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

    GXSetChanCtrl(GX_COLOR1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);

    GXSetChanMatColor(GX_COLOR1, white);
    GXSetChanMatColor(GX_ALPHA1, white);
    GXSetChanMatColor(GX_COLOR0, white);
    GXSetChanMatColor(GX_ALPHA0, white);

    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetCopyClear(white, GX_MAX_Z24);
    GXSetCurrentMtx(GX_PNMTX0);

    _rwDlTextureCacheInit();

    _RwDlTexture = RwTextureCreate(NULL);
    RwTextureSetFilterMode(_RwDlTexture, rwFILTERLINEAR);
    RwTextureSetAddressing(_RwDlTexture, rwTEXTUREADDRESSWRAP);

    _RwDlRasterWhite = RwRasterCreate(4, 4, 16, rwRASTERTYPETEXTURE | rwRASTERFORMAT565);
    pixels = RwRasterLock(_RwDlRasterWhite, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
    memset(pixels, 0xFF, 32);
    RwRasterUnlock(_RwDlRasterWhite);
} // 0x8033D5EC

/* Releases the default white raster and texture created by _rwDlRenderStateOpen. */
void _rwDlRenderStateClose(void) {
    RwRasterDestroy(_RwDlRasterWhite);
    _RwDlRasterWhite = NULL;

    RwTextureSetRaster(_RwDlTexture, NULL);
    RwTextureDestroy(_RwDlTexture);
    _RwDlTexture = NULL;
} // 0x8033D8A4

/* Reads a RenderWare render state from the cached driver state. */
int _rwDlGetRenderState(RwRenderState state, void* param) {
    switch (state) {
        case rwRENDERSTATEFOGENABLE:
            *(RwBool*)param = _RwDlStateCache.fogEnable;
            return TRUE;

        case rwRENDERSTATEFOGTYPE:
            *(RwFogType*)param = _RwDlStateCache.fogType;
            return TRUE;

        case rwRENDERSTATEFOGCOLOR:
            *(RwUInt32*)param = _RwDlStateCache.packedFogColor;
            return TRUE;

        case rwRENDERSTATEFOGDENSITY:
            return FALSE;

        case rwRENDERSTATETEXTUREADDRESS: {
            RwTextureAddressMode u =
                (RwTextureAddressMode)((_RwDlTexture->filterAddressing & rwTEXTUREADDRESSINGUMASK) >> 8);
            RwTextureAddressMode v =
                (RwTextureAddressMode)((_RwDlTexture->filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12);
            if (u == v) {
                *(RwTextureAddressMode*)param = u;
                return TRUE;
            }
            return FALSE;
        }

        case rwRENDERSTATETEXTUREADDRESSU:
            *(RwTextureAddressMode*)param =
                (RwTextureAddressMode)((_RwDlTexture->filterAddressing & rwTEXTUREADDRESSINGUMASK) >> 8);
            return TRUE;

        case rwRENDERSTATETEXTUREADDRESSV:
            *(RwTextureAddressMode*)param =
                (RwTextureAddressMode)((_RwDlTexture->filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12);
            return TRUE;

        case rwRENDERSTATETEXTUREFILTER:
            *(RwTextureFilterMode*)param =
                (RwTextureFilterMode)(_RwDlTexture->filterAddressing & rwTEXTUREFILTERMODEMASK);
            return TRUE;

        case rwRENDERSTATETEXTURERASTER:
            *(RwRaster**)param = RwTextureGetRaster(_RwDlTexture);
            return TRUE;

        case rwRENDERSTATEZWRITEENABLE:
            *(RwBool*)param = _RwDlStateCache.zWriteEnable;
            return TRUE;

        case rwRENDERSTATEZTESTENABLE:
            *(RwBool*)param = _RwDlStateCache.zTestEnable;
            return TRUE;

        case rwRENDERSTATESRCBLEND:
            *(RwBlendFunction*)param = _RwDlStateCache.srcBlend;
            return TRUE;

        case rwRENDERSTATEDESTBLEND:
            *(RwBlendFunction*)param = _RwDlStateCache.dstBlend;
            return TRUE;

        case rwRENDERSTATESHADEMODE:
            *(RwShadeMode*)param = rwSHADEMODEGOURAUD;
            return TRUE;

        case rwRENDERSTATEBORDERCOLOR:
            return FALSE;

        case rwRENDERSTATETEXTUREPERSPECTIVE:
            *(RwBool*)param = TRUE;
            return TRUE;

        case rwRENDERSTATECULLMODE:
            *(RwCullMode*)param = _RwDlStateCache.cullMode;
            return TRUE;

        case rwRENDERSTATEALPHATESTFUNCTION:
            if (_RwDlStateCache.op == GX_AOP_AND && _RwDlStateCache.comp1 == GX_ALWAYS) {
                *(RwAlphaTestFunction*)param = (RwAlphaTestFunction)(_RwDlStateCache.comp0 + 1);
            } else {
                *(RwAlphaTestFunction*)param = rwALPHATESTFUNCTIONNAALPHATESTFUNCTION;
            }
            return TRUE;

        case rwRENDERSTATEALPHATESTFUNCTIONREF:
            *(RwUInt32*)param = _RwDlStateCache.ref0;
            return TRUE;

        default:
            return FALSE;
    }
} // 0x8033D8F0

/* Enables or disables GX fog, pulling clip/fog planes from the current camera when enabled. */
int _rwDlRenderStateFogEnable(int fog) {
    if (fog) {
        if (!_RwDlStateCache.fogEnable) {
            RwCamera* camera = (RwCamera*)RWSRCGLOBAL(curCamera);
            if (camera) {
                if (!_RwDlStateCache.userFarFogPlane) {
                    _RwDlStateCache.farFogPlane = camera->farPlane;
                }
                _RwDlStateCache.nearFogPlane = camera->fogPlane;
                _RwDlStateCache.nearPlane = camera->nearPlane;
                _RwDlStateCache.farPlane = camera->farPlane;
            }

            GXSetFog(_RwDlFogConvTable[_RwDlStateCache.fogType], _RwDlStateCache.nearFogPlane,
                     _RwDlStateCache.farFogPlane, _RwDlStateCache.nearPlane,
                     _RwDlStateCache.farPlane, *(GXColor*)&_RwDlStateCache.fogColor);
            _RwDlStateCache.fogEnable = TRUE;
        }
    } else {
        if (_RwDlStateCache.fogEnable) {
            GXSetFog(GX_FOG_NONE, 5.0f, 10.0f, 0.05f, 10.0f, *(GXColor*)&_RwDlStateCache.fogColor);
            _RwDlStateCache.fogEnable = FALSE;
        }
    }

    return TRUE;
} // 0x8033DAE4

/* Switches GX Z-compare ordering before or after texturing and updates alpha compare accordingly. */
void _rwDlRenderStateSetZCompLoc(int zBeforeTex) {
    if (_RwDlStateCache.zBeforeTex != zBeforeTex) {
        if (zBeforeTex == TRUE) {
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        } else {
            GXSetAlphaCompare((GXCompare)_RwDlStateCache.comp0, _RwDlStateCache.ref0,
                              (GXAlphaOp)_RwDlStateCache.op, (GXCompare)_RwDlStateCache.comp1,
                              _RwDlStateCache.ref1);
        }
        GXSetZCompLoc((GXBool)zBeforeTex);
        _RwDlStateCache.zBeforeTex = zBeforeTex;
    }
} // 0x8033DC24

/* Binds the current cached texture to GX stage 0 and updates Z-compare location for alpha rasters. */
void _rwDlTextureRasterFlush(void) {
    if (_RwDlTexture->raster != NULL) {
        RwGameCubeRasterExtension* rasExt;

        _rwDlTextureSet(_RwDlTexture, 0);
        rasExt = RASTEREXTFROMRASTER(_RwDlTexture->raster);
        _rwDlRenderStateSetZCompLoc(!(rasExt->flags & rwGAMECUBERASTERALPHA));
    }
} // 0x8033DCB0

/* Applies a RenderWare source/destination blend pair directly to GX. */
void _rwDlSetRenderStateSrcDestBlend(RwBlendFunction srcBlend, RwBlendFunction dstBlend) {
    GXBlendFactor gxSrcBlend;
    GXBlendFactor gxDstBlend;

    gxSrcBlend = _RwDlBlendConvTable[srcBlend];
    gxDstBlend = _RwDlBlendConvTable[dstBlend];
    GXSetBlendMode(GX_BM_BLEND, gxSrcBlend, gxDstBlend, GX_LO_CLEAR);
} // 0x8033DD70

/* Sets a RenderWare render state, updating the cache and GX hardware state. */
int _rwDlSetRenderState(RwRenderState state, void* param) {
    int result = FALSE;

    switch (state) {
        case rwRENDERSTATEFOGENABLE:
            result = _rwDlRenderStateFogEnable((int)param);
            break;

        case rwRENDERSTATEFOGCOLOR:
            if ((RwUInt32)param != _RwDlStateCache.packedFogColor) {
                RwCamera* camera = (RwCamera*)RWSRCGLOBAL(curCamera);

                _RwDlStateCache.fogColor.alpha = (RwUInt8)(((RwUInt32)param >> 24) & 0xFF);
                _RwDlStateCache.fogColor.red = (RwUInt8)(((RwUInt32)param >> 16) & 0xFF);
                _RwDlStateCache.fogColor.green = (RwUInt8)(((RwUInt32)param >> 8) & 0xFF);
                _RwDlStateCache.fogColor.blue = (RwUInt8)((RwUInt32)param & 0xFF);

                GXSetFog(_RwDlFogConvTable[_RwDlStateCache.fogType], camera->fogPlane,
                         camera->farPlane, camera->nearPlane, camera->farPlane,
                         *(GXColor*)&_RwDlStateCache.fogColor);
                _RwDlStateCache.packedFogColor = (RwUInt32)param;
            }
            result = TRUE;
            break;

        case rwRENDERSTATEFOGTYPE:
            if (_RwDlStateCache.fogType != (RwFogType)param) {
                if ((RwFogType)param != rwFOGTYPELINEAR) {
                    result = FALSE;
                    break;
                } else {
                    RwCamera* camera = (RwCamera*)RWSRCGLOBAL(curCamera);

                    GXSetFog(_RwDlFogConvTable[(RwFogType)param], camera->fogPlane,
                             camera->farPlane, camera->nearPlane, camera->farPlane,
                             *(GXColor*)&_RwDlStateCache.fogColor);
                    _RwDlStateCache.fogType = (RwFogType)param;
                }
            }
            result = TRUE;
            break;

        case rwRENDERSTATEFOGDENSITY:
            result = FALSE;
            break;

        case rwRENDERSTATETEXTUREADDRESS:
            if ((RwTextureAddressMode)param == rwTEXTUREADDRESSBORDER) {
                result = FALSE;
                break;
            }
            RwTextureSetAddressing(_RwDlTexture, (RwTextureAddressMode)param);
            result = TRUE;
            break;

        case rwRENDERSTATETEXTUREADDRESSU:
            if ((RwTextureAddressMode)param == rwTEXTUREADDRESSBORDER) {
                result = FALSE;
                break;
            }
            RwTextureSetAddressingU(_RwDlTexture, (RwTextureAddressMode)param);
            result = TRUE;
            break;

        case rwRENDERSTATETEXTUREADDRESSV:
            if ((RwTextureAddressMode)param == rwTEXTUREADDRESSBORDER) {
                result = FALSE;
                break;
            }
            RwTextureSetAddressingV(_RwDlTexture, (RwTextureAddressMode)param);
            result = TRUE;
            break;

        case rwRENDERSTATETEXTUREFILTER:
            RwTextureSetFilterMode(_RwDlTexture, (RwTextureFilterMode)param);
            result = TRUE;
            break;

        case rwRENDERSTATETEXTURERASTER:
            if (RwTextureGetRaster(_RwDlTexture) != (RwRaster*)param) {
                _rwDlTextureSetRaster(_RwDlTexture, param, 0);
            }
            result = TRUE;
            break;

        case rwRENDERSTATEZWRITEENABLE:
            if ((RwBool)param) {
                if (!_RwDlStateCache.zWriteEnable) {
                    GXSetZMode(GX_TRUE, _RwDlStateCache.zCompare, GX_TRUE);
                    _RwDlStateCache.zWriteEnable = TRUE;
                }
            } else {
                if (_RwDlStateCache.zWriteEnable) {
                    GXSetZMode(GX_TRUE, _RwDlStateCache.zCompare, GX_FALSE);
                    _RwDlStateCache.zWriteEnable = FALSE;
                }
            }
            result = TRUE;
            break;

        case rwRENDERSTATEZTESTENABLE:
            if ((RwBool)param) {
                if (!_RwDlStateCache.zTestEnable) {
                    GXSetZMode(GX_TRUE, GX_LEQUAL, (GXBool)_RwDlStateCache.zWriteEnable);
                    _RwDlStateCache.zCompare = GX_LEQUAL;
                    _RwDlStateCache.zTestEnable = TRUE;
                }
            } else {
                if (_RwDlStateCache.zTestEnable) {
                    GXSetZMode(GX_TRUE, GX_ALWAYS, (GXBool)_RwDlStateCache.zWriteEnable);
                    _RwDlStateCache.zCompare = GX_ALWAYS;
                    _RwDlStateCache.zTestEnable = FALSE;
                }
            }
            result = TRUE;
            break;

        case rwRENDERSTATESRCBLEND:
            if (_RwDlStateCache.srcBlend != (RwBlendFunction)param) {
                switch ((RwBlendFunction)param) {
                    case rwBLENDZERO:
                    case rwBLENDONE:
                    case rwBLENDSRCALPHA:
                    case rwBLENDINVSRCALPHA:
                    case rwBLENDDESTALPHA:
                    case rwBLENDINVDESTALPHA:
                    case rwBLENDDESTCOLOR:
                    case rwBLENDINVDESTCOLOR:
                        GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[(RwBlendFunction)param],
                                       _RwDlBlendConvTable[_RwDlStateCache.dstBlend], GX_LO_CLEAR);
                        _RwDlStateCache.srcBlend = (RwBlendFunction)param;
                        result = TRUE;
                        break;

                    default:
                        result = FALSE;
                        break;
                }
            } else {
                result = TRUE;
            }
            break;

        case rwRENDERSTATEDESTBLEND:
            if (_RwDlStateCache.dstBlend != (RwBlendFunction)param) {
                switch ((RwBlendFunction)param) {
                    case rwBLENDZERO:
                    case rwBLENDONE:
                    case rwBLENDSRCCOLOR:
                    case rwBLENDINVSRCCOLOR:
                    case rwBLENDSRCALPHA:
                    case rwBLENDINVSRCALPHA:
                    case rwBLENDDESTALPHA:
                    case rwBLENDINVDESTALPHA:
                        GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[_RwDlStateCache.srcBlend],
                                       _RwDlBlendConvTable[(RwBlendFunction)param], GX_LO_CLEAR);
                        _RwDlStateCache.dstBlend = (RwBlendFunction)param;
                        result = TRUE;
                        break;

                    default:
                        result = FALSE;
                        break;
                }
            } else {
                result = TRUE;
            }
            break;

        case rwRENDERSTATESHADEMODE:
            if ((RwShadeMode)param == rwSHADEMODEGOURAUD) {
                result = TRUE;
            } else {
                result = FALSE;
            }
            break;

        case rwRENDERSTATEBORDERCOLOR:
            result = FALSE;
            break;

        case rwRENDERSTATETEXTUREPERSPECTIVE:
            result = (RwBool)param;
            break;

        case rwRENDERSTATECULLMODE:
            if (_RwDlStateCache.cullMode != (RwCullMode)param) {
                GXSetCullMode((GXCullMode)((RwInt32)param - 1));
                _RwDlStateCache.cullMode = (RwCullMode)param;
            }
            result = TRUE;
            break;

        case rwRENDERSTATEALPHATESTFUNCTION:
            if (_RwDlStateCache.userDefined) {
                if (_RwDlStateCache.zBeforeTex != TRUE) {
                    GXSetAlphaCompare((GXCompare)((RwInt32)param - 1), _RwDlStateCache.ref0,
                                      GX_AOP_AND, GX_ALWAYS, 0);
                }
                _RwDlStateCache.comp0 = (RwInt32)param - 1;
                _RwDlStateCache.op = GX_AOP_AND;
                _RwDlStateCache.comp1 = GX_ALWAYS;
                _RwDlStateCache.ref1 = 0;
            } else if (_RwDlStateCache.comp0 != (RwInt32)param - 1) {
                if (_RwDlStateCache.zBeforeTex != TRUE) {
                    GXSetAlphaCompare((GXCompare)((RwInt32)param - 1), _RwDlStateCache.ref0,
                                      (GXAlphaOp)_RwDlStateCache.op, (GXCompare)_RwDlStateCache.comp1,
                                      _RwDlStateCache.ref1);
                }
                _RwDlStateCache.comp0 = (RwInt32)param - 1;
            }
            result = TRUE;
            break;

        case rwRENDERSTATEALPHATESTFUNCTIONREF:
            if (_RwDlStateCache.ref0 != (RwUInt32)param) {
                if (_RwDlStateCache.zBeforeTex != TRUE) {
                    GXSetAlphaCompare((GXCompare)_RwDlStateCache.comp0, (RwUInt8)(RwUInt32)param,
                                      (GXAlphaOp)_RwDlStateCache.op, (GXCompare)_RwDlStateCache.comp1,
                                      _RwDlStateCache.ref1);
                }
                _RwDlStateCache.ref0 = (RwUInt8)(RwUInt32)param;
            }
            result = TRUE;
            break;

        default:
            break;
    }

    return result;
} // 0x8033DD98
