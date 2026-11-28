// Reference: SHSM src/rwsdk/world/gcmorph.c
// Unit name and boundary: Gormiti link map (RPworld.a gcmorph)
// Names, parameters and locals: Gormiti DWARF (Final and Debug builds)
/*
 * gcmorph.c: the GameCube morph target interpolation. Interpolates vertex positions and normals
 * between two morph targets into an instanced vertex buffer using paired-single GQR6 quantisation.
 */
#include <revolution/gx/GXGeometry.h>
#include <revolution/os/OSCache.h>
#include <libs/Spirit/Graphics/plugin/world/bageomet.h>
#include <libs/Spirit/Graphics/plugin/world/baclump.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/vtxfmt.h>
#include <libs/Spirit/Graphics/plugin/world/rpplugin.h>

static void _rwDlV3dInterp(void* dst, void* src1, void* src2, float* scale, int count, unsigned int inSize,
                           unsigned int outSize, int outSkip);

/*
 * ==================== _rwDlV3dInterpPosGQRSetup ====================
 * Sets GQR6 to store interpolated positions in the geometry's position format, and returns the
 * size in bytes of one stored component (floats when the geometry has no vertex format).
 */
// ASM-HELPER: GQR6 (mtspr only), C cannot name the paired-single quantisation register; a function of its own in the Debug build.
static void _rwDlV3dInterpPosGQRSetup(RpGameCubeVtxFmt* fmt, unsigned int* outSize) {
    register unsigned int gqr = 0;

    if (fmt != NULL) {
        static unsigned char vtxFmtTypeConvTable[5] = { 4, 6, 5, 7, 0 };
        static unsigned char vtxFmtSizeConvTable[5] = { 1, 1, 2, 2, 4 };

        gqr = (fmt->posFrac << 8) | vtxFmtTypeConvTable[fmt->pos];
        *outSize = vtxFmtSizeConvTable[fmt->pos];
    } else {
        *outSize = 4;
    }

    asm {
        mtspr GQR6, gqr
    }
} // no copy in retail (inlined)

/*
 * ==================== _rwDlV3dInterpNormGQRSetup ====================
 * Sets GQR6 to store interpolated normals in the geometry's normal format, and returns the size
 * in bytes of one stored component and the bytes to skip after each normal (the binormal and
 * tangent of an NBT format).
 */
// ASM-HELPER: GQR6 (mtspr only), C cannot name the paired-single quantisation register; a function of its own in the Debug build.
static void _rwDlV3dInterpNormGQRSetup(RpGameCubeVtxFmt* fmt, unsigned int* outSize, int* outSkip) {
    register unsigned int gqr = 0;

    if (fmt != NULL) {
        unsigned char vtxFmtTypeConvTable[5] = { 4, 6, 5, 7, 0 };
        unsigned char vtxFmtSizeConvTable[5] = { 1, 1, 2, 2, 4 };
        unsigned char vtxFmtNormConvTable[5] = { 0, 6, 0, 14, 0 };

        gqr = (vtxFmtNormConvTable[fmt->norm] << 8) | vtxFmtTypeConvTable[fmt->norm];
        *outSize = vtxFmtSizeConvTable[fmt->norm];
        *outSkip = (fmt->nbt != 0) ? *outSize * 6 : 0;
    } else {
        *outSize = 4;
        *outSkip = 0;
    }

    asm {
        mtspr GQR6, gqr
    }
} // no copy in retail (inlined)

/*
 * ==================== _rxGCInstanceMorphUpdate ====================
 * Updates a morphing geometry's vertex buffer for the given interpolator's start/end morph
 * targets and blend factor, then flushes the updated buffers and invalidates the vertex cache.
 */
void _rxGCInstanceMorphUpdate(RpGeometry* geometry, RxGameCubeVertexBuffer* vbHeader, RpInterpolator* interp) {
    unsigned int size;
    int skip;
    int startMT;
    int endMT;
    float scale;
    void* dstPos;
    RpMorphTarget* morphTarget1;
    RpMorphTarget* morphTarget2;
    void* srcPos1;
    void* srcPos2;

    dstPos = vbHeader->attr[0].array;
    startMT = interp->startMorphTarget;
    endMT = interp->endMorphTarget;
    morphTarget1 = &geometry->morphTarget[startMT];
    morphTarget2 = &geometry->morphTarget[endMT];
    scale = interp->recipTime * interp->position;

    _rwDlV3dInterpPosGQRSetup(RpGeometryGetGameCubeVtxFmt(geometry), &size);
    srcPos1 = morphTarget1->verts;
    srcPos2 = morphTarget2->verts;
    _rwDlV3dInterp(dstPos, srcPos1, srcPos2, &scale, geometry->numVertices, 4, size, 0);
    DCFlushRange(vbHeader->attr[0].array, geometry->numVertices * (size * 3));

    if (geometry->flags & rpGEOMETRYNORMALS) {
        void* dstNormals = vbHeader->attr[1].array;

        _rwDlV3dInterpNormGQRSetup(RpGeometryGetGameCubeVtxFmt(geometry), &size, &skip);
        _rwDlV3dInterp(dstNormals, morphTarget1->normals, morphTarget2->normals, &scale, geometry->numVertices, 4,
                       size, skip);
        DCFlushRange(vbHeader->attr[1].array, geometry->numVertices * (size * 3 + skip));
    }

    GXInvalidateVtxCache();
} // 0x80316FA0

/* Interpolates between two arrays of vectors; empty in this build. */
#pragma dont_inline on
static void _rwDlV3dInterp(void* dst, void* src1, void* src2, float* scale, int count, unsigned int inSize,
                           unsigned int outSize, int outSkip) {
} // 0x80317158
#pragma dont_inline reset
