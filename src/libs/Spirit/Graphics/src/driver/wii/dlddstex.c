// Unit name and boundary: Gormiti link map (RwCore.a dlddstex); path: Gormiti DWARF (src/driver/wii/dlddstex.c)
// Names, parameters, locals and layouts: Gormiti DWARF (dlddstex.c)
// Parked (NonMatching): _rwDlDXTTextureRead differs by one scheduling tie in the pixel-index loop (retail issues short2's last or before the sth of the swapped short1; wall.exe: register/schedule, proved equivalent). Statement shape follows the Debug build (stores, then in-place byte swaps).
/*
 * dlddstex.c: reads a DXT1 DDS file into a GameCube/Wii CMPR raster and wraps it in an
 * RwTexture. Swizzles the 4x4 DXT1 blocks into 8x8 CMPR tiles, converts the 16-bit RGB565
 * endpoints to big-endian, and reverses the 2-bit pixel indices within each row.
 */
#include <revolution/gx/GXEnum.h>
#include <libs/Spirit/Graphics/src/RwCore/baimage.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/batextur.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/babinary.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamemory.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bastream.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/rwstring.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlddstex.h>
#include <libs/Spirit/Graphics/src/driver/wii/dlraster.h>
#include <string.h>

/* DDS header flags (Microsoft DDS). */
#define DDSD_CAPS        0x00000001
#define DDSD_HEIGHT      0x00000002
#define DDSD_WIDTH       0x00000004
#define DDSD_PIXELFORMAT 0x00001000
#define DDSD_MIPMAPCOUNT 0x00020000
#define DDSD_REQUIRED    (DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT)

/* DDS pixel format flags and FourCC codes (byte-swapped as read by RwStreamReadInt32). */
#define DDPF_FOURCC      0x00000004
#define DDS_FOURCC_DXT1  0x31545844
#define DDS_FOURCC_DXT1_ALT 0x0C

typedef struct DDS_PIXELFORMAT {
    unsigned int dwSize;        /* 0x00 */
    unsigned int dwFlags;       /* 0x04 */
    unsigned int dwFourCC;      /* 0x08 */
    unsigned int dwRGBBitCount; /* 0x0C */
    unsigned int dwRBitMask;    /* 0x10 */
    unsigned int dwGBitMask;    /* 0x14 */
    unsigned int dwBBitMask;    /* 0x18 */
    unsigned int dwABitMask;    /* 0x1C */
} DDS_PIXELFORMAT;

typedef struct DDS_HEADER {
    unsigned int dwSize;              /* 0x00 */
    unsigned int dwHeaderFlags;       /* 0x04 */
    unsigned int dwHeight;            /* 0x08 */
    unsigned int dwWidth;             /* 0x0C */
    unsigned int dwPitchOrLinearSize; /* 0x10 */
    unsigned int dwDepth;             /* 0x14 */
    unsigned int dwMipMapCount;       /* 0x18 */
    unsigned int dwReserved1[11];     /* 0x1C */
    DDS_PIXELFORMAT ddspf;            /* 0x48 */
    unsigned int dwSurfaceFlags;      /* 0x68 */
    unsigned int dwCubemapFlags;      /* 0x6C */
    unsigned int dwReserved2[3];      /* 0x70 */
} DDS_HEADER;

typedef struct _rwDlDXTColBlock {
    unsigned short col0;   /* 0x00 */
    unsigned short col1;   /* 0x02 */
    unsigned char row[4];  /* 0x04 */
} _rwDlDXTColBlock;

/* Swaps bytes of every 16-bit element spaced 8 bytes apart (one field per CMPR block). */
#define SWAP_CMPR_ENDPOINTS(_ptr, _count)               \
    {                                                   \
        unsigned short* _mem = (unsigned short*)(_ptr); \
        int _i = (_count);                              \
        while (_i--) {                                  \
            *_mem = (*_mem >> 8) | (*_mem << 8);        \
            _mem += 4;                                  \
        }                                               \
    }

/* Masks for reversing the four 2-bit pixel indices in each byte of a DXT1 row pair. */
#define CMPR_PIX0_MASK 0x0003
#define CMPR_PIX1_MASK 0x000C
#define CMPR_PIX2_MASK 0x0030
#define CMPR_PIX3_MASK 0x00C0
#define CMPR_PIX4_MASK 0x0300
#define CMPR_PIX5_MASK 0x0C00
#define CMPR_PIX6_MASK 0x3000
#define CMPR_PIX7_MASK 0xC000

