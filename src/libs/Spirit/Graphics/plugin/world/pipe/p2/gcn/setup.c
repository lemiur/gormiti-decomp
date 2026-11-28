// Reference: SHSM src/rwsdk/world/setup.c
// Unit name and boundary: Gormiti link map (RPworld.a setup.obj; its source there is pipe/p2/gcn/setup.c)
// Names, parameters and locals: Gormiti DWARF (Final and Debug builds)
/*
 * setup.c: the GameCube pipeline's lighting set-up for rendering. Each material function loads
 * the GX hardware with the colours of one lighting case: the ambient light, the material, or the
 * two combined, into the TEV registers or into the channel.
 */
#include <revolution/gx/GXBump.h>
#include <revolution/gx/GXGeometry.h>
#include <revolution/gx/GXLighting.h>
#include <revolution/gx/GXTev.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bacolor.h>
#include <libs/Spirit/Graphics/plugin/world/bageomet.h>
#include <libs/Spirit/Graphics/plugin/world/climaxcommon.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/climaxplatform.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.h>

static const GXColor OpaqueWhite = { 0xFF, 0xFF, 0xFF, 0xFF };
static const GXColor OpaqueBlack = { 0x00, 0x00, 0x00, 0xFF };

/*
 * Material functions: each loads the GX colours for one lighting case from the ambient light and the
 * material of a mesh (all take the same arguments, so that one function pointer type fits them;
 * the unused ones are named as in Gormiti). An RwRGBA material colour is passed to GX as the
 * GXColor of the same four bytes.
 */

static void MatFuncDummy(void) {
} // 0x803219C4

/* Material colour to TEV register 0, ambient colour times material colour to TEV register 1. */
static void MatFunc1(RwRGBAReal* ambientColor, RwRGBA* materialColor, float ambientCoef) {
    GXColor ambMatColor;

    if (RwClimaxPseudoHDR) {
        ambientCoef *= 0.5f;
    }
    ambMatColor.r = (unsigned char)(ambientColor->red * ambientCoef * materialColor->red);
    ambMatColor.g = (unsigned char)(ambientColor->green * ambientCoef * materialColor->green);
    ambMatColor.b = (unsigned char)(ambientColor->blue * ambientCoef * materialColor->blue);
    ambMatColor.a = (unsigned char)(ambientColor->alpha * ambientCoef * materialColor->alpha);
    GXSetTevColor(GX_TEVREG0, *(GXColor*)materialColor);
    GXSetTevColor(GX_TEVREG1, ambMatColor);
} // 0x803219C8

/* Ambient colour to TEV register 1. */
static void MatFunc2(RwRGBAReal* ambientColor, float ambientCoef) {
    GXColor ambColor;
    float ambCoef;

    if (RwClimaxPseudoHDR) {
        ambientCoef *= 0.5f;
    }
    ambCoef = 255.0f * ambientCoef;
    ambColor.r = (unsigned char)(ambientColor->red * ambCoef);
    ambColor.g = (unsigned char)(ambientColor->green * ambCoef);
    ambColor.b = (unsigned char)(ambientColor->blue * ambCoef);
    ambColor.a = 0;
    GXSetTevColor(GX_TEVREG1, ambColor);
} // 0x80321AE0

/* Ambient colour to the colour channel; the material colour to the alpha channel when it is translucent. */
static void MatFunc3(RwRGBAReal* ambientColor, RwRGBA* materialColor, float ambientCoef) {
    GXColor ambColor;
    float ambCoef;

    if (RwClimaxPseudoHDR) {
        ambientCoef *= 0.5f;
    }
    ambCoef = 255.0f * ambientCoef;
    ambColor.r = (unsigned char)(ambientColor->red * ambCoef);
    ambColor.g = (unsigned char)(ambientColor->green * ambCoef);
    ambColor.b = (unsigned char)(ambientColor->blue * ambCoef);
    ambColor.a = 0;
    GXSetChanAmbColor(GX_COLOR0, ambColor);
    if (materialColor->alpha < 255) {
        GXSetChanMatColor(GX_ALPHA0, *(GXColor*)materialColor);
    }
} // 0x80321B7C

/* Material colour to the channel, ambient colour to its ambient register. */
static void MatFunc4(RwRGBAReal* ambientColor, RwRGBA* materialColor, float ambientCoef) {
    GXColor ambColor;
    float ambCoef;

    if (RwClimaxPseudoHDR) {
        ambientCoef *= 0.5f;
    }
    ambCoef = 255.0f * ambientCoef;
    ambColor.r = (unsigned char)(ambientColor->red * ambCoef);
    ambColor.g = (unsigned char)(ambientColor->green * ambCoef);
    ambColor.b = (unsigned char)(ambientColor->blue * ambCoef);
    ambColor.a = 0;
    GXSetChanMatColor(GX_COLOR0A0, *(GXColor*)materialColor);
    GXSetChanAmbColor(GX_COLOR0, ambColor);
} // 0x80321C44

