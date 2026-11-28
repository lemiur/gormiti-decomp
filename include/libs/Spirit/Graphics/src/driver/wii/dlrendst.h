// Reference: SHSM include/rwsdk/driver/wii/dlrendst.h ("retail" in this file's comments is SHSM's retail build)
// Unit name: Gormiti link map (RwCore.a dlrendst, driver/wii/dlrendst.c)
#ifndef RWSDK_DRIVER_WII_DLRENDST_H
#define RWSDK_DRIVER_WII_DLRENDST_H

#include <revolution/gx/GXEnum.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/batextur.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bacolor.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/pipe/p2/bapipe.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Cached GX render state (Gormiti DWARF: struct _rwDlStateCache). */
typedef struct _rwDlStateCache {
    int zWriteEnable;            /* 0x00 */
    int zTestEnable;             /* 0x04 */
    GXCompare zCompare;          /* 0x08 */
    RwCullMode cullMode;         /* 0x0C */
    int fogEnable;               /* 0x10 */
    RwFogType fogType;           /* 0x14 */
    unsigned int packedFogColor; /* 0x18 */
    RwRGBA fogColor;             /* 0x1C */
    int userFarFogPlane;         /* 0x20 */
    float nearFogPlane;          /* 0x24 */
    float farFogPlane;           /* 0x28 */
    float nearPlane;             /* 0x2C */
    float farPlane;              /* 0x30 */
    RwBlendFunction srcBlend;    /* 0x34 */
    RwBlendFunction dstBlend;    /* 0x38 */
    int zBeforeTex;              /* 0x3C */
    int comp0;                   /* 0x40 */
    int comp1;                   /* 0x44 */
    int op;                      /* 0x48 */
    unsigned char ref0;          /* 0x4C */
    unsigned char ref1;          /* 0x4D */
    unsigned char userDefined;   /* 0x4E */
    unsigned char field_0x4F[1]; /* 0x4F */
} _rwDlStateCache;

extern struct _rwDlStateCache _RwDlStateCache;
extern RwTexture* _RwDlTexture;
extern RwRaster* _RwDlRasterWhite;

/* Gets and sets driver render states and fog/blend state (dlrendst.c). */
extern RwBool _rwDlGetRenderState(RwRenderState state, void* param);
extern RwBool _rwDlSetRenderState(RwRenderState state, void* param);
extern void _rwDlSetRenderStateSrcDestBlend(RwBlendFunction srcBlend, RwBlendFunction dstBlend);
extern RwBool _rwDlRenderStateFogEnable(RwBool fog);

/* Sets whether Z buffering occurs before or after texturing. */
extern void _rwDlRenderStateSetZCompLoc(int zBeforeTex);

/* Flushes pending texture raster state to GX. */
extern void _rwDlTextureRasterFlush(void);

#ifdef __cplusplus
}
#endif

#endif
