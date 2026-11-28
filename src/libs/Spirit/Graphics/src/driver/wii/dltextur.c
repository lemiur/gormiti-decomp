// Unit name and boundary: Gormiti link map (RwCore.a dltextur); path: Gormiti DWARF (src/driver/wii/dltextur.c)
// Names, parameters, locals and layouts: Gormiti DWARF (dltextur.c)
/*
 * dltextur.c: GameCube/Wii texture plugin, sampler/LOD state setup, and per-stage GX texture
 * binding cache.
 */
#include <revolution/gx/GXGet.h>
#include <revolution/gx/GXTexture.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/batextur.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badebug.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlraster.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlrendst.h>
#include <libs/Spirit/Graphics/src/driver/wii/dltextur.h>
#include <libs/Spirit/Graphics/src/driver/wii/dltoken.h>

/* Driver module plugin ID (not in rwtypes.h's RwCriterionCoreID enum). */
#define rwID_DRIVERMODULE MAKECHUNKID(rwVENDORID_CRITERIONINT, 0x0C)

/* Format bits of a raster that uses a colour lookup table. */
#define PALETTEFORMATS (rwRASTERFORMATPAL8 | rwRASTERFORMATPAL4)

/* Low 16 bits of RwTexture.filterAddressing cached in _rwDlTextureExt.flags. */
#define TEXFILTERADDRESSMASK (rwTEXTUREFILTERMODEMASK | rwTEXTUREADDRESSINGMASK)

/* GX min/mag filter pair for a RenderWare filter mode. Layout from Gormiti DWARF. */
typedef struct __rwFilterParams {
    GXTexFilter min; /* 0x00 */
    GXTexFilter mag; /* 0x04 */
} __rwFilterParams;

/* RenderWare filter mode -> GX min/mag filter conversion table. */
static __rwFilterParams _RwDlFilterModeConvTable[] = {
    { GX_NEAR, GX_NEAR },           /* rwFILTERNAFILTERMODE */
    { GX_NEAR, GX_NEAR },           /* rwFILTERNEAREST */
    { GX_LINEAR, GX_LINEAR },       /* rwFILTERLINEAR */
    { GX_NEAR_MIP_NEAR, GX_NEAR },  /* rwFILTERMIPNEAREST */
    { GX_LIN_MIP_NEAR, GX_LINEAR }, /* rwFILTERMIPLINEAR */
    { GX_NEAR_MIP_LIN, GX_NEAR },   /* rwFILTERLINEARMIPNEAREST */
    { GX_LIN_MIP_LIN, GX_LINEAR }   /* rwFILTERLINEARMIPLINEAR */
};

/* RenderWare addressing mode -> GX wrap mode conversion table. */
static GXTexWrapMode _RwDlAddressConvTable[] = {
    GX_CLAMP,  /* rwTEXTUREADDRESSNATEXTUREADDRESS */
    GX_REPEAT, /* rwTEXTUREADDRESSWRAP */
    GX_MIRROR, /* rwTEXTUREADDRESSMIRROR */
    GX_CLAMP,  /* rwTEXTUREADDRESSCLAMP */
    GX_CLAMP   /* rwTEXTUREADDRESSBORDER */
};

/* Currently bound texture per GX texture map stage. */
static RwTexture* _RwDlTextureCache[GX_MAX_TEXMAP];

/* Offset of _rwDlTextureExt inside RwTexture. */
RwInt32 _RwGameCubeTextureExtOffset;

/* Texture plugin constructor: marks the GXTexObj as uninitialized. */
static void* _rwDlTextureConst(void* object, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    _rwDlTextureExt* texExt;

    (void)offsetInObject;
    (void)sizeInObject;

    texExt = TEXTUREEXTFROMTEXTURE(object);
    texExt->flags = rwDLTEXTUREEXTNOTEXOBJ;

    return object;
} // 0x8033FC94

/* Texture plugin destructor: evicts the destroyed texture from the stage cache. */
static void* _rwDlTextureDest(void* object, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    int i;

    (void)offsetInObject;
    (void)sizeInObject;

    for (i = 0; i < GX_MAX_TEXMAP; i++) {
        if ((RwTexture*)object == _RwDlTextureCache[i]) {
            _RwDlTextureCache[i] = NULL;
        }
    }

    return object;
} // 0x8033FCA8