/* Material colour to the channel. */
static void MatFunc5(RwRGBAReal* ambientColor, RwRGBA* materialColor, float ambientCoef) {
    GXSetChanMatColor(GX_COLOR0A0, *(GXColor*)materialColor);
} // 0x80321CF4

/* Ambient colour to the channel's material colour. */
static void MatFunc6(RwRGBAReal* ambientColor, RwRGBA* materialColor, float ambientCoef) {
    GXColor ambColor;
    float ambCoef;

    if (RwClimaxPseudoHDR) {
        ambientCoef *= 0.5f;
    }
    ambCoef = 255.0f * ambientCoef;
    ambColor.r = (unsigned char)(ambientColor->red * ambCoef);
    ambColor.g = (unsigned char)(ambientColor->green * ambCoef);
    ambColor.b = (unsigned char)(ambientColor->blue * ambCoef);
    ambColor.a = 0;
    GXSetChanMatColor(GX_COLOR0, ambColor);
} // 0x80321D24

/* Sets up lighting channels and TEV stages for an object and returns its material colour callback. */
void (*_rwDlObjectRenderSetup(unsigned int flags, unsigned int lightMask, int ambient, int prelightAlpha,
                              RxGameCubeVertexBuffer* vbHeader, RxGameCubePipeData* pipeData))(RwRGBAReal*, RwRGBA*, float) {
    void (*matFunc)(RwRGBAReal*, RwRGBA*, float);
    unsigned char chanLightingColEnable;
    unsigned char chanLightingAlpEnable;
    GXColorSrc chanMatColSrc;
    GXColorSrc chanMatAlpSrc;
    GXColorSrc chanAmbColSrc;
    GXColorSrc chanAmbAlpSrc;
    GXTevStageID TevStage0;
    GXTevStageID TevStage1;
    StTevSetupData TevSetupData;
    unsigned int numTevStages;

    matFunc = NULL;

    if (RwClimaxWorldRenderFlags & 0x4) {
        return (void (*)(RwRGBAReal*, RwRGBA*, float))MatFuncDummy;
    }

    TevSetupData.Source = 1;
    TevSetupData.SourceParm = flags;
    TevSetupData.LightingSrc = GX_CC_RASC;
    TevSetupData.Count_TexGens = 0;
    TevSetupData.Count_IndTevs = 0;
    TevSetupData.Count_Tevs = 0;
    TevSetupData.pipeData = pipeData;

    if (_Current_RwClimaxRvlPreTevCB) {
        _Current_RwClimaxRvlPreTevCB(&TevSetupData);
    }

    if (RwClimaxWorldRenderFlags & rwCLIMAXRENDERFLAGNOLIGHTING) {
        lightMask = 0;
    }

    TevStage0 = (GXTevStageID)TevSetupData.Count_Tevs;
    TevStage1 = (GXTevStageID)(TevStage0 + 1);

    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        if ((flags & rpGEOMETRYPRELIT) && (ambient == 1)) {
            if (lightMask) {
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    matFunc = MatFunc1;
                } else {
                    GXSetTevColor(GX_TEVREG0, OpaqueWhite);
                    matFunc = (void (*)(RwRGBAReal*, RwRGBA*, float))MatFunc2;
                }

                chanMatColSrc = GX_SRC_REG;
                chanMatAlpSrc = GX_SRC_REG;
                GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
                chanLightingColEnable = GX_TRUE;
                chanAmbColSrc = GX_SRC_VTX;

                if (RwClimaxPseudoHDR) {
                    vbHeader->flags |= rxGCVBHDRPRELIGHT;
                } else {
                    vbHeader->flags &= ~rxGCVBHDRPRELIGHT;
                }

                if (prelightAlpha == 1) {
                    chanAmbAlpSrc = GX_SRC_VTX;
                    chanLightingAlpEnable = GX_TRUE;
                } else {
                    chanAmbAlpSrc = GX_SRC_REG;
                    GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                    chanLightingAlpEnable = GX_FALSE;
                }
            } else {
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    matFunc = MatFunc1;
                } else {
                    GXSetTevColor(GX_TEVREG0, OpaqueWhite);
                    matFunc = (void (*)(RwRGBAReal*, RwRGBA*, float))MatFunc2;
                }

                if (RwClimaxPseudoHDR) {
                    vbHeader->flags |= rxGCVBHDRPRELIGHT;
                } else {
                    vbHeader->flags &= ~rxGCVBHDRPRELIGHT;
                }

                chanAmbColSrc = GX_SRC_REG;
                chanAmbAlpSrc = GX_SRC_REG;
                chanMatColSrc = GX_SRC_VTX;

                if (prelightAlpha == 1) {
                    chanMatAlpSrc = GX_SRC_VTX;
                } else {
                    chanMatAlpSrc = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                }

                chanLightingColEnable = GX_FALSE;
                chanLightingAlpEnable = GX_FALSE;
            }

            numTevStages = 2;
            GXSetTevColorIn(TevStage0, GX_CC_ZERO, TevSetupData.LightingSrc, GX_CC_C0, GX_CC_C1);
            GXSetTevAlphaIn(TevStage0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_A1);
        } else {
            if (lightMask) {
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    chanMatColSrc = GX_SRC_REG;
                    chanMatAlpSrc = GX_SRC_REG;
                    chanLightingColEnable = GX_TRUE;

                    if (flags & rpGEOMETRYPRELIT) {
                        chanAmbColSrc = GX_SRC_VTX;
                        if (RwClimaxPseudoHDR) {
                            vbHeader->flags |= rxGCVBHDRPRELIGHT;
                        } else {
                            vbHeader->flags &= ~rxGCVBHDRPRELIGHT;
                        }

                        if (prelightAlpha == 1) {
                            chanAmbAlpSrc = GX_SRC_VTX;
                            chanLightingAlpEnable = GX_TRUE;
                        } else {
                            chanAmbAlpSrc = GX_SRC_REG;
                            GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                            chanLightingAlpEnable = GX_FALSE;
                        }
                        matFunc = MatFunc5;
                    } else {
                        chanAmbColSrc = GX_SRC_REG;
                        chanAmbAlpSrc = GX_SRC_REG;
                        chanLightingAlpEnable = GX_FALSE;
                        GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                        matFunc = MatFunc4;
                    }
                } else {
                    chanMatColSrc = GX_SRC_REG;
                    chanMatAlpSrc = GX_SRC_REG;
                    GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
                    chanLightingColEnable = GX_TRUE;

                    if (flags & rpGEOMETRYPRELIT) {
                        chanAmbColSrc = GX_SRC_VTX;
                        if (RwClimaxPseudoHDR) {
                            vbHeader->flags |= rxGCVBHDRPRELIGHT;
                        } else {
                            vbHeader->flags &= ~rxGCVBHDRPRELIGHT;
                        }

                        if (prelightAlpha == 1) {
                            chanAmbAlpSrc = GX_SRC_VTX;
                            chanLightingAlpEnable = GX_TRUE;
                        } else {
                            chanAmbAlpSrc = GX_SRC_REG;
                            chanLightingAlpEnable = GX_FALSE;
                        }
                    } else {
                        chanAmbColSrc = GX_SRC_REG;
                        chanAmbAlpSrc = GX_SRC_REG;
                        chanLightingAlpEnable = GX_FALSE;
                        matFunc = MatFunc3;
                    }
                }
            } else {
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    chanMatColSrc = GX_SRC_REG;
                    chanMatAlpSrc = GX_SRC_REG;
                    chanLightingColEnable = GX_TRUE;

                    if (flags & rpGEOMETRYPRELIT) {
                        chanAmbColSrc = GX_SRC_VTX;
                        if (RwClimaxPseudoHDR) {
                            vbHeader->flags |= rxGCVBHDRPRELIGHT;
                        } else {
                            vbHeader->flags &= ~rxGCVBHDRPRELIGHT;
                        }

                        if (prelightAlpha == 1) {
                            chanAmbAlpSrc = GX_SRC_VTX;
                            chanLightingAlpEnable = GX_TRUE;
                        } else {
                            chanAmbAlpSrc = GX_SRC_REG;
                            GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                            chanLightingAlpEnable = GX_FALSE;
                        }
                        matFunc = MatFunc5;
                    } else {
                        chanAmbColSrc = GX_SRC_REG;
                        chanAmbAlpSrc = GX_SRC_REG;
                        chanLightingAlpEnable = GX_FALSE;
                        GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                        matFunc = MatFunc4;
                    }
                } else {
                    if (flags & rpGEOMETRYPRELIT) {
                        chanMatColSrc = GX_SRC_VTX;
                        if (prelightAlpha == 1) {
                            chanMatAlpSrc = GX_SRC_VTX;
                        } else {
                            chanMatAlpSrc = GX_SRC_REG;
                            GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                        }
                    } else {
                        chanMatColSrc = GX_SRC_REG;
                        chanMatAlpSrc = GX_SRC_REG;
                        GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                        matFunc = MatFunc6;
                    }

                    chanLightingColEnable = GX_FALSE;
                    chanLightingAlpEnable = GX_FALSE;
                    chanAmbColSrc = GX_SRC_REG;
                    chanAmbAlpSrc = GX_SRC_REG;
                }
            }

            numTevStages = 1;
            GXSetTevColorIn(TevStage0, GX_CC_ZERO, TevSetupData.LightingSrc, GX_CC_TEXC, GX_CC_ZERO);
            GXSetTevAlphaIn(TevStage0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        }
    } else {
        if (lightMask) {
            chanMatColSrc = GX_SRC_REG;
            chanMatAlpSrc = GX_SRC_REG;
            GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
            chanLightingColEnable = GX_TRUE;

            if (flags & rpGEOMETRYPRELIT) {
                chanAmbColSrc = GX_SRC_VTX;
                if (RwClimaxPseudoHDR) {
                    vbHeader->flags |= rxGCVBHDRPRELIGHT;
                } else {
                    vbHeader->flags &= ~rxGCVBHDRPRELIGHT;
                }

                if (prelightAlpha == 1) {
                    chanAmbAlpSrc = GX_SRC_VTX;
                    chanLightingAlpEnable = GX_TRUE;
                } else {
                    chanAmbAlpSrc = GX_SRC_REG;
                    chanLightingAlpEnable = GX_FALSE;
                }
            } else {
                chanAmbColSrc = GX_SRC_REG;
                chanAmbAlpSrc = GX_SRC_REG;
                chanLightingAlpEnable = GX_FALSE;
                GXSetChanAmbColor(GX_COLOR0A0, OpaqueBlack);
            }
        } else {
            if (flags & rpGEOMETRYPRELIT) {
                chanMatColSrc = GX_SRC_VTX;
                if (prelightAlpha == 1) {
                    chanMatAlpSrc = GX_SRC_VTX;
                } else {
                    chanMatAlpSrc = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                }
            } else {
                chanMatColSrc = GX_SRC_REG;
                chanMatAlpSrc = GX_SRC_REG;
                GXSetChanMatColor(GX_COLOR0A0, OpaqueBlack);
            }

            chanAmbColSrc = GX_SRC_REG;
            chanAmbAlpSrc = GX_SRC_REG;
            chanLightingColEnable = GX_FALSE;
            chanLightingAlpEnable = GX_FALSE;
        }

        numTevStages = 1;
        if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            matFunc = MatFunc1;
        } else {
            GXSetTevColor(GX_TEVREG0, OpaqueWhite);
            matFunc = (void (*)(RwRGBAReal*, RwRGBA*, float))MatFunc2;
        }
        GXSetTevColorIn(TevStage0, GX_CC_ZERO, TevSetupData.LightingSrc, GX_CC_C0, GX_CC_C1);
        GXSetTevAlphaIn(TevStage0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_A1);
    }

    GXSetTevColorOp(TevStage0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(TevStage0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    if (numTevStages > 1) {
        GXSetTevColorIn(TevStage1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevColorOp(TevStage1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(TevStage1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        GXSetTevAlphaOp(TevStage1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevOrder(TevStage0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOrder(TevStage1, (GXTexCoordID)TevSetupData.Count_TexGens, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetTexCoordGen((GXTexCoordID)TevSetupData.Count_TexGens, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        TevSetupData.Count_TexGens++;
    } else if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        GXSetTevOrder(TevStage0, (GXTexCoordID)TevSetupData.Count_TexGens, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTexCoordGen((GXTexCoordID)TevSetupData.Count_TexGens, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        TevSetupData.Count_TexGens++;
    } else {
        GXSetTevOrder(TevStage0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    }

    if ((lightMask >> 16) & 0xFF) {
        GXSetNumChans(2);
        GXSetChanAmbColor(GX_COLOR1A1, OpaqueBlack);
        GXSetChanMatColor(GX_COLOR1A1, OpaqueWhite);
    } else {
        GXSetNumChans(1);
    }

    GXSetChanCtrl(GX_COLOR0, chanLightingColEnable, chanAmbColSrc, chanMatColSrc,
                  (lightMask & 0xFF) & ((~lightMask) >> 16), GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanCtrl(GX_ALPHA0, chanLightingAlpEnable, chanAmbAlpSrc, chanMatAlpSrc, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);

    if ((lightMask >> 16) & 0xFF) {
        GXSetChanCtrl(GX_COLOR1, GX_TRUE, GX_SRC_REG, GX_SRC_REG, lightMask >> 16, GX_DF_CLAMP, GX_AF_SPOT);
    } else {
        GXSetChanCtrl(GX_COLOR1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    GXSetChanCtrl(GX_ALPHA1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);

    TevSetupData.Count_Tevs += numTevStages;
    if (_Current_RwClimaxRvlPostTevCB) {
        _Current_RwClimaxRvlPostTevCB(&TevSetupData);
    }

    GXSetNumTevStages(TevSetupData.Count_Tevs);
    GXSetNumTexGens(TevSetupData.Count_TexGens);
    GXSetNumIndStages(TevSetupData.Count_IndTevs);

    return matFunc;
} // 0x80321DC0