/* Returns 1 if any 4x4 CMPR block in the mip level uses the transparent index (3). */
static unsigned int _rwDlDXT1HasAlpha(_rwDlDXTColBlock* block, int width, int height) {
    int totalBlocks;

    totalBlocks = ((width >> 2) ? (width >> 2) : 1) * ((height >> 2) ? (height >> 2) : 1);

    while (totalBlocks--) {
        if (block->col0 <= block->col1) {
            int i;
            int j;
            int pixelsX = (width > 4) ? 4 : width;
            int pixelsY = (height > 4) ? 4 : height;

            for (j = 0; j < pixelsY; j++) {
                for (i = 0; i < pixelsX; i++) {
                    int shift = i * 2;

                    if (((block->row[j] >> shift) & 3) == 3) {
                        return 1;
                    }
                }
            }
        }
        block++;
    }

    return 0;
} // 0x8033980C

/* Opens a .dds file from fullPathName, converts DXT1 blocks to CMPR, and creates an RwTexture. */
static RwTexture* _rwDlDXTTextureRead(char* name, char* fullPathName) {
    RwStream* stream;
    RwRaster* raster;
    RwTexture* texture;
    RwGameCubeRasterExtension* rasExt;
    unsigned char magic[4];
    DDS_HEADER header;
    int mipMapped;
    unsigned int size;
    int i;

    stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, fullPathName);
    if (!stream) {
        return NULL;
    }

    size = sizeof(magic);
    if (RwStreamRead(stream, magic, size) != size) {
        RwStreamClose(stream, NULL);
        return NULL;
    }

    if (magic[0] != 'D' || magic[1] != 'D' || magic[2] != 'S' || magic[3] != ' ') {
        RwStreamClose(stream, NULL);
        return NULL;
    }

    size = sizeof(header);
    if (!RwStreamReadInt32(stream, (RwInt32*)&header, size)) {
        RwStreamClose(stream, NULL);
        return NULL;
    }

    if (!(header.dwHeaderFlags & DDSD_REQUIRED)) {
        RwStreamClose(stream, NULL);
        return NULL;
    }

    mipMapped = (header.dwHeaderFlags & DDSD_MIPMAPCOUNT) ? rwRASTERFORMATMIPMAP : 0;
    if (header.ddspf.dwFlags != DDPF_FOURCC) {
        RwStreamClose(stream, NULL);
        return NULL;
    }

    raster = RwRasterCreate(header.dwWidth, header.dwHeight, 4,
                            rwRASTERTYPETEXTURE | rwRASTERDONTALLOCATE | mipMapped);
    if (!raster) {
        RwStreamClose(stream, NULL);
        return NULL;
    }

    rasExt = RASTEREXTFROMRASTER(raster);
    if (header.ddspf.dwFourCC == DDS_FOURCC_DXT1_ALT || header.ddspf.dwFourCC == DDS_FOURCC_DXT1) {
        rasExt->format = GX_TF_CMPR;
    } else {
        RwRasterDestroy(raster);
        RwStreamClose(stream, NULL);
        return NULL;
    }

    if ((header.dwHeaderFlags & DDSD_MIPMAPCOUNT) && header.dwMipMapCount) {
        if (!_rwDlTextureRasterCreate(raster, header.dwMipMapCount)) {
            RwRasterDestroy(raster);
            RwStreamClose(stream, NULL);
            return NULL;
        }
    } else {
        if (!_rwDlTextureRasterCreate(raster, 1)) {
            RwRasterDestroy(raster);
            RwStreamClose(stream, NULL);
            return NULL;
        }
    }

    raster->cFlags &= ~rwRASTERDONTALLOCATE;

    for (i = 0; i < RwRasterGetNumLevels(raster); i++) {
        unsigned int size;
        int tilesX;
        int tilesY;
        int width;
        int height;
        int x;
        int y;
        unsigned char* tmpBuffer;
        unsigned char* pixels;

        width = raster->width >> i;
        height = raster->height >> i;
        width = (width < 4) ? 4 : width;
        height = (height < 4) ? 4 : height;

        size = (width * height) >> 1;
        tmpBuffer = (unsigned char*)RwMalloc(size, rwMEMHINTDUR_FUNCTION | rwID_IMAGE);
        if (RwStreamRead(stream, tmpBuffer, size) != size) {
            RwRasterUnlock(raster);
            RwRasterDestroy(raster);
            RwStreamClose(stream, NULL);
            return NULL;
        }

        pixels = RwRasterLock(raster, i, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

        tilesX = raster->width >> 3;
        tilesY = raster->height >> 3;

        tilesX = (tilesX > 0) ? tilesX : 1;
        tilesY = (tilesY > 0) ? tilesY : 1;

        for (y = 0; y < tilesY; y++) {
            unsigned char* srcPixels;
            unsigned char* dstPixels;

            if (raster->width > 4) {
                srcPixels = tmpBuffer + y * tilesX * 32;
            } else {
                srcPixels = tmpBuffer + y * tilesX * 16;
            }
            dstPixels = pixels + y * tilesX * 32;

            for (x = 0; x < tilesX; x++) {
                if (raster->width > 4) {
                    memcpy(dstPixels, srcPixels, 16);
                    dstPixels += 16;
                } else {
                    memcpy(dstPixels, srcPixels, 8);
                    dstPixels += 16;
                }

                if (raster->height > 4) {
                    if (raster->width > 4) {
                        memcpy(dstPixels, srcPixels + tilesX * 16, 16);
                        dstPixels += 16;
                    } else {
                        memcpy(dstPixels, srcPixels + 8, 8);
                        dstPixels += 16;
                    }
                } else {
                    dstPixels += 16;
                }

                srcPixels += 16;
            }
        }

        RwFree(tmpBuffer);

        width = (width < 8) ? 8 : width;
        height = (height < 8) ? 8 : height;

        size = (width * height) >> 1;

        SWAP_CMPR_ENDPOINTS(pixels, size >> 3);
        SWAP_CMPR_ENDPOINTS(pixels + 2, size >> 3);

        if (!(rasExt->flags & rwGAMECUBERASTERALPHA)) {
            rasExt->flags |= _rwDlDXT1HasAlpha((_rwDlDXTColBlock*)pixels, raster->width, raster->height);
        }

        while (size != 0) {
            unsigned short short1;
            unsigned short short2;

            short1 = *(unsigned short*)(pixels + 4);
            /* Reverse the 2-bit pixel indices within each byte. */
            short1 = ((short1 << 14) & CMPR_PIX7_MASK) | ((short1 << 10) & CMPR_PIX6_MASK) |
                     ((short1 << 6) & CMPR_PIX5_MASK) | ((short1 << 2) & CMPR_PIX4_MASK) |
                     ((short1 >> 2) & CMPR_PIX3_MASK) | ((short1 >> 6) & CMPR_PIX2_MASK) |
                     ((short1 >> 10) & CMPR_PIX1_MASK) | ((short1 >> 14) & CMPR_PIX0_MASK);
            *(unsigned short*)(pixels + 4) = short1;

            short2 = *(unsigned short*)(pixels + 6);
            short2 = ((short2 << 14) & CMPR_PIX7_MASK) | ((short2 << 10) & CMPR_PIX6_MASK) |
                     ((short2 << 6) & CMPR_PIX5_MASK) | ((short2 << 2) & CMPR_PIX4_MASK) |
                     ((short2 >> 2) & CMPR_PIX3_MASK) | ((short2 >> 6) & CMPR_PIX2_MASK) |
                     ((short2 >> 10) & CMPR_PIX1_MASK) | ((short2 >> 14) & CMPR_PIX0_MASK);
            *(unsigned short*)(pixels + 6) = short2;

            /* Then swap the two row bytes of each word in place. */
            *(unsigned short*)(pixels + 4) = (*(unsigned short*)(pixels + 4) >> 8) |
                                             (*(unsigned short*)(pixels + 4) << 8);
            *(unsigned short*)(pixels + 6) = (*(unsigned short*)(pixels + 6) >> 8) |
                                             (*(unsigned short*)(pixels + 6) << 8);

            pixels += 8;
            size -= 8;
        }

        RwRasterUnlock(raster);
    }

    RwStreamClose(stream, NULL);
    texture = RwTextureCreate(raster);
    if (!texture) {
        RwRasterDestroy(raster);
        return NULL;
    }

    RwTextureSetName(texture, name);
    return texture;
} // 0x803398C8