/* Clears the per-stage texture binding cache. */
void _rwDlTextureCacheInit(void) {
    unsigned int numTextures;

    numTextures = GX_MAX_TEXMAP;
    while (numTextures--) {
        _RwDlTextureCache[numTextures] = NULL;
    }
} // 0x8033FD34

/* Registers the driver's texture extension plugin. */
void _rwDlTexturePluginAttach(void) {
    _RwGameCubeTextureExtOffset = RwTextureRegisterPlugin(
        sizeof(_rwDlTextureExt), rwID_DRIVERMODULE, _rwDlTextureConst, _rwDlTextureDest, NULL);
} // 0x8033FD64

/* Rebuilds the texture's GXTexObj and sampler/LOD state from its raster and filterAddressing. */
static void _rwGameCubeTextureSetLOD(RwTexture* texture, float lodBias, int biasClamp, int edgeLod,
                                     unsigned int maxAniso, int name) {
    RwRaster* raster;
    _rwDlTextureExt* texExt;
    RwGameCubeRasterExtension* rasExt;
    int format;
    GXTexFilter minTexFilter;
    GXTexFilter magTexFilter;

    texExt = TEXTUREEXTFROMTEXTURE(texture);
    raster = RwTextureGetRaster(texture);
    rasExt = RASTEREXTFROMRASTER(RwRasterGetParent(raster));
    format = RwRasterGetFormat(raster);

    if (format & PALETTEFORMATS) {
        unsigned int tlutName;

        if (texExt->flags & rwDLTEXTUREEXTPRELOADED) {
            tlutName = GXGetTexObjTlut(&texExt->texObj);
        } else {
            tlutName = name;
        }

        GXInitTexObjCI(
            &texExt->texObj, rasExt->pixels, (u16)raster->width, (u16)raster->height,
            (GXCITexFmt)rasExt->format,
            _RwDlAddressConvTable[(texture->filterAddressing & rwTEXTUREADDRESSINGUMASK) >> 8],
            _RwDlAddressConvTable[(texture->filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12],
            (format & rwRASTERFORMATMIPMAP) ? GX_TRUE : GX_FALSE, tlutName);

        if ((RwTextureFilterMode)(texture->filterAddressing & rwTEXTUREFILTERMODEMASK) ==
                rwFILTERLINEARMIPLINEAR ||
            (RwTextureFilterMode)(texture->filterAddressing & rwTEXTUREFILTERMODEMASK) ==
                rwFILTERLINEARMIPNEAREST) {
            minTexFilter = _RwDlFilterModeConvTable[rwFILTERMIPLINEAR].min;
            magTexFilter = _RwDlFilterModeConvTable[rwFILTERMIPLINEAR].mag;
        } else {
            minTexFilter =
                _RwDlFilterModeConvTable[(RwTextureFilterMode)(texture->filterAddressing &
                                                               rwTEXTUREFILTERMODEMASK)]
                    .min;
            magTexFilter =
                _RwDlFilterModeConvTable[(RwTextureFilterMode)(texture->filterAddressing &
                                                               rwTEXTUREFILTERMODEMASK)]
                    .mag;
        }
    } else {
        GXInitTexObj(
            &texExt->texObj, rasExt->pixels, (u16)raster->width, (u16)raster->height,
            (GXTexFmt)rasExt->format,
            _RwDlAddressConvTable[(texture->filterAddressing & rwTEXTUREADDRESSINGUMASK) >> 8],
            _RwDlAddressConvTable[(texture->filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12],
            (format & rwRASTERFORMATMIPMAP) ? GX_TRUE : GX_FALSE);

        minTexFilter =
            _RwDlFilterModeConvTable[(RwTextureFilterMode)(texture->filterAddressing &
                                                           rwTEXTUREFILTERMODEMASK)]
                .min;
        magTexFilter =
            _RwDlFilterModeConvTable[(RwTextureFilterMode)(texture->filterAddressing &
                                                           rwTEXTUREFILTERMODEMASK)]
                .mag;
    }

    GXInitTexObjLOD(&texExt->texObj, minTexFilter, magTexFilter, 0.0f, (RwReal)rasExt->maxLOD,
                    lodBias, (GXBool)biasClamp, (GXBool)edgeLod, (GXAnisotropy)maxAniso);

    texExt->flags = ((texExt->flags & ~TEXFILTERADDRESSMASK) |
                     (texture->filterAddressing & TEXFILTERADDRESSMASK)) &
                    ~rwDLTEXTUREEXTNOTEXOBJ;
} // 0x8033FDA4

/* Binds a texture (or white fallback when NULL) to the GX texture map stage `index`. */
void _rwDlTextureSet(RwTexture* texture, int index) {
    RwRaster* raster;
    RwGameCubeRasterExtension* rasExt;
    _rwDlTextureExt* texExt;

    if (texture == NULL) {
        texture = _RwDlTexture;
        _rwDlTextureSetRaster(texture, _RwDlRasterWhite, 0);
    }

    raster = RwTextureGetRaster(texture);
    rasExt = RASTEREXTFROMRASTER(RwRasterGetParent(raster));
    texExt = TEXTUREEXTFROMTEXTURE(texture);

    rasExt->token = _RwDlTokenCurrent;

    if (RwRasterGetFormat(raster) & PALETTEFORMATS) {
        if (texExt->flags & rwDLTEXTUREEXTNOTEXOBJ) {
            _rwGameCubeTextureSetLOD(texture, 0.0f, TRUE, TRUE, GX_ANISO_1, index);
        } else if ((texture->filterAddressing & TEXFILTERADDRESSMASK) !=
                   (texExt->flags & TEXFILTERADDRESSMASK)) {
            _rwGameCubeTextureSetLOD(texture, GXGetTexObjLODBias(&texExt->texObj),
                                     GXGetTexObjBiasClamp(&texExt->texObj),
                                     GXGetTexObjEdgeLOD(&texExt->texObj),
                                     GXGetTexObjMaxAniso(&texExt->texObj), index);
        } else if (!(texExt->flags & rwDLTEXTUREEXTPRELOADED) &&
                   (unsigned int)index != GXGetTexObjTlut(&texExt->texObj)) {
            _rwGameCubeTextureSetLOD(texture, GXGetTexObjLODBias(&texExt->texObj),
                                     GXGetTexObjBiasClamp(&texExt->texObj),
                                     GXGetTexObjEdgeLOD(&texExt->texObj),
                                     GXGetTexObjMaxAniso(&texExt->texObj), index);
        }

        if (!(texExt->flags & rwDLTEXTUREEXTPRELOADED)) {
            GXLoadTlut(&rasExt->tlutObj, index);
        }
    } else {
        if (texExt->flags & rwDLTEXTUREEXTNOTEXOBJ) {
            _rwGameCubeTextureSetLOD(texture, 0.0f, TRUE, TRUE, GX_ANISO_1, 0);
        } else if ((texture->filterAddressing & TEXFILTERADDRESSMASK) !=
                   (texExt->flags & TEXFILTERADDRESSMASK)) {
            _rwGameCubeTextureSetLOD(texture, GXGetTexObjLODBias(&texExt->texObj),
                                     GXGetTexObjBiasClamp(&texExt->texObj),
                                     GXGetTexObjEdgeLOD(&texExt->texObj),
                                     GXGetTexObjMaxAniso(&texExt->texObj), 0);
        }
    }

    if (!(texExt->flags & rwDLTEXTUREEXTPRELOADED)) {
        GXLoadTexObj(&texExt->texObj, (GXTexMapID)index);
    } else {
        GXLoadTexObjPreLoaded(&texExt->texObj, (GXTexRegion*)rasExt->region, (GXTexMapID)index);
    }

    _RwDlTextureCache[index] = texture;
} // 0x8033FF6C

/* Sets the texture's LOD bias, bias clamp, edge LOD and maximum anisotropy. */
void RwGameCubeTextureSetLOD(RwTexture* texture, RwReal lodBias, RwUInt32 biasClamp,
                             RwUInt32 edgeLod, RwUInt32 maxAniso) {
    _rwGameCubeTextureSetLOD(texture, lodBias, biasClamp, edgeLod, maxAniso, 0);
} // 0x803401A8