/* Searches the image path for <name>.dds and loads it as a GameCube/Wii CMPR texture. */
RwTexture* RwGameCubeDDSTextureRead(char* name) {
    char fullPathName[256];
    char* pathElement;
    RwTexture* texture;

    pathElement = RwImageGetPath();

    if (_rwpathisabsolute(name) == TRUE || !pathElement || !(*pathElement)) {
        char* curChar = name + rwstrlen(name);
        while (*(--curChar) != '\\') {
        }
        rwstrcpy(fullPathName, name);
        rwstrcat(fullPathName, ".dds");
        return _rwDlDXTTextureRead(curChar + 1, fullPathName);
    } else {
        while (pathElement && *pathElement) {
            char* nextPathElement = rwstrchr(pathElement, ';');
            int pathElementLength;

            if ((nextPathElement = rwstrchr(pathElement, ';')) != NULL) {
                pathElementLength = (int)(nextPathElement - pathElement);
                nextPathElement++;
            } else {
                pathElementLength = (int)rwstrlen(pathElement);
            }

            memcpy(fullPathName, pathElement, pathElementLength);
            rwstrcpy(fullPathName + pathElementLength, name);
            rwstrcat(fullPathName, ".dds");

            texture = _rwDlDXTTextureRead(name, fullPathName);
            if (texture) {
                return texture;
            }

            pathElement = nextPathElement;
        }
    }

    return NULL;
} // 0x80339F90
