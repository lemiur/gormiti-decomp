// Reference: SHSM src/rwsdk/src/baraster.c
// Reference: tgsm/pbg src/rwsdk/src/baraster.c
/*
 * baraster.c: RenderWare rasters. A raster's pixels live in the device driver, so each function
 * here hands the work to one of the driver's standard functions; the raster module's free list
 * hands out the raster structures. RwRasterRender and RwRasterRenderFast have no copy in retail
 * (dead-stripped). RwRasterClear, RwRasterPushContext, RwRasterPopContext and RwRasterSubRaster
 * (no copy in SHSM's link) are reconstructed from this game's target and its DWARF.
 */
#include <string.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badebug.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamemory.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/baresour.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/batkreg.h>

/* The free list of rasters; RwFreeListCreateAndPreallocateSpace builds it in place here. */
static RwFreeList _rwRasterFreeList;

/* The raster module's registration (offset of its globals in the engine instance). */
static RwModuleInfo rasterModule;

/* Rasters per free-list block, and blocks allocated when the module opens. */
static RwInt32 _rwRasterFreeListBlockSize = 128;
static RwInt32 _rwRasterFreeListPreallocBlocks = 1;

/* The number of entries of the raster context stack. */
#define rwRASTERCONTEXTSTACKSIZE 10

/*
 * The raster module's globals: the stack of rasters being rendered to (its bottom entry is the
 * dummy raster) and the raster free list. RWRASTERGLOBAL is invented.
 */
typedef struct rwRasterGlobals {
    RwRaster* rasterStack[rwRASTERCONTEXTSTACKSIZE];  /* 0x0 */
    RwInt32 rasterSP;                                 /* 0x28: the top of rasterStack */
    RwRaster dummyRaster;                             /* 0x2C */
    RwFreeList* rasterFreeList;                       /* 0x60 */
} rwRasterGlobals;

#define RWRASTERGLOBAL(var) \
    (RWPLUGINOFFSET(rwRasterGlobals, RwEngineInstance, rasterModule.globalsOffset)->var)

/* The plugins registered with rasters: none yet, so a raster is just an RwRaster. */
RwPluginRegistry rasterTKList = {
    sizeof(RwRaster),
    sizeof(RwRaster),
    0,
    0,
    NULL,
    NULL,
};

/* Unlocks the raster's pixels. */
RwRaster* RwRasterUnlock(RwRaster* raster) {
    RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERUNLOCK])(NULL, raster, 0);
    return raster;
} // 0x80330228

/* Clears the raster being rendered to (the top of the context stack) to pixelValue. */
RwBool RwRasterClear(RwInt32 pixelValue) {
    RwBool result = (RWRASTERGLOBAL(rasterSP) > 0);

    if (result) {
        RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERCLEAR])(NULL, NULL, pixelValue);
    } else {
        RWERROR((E_RW_RASTERSTACKEMPTY));
    }

    return result;
} // 0x80330270

/* Unlocks the raster's palette. */
RwRaster* RwRasterUnlockPalette(RwRaster* raster) {
    RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERUNLOCKPALETTE])(NULL, raster, 0);
    raster->privateFlags &= ~rwRASTERPALETTELOCKED;
    return raster;
} // 0x803302F4

/* Destroys the raster: its plugin data, the driver's raster and the structure. */
RwBool RwRasterDestroy(RwRaster* raster) {
    _rwPluginRegistryDeInitObject(&rasterTKList, raster);
    RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERDESTROY])(NULL, raster, 0);
    RwFreeListFree(RWRASTERGLOBAL(rasterFreeList), raster);
    return TRUE;
} // 0x80330348

/* Makes raster the one rendered to, pushing it on the raster context stack. */
RwRaster* RwRasterPushContext(RwRaster* raster) {
    if (RWSRCGLOBAL(stdFunc[rwSTANDARDSETRASTERCONTEXT])(NULL, raster, 0)) {
        RwInt32 top = ++RWRASTERGLOBAL(rasterSP);

        RWRASTERGLOBAL(rasterStack[top]) = raster;
        return raster;
    }

    return NULL;
} // 0x803303C0

/* Registers a plugin with rasters; returns the offset of its data in a raster. */
RwInt32 RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                               RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(&rasterTKList, size, pluginID, constructCB, destructCB,
                                      copyCB);
} // 0x80330444

/* Locks the raster's palette; returns the palette, or NULL when it cannot be locked. */
RwUInt8* RwRasterLockPalette(RwRaster* raster, RwInt32 lockMode) {
    RwUInt8* palette;

    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERLOCKPALETTE])(&palette, raster, lockMode)) {
        return palette;
    }
    return NULL;
} // 0x80330474

/*
 * Pops the raster context stack: the raster below becomes the one rendered to; returns the popped
 * raster, or NULL if the driver refuses the new one. The Final DWARF keeps top and raster only; the
 * Debug build also lists SetRasterContextFunc and StackTop, which the optimiser drops here.
 */
RwRaster* RwRasterPopContext(void) {
    RwInt32 top;
    RwRaster* raster;
    RwStandardFunc SetRasterContextFunc;
    RwRaster* StackTop;

    top = RWRASTERGLOBAL(rasterSP)--;
    raster = RWRASTERGLOBAL(rasterStack[top]);

    SetRasterContextFunc = RWSRCGLOBAL(stdFunc[rwSTANDARDSETRASTERCONTEXT]);
    top = RWRASTERGLOBAL(rasterSP);
    StackTop = RWRASTERGLOBAL(rasterStack[top]);

    if (SetRasterContextFunc(NULL, StackTop, 0)) {
        return raster;
    }

    return NULL;
} // 0x803304C4

/* The number of mip levels of the raster: 1 without mipmaps, -1 when the driver cannot tell. */
RwInt32 RwRasterGetNumLevels(RwRaster* raster) {
    RwInt32 numLevels;

    if (!(RwRasterGetFormat(raster) & rwRASTERFORMATMIPMAP)) {
        return 1;
    }

    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERGETMIPLEVELS])(&numLevels, raster, 0)) {
        return numLevels;
    }
    return -1;
} // 0x80330548

/* Shows the camera raster on the device dev, after purging the resource arena. */
RwRaster* RwRasterShowRaster(RwRaster* raster, void* dev, RwUInt32 flags) {
    RwStandardFunc showRaster = RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERSHOWRASTER]);

    _rwResourcesPurge();

    if (showRaster(raster, dev, flags)) {
        return raster;
    }
    return NULL;
} // 0x803305A8

/*
 * Makes subRaster (created without pixels of its own) the rect of raster: it takes the rect's size and
 * position, and shares raster's pixels through the driver.
 */
RwRaster* RwRasterSubRaster(RwRaster* subRaster, RwRaster* raster, RwRect* rect) {
    if (!(subRaster->cFlags & rwRASTERDONTALLOCATE)) {
        return NULL;
    }

    subRaster->width = rect->w;
    subRaster->height = rect->h;
    subRaster->nOffsetX = raster->nOffsetX + (RwInt16)rect->x;
    subRaster->nOffsetY = raster->nOffsetY + (RwInt16)rect->y;

    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERSUBRASTER])(subRaster, raster, 0)) {
        subRaster->parent = raster->parent;
        return subRaster;
    }

    return NULL;
} // 0x80330628

/*
 * Creates a raster of width x height pixels at depth bits per pixel; flags is the raster type
 * and format. Returns NULL when the driver cannot create it.
 */
RwRaster* RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags) {
    RwStandardFunc rasterCreate;
    RwRaster* raster;

    raster = (RwRaster*)RwFreeListAlloc(RWRASTERGLOBAL(rasterFreeList),
                                        rwMEMHINTDUR_EVENT | rwID_RASTERMODULE);
    if (raster != NULL) {
        rasterCreate = RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERCREATE]);
        raster->privateFlags = 0;
        raster->cFlags = 0;
        raster->width = width;
        raster->height = height;
        raster->nOffsetX = 0;
        raster->nOffsetY = 0;
        raster->depth = depth;
        raster->parent = raster;
        raster->cpPixels = NULL;
        raster->palette = NULL;

        if (!rasterCreate(NULL, raster, flags)) {
            RwFreeListFree(RWRASTERGLOBAL(rasterFreeList), raster);
            return NULL;
        }

        _rwPluginRegistryInitObject(&rasterTKList, raster);

        return raster;
    }

    return NULL;
} // 0x803306D8

/* Locks the pixels of the raster's mip level level; returns them, or NULL when they cannot be locked. */
RwUInt8* RwRasterLock(RwRaster* raster, RwUInt8 level, RwInt32 lockMode) {
    RwUInt8* pixels;

    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERLOCK])(&pixels, raster,
                                                   lockMode + ((RwInt32)level << 8))) {
        return pixels;
    }
    return NULL;
} // 0x803307D0

/* Closes the raster module: destroys the raster free list. */
void* _rwRasterClose(void* instance, RwInt32 offset, RwInt32 size) {
    if (RWRASTERGLOBAL(rasterFreeList) != NULL) {
        RwFreeListDestroy(RWRASTERGLOBAL(rasterFreeList));
        RWRASTERGLOBAL(rasterFreeList) = NULL;
    }

    rasterModule.numInstances--;

    return instance;
} // 0x80330824

/*
 * Opens the raster module: sets up the dummy raster at the bottom of the raster context stack
 * and creates the raster free list.
 */
void* _rwRasterOpen(void* instance, RwInt32 offset, RwInt32 size) {
    rasterModule.globalsOffset = offset;

    memset(&RWRASTERGLOBAL(dummyRaster), 0, sizeof(RwRaster));
    RWRASTERGLOBAL(dummyRaster).width = 0;
    RWRASTERGLOBAL(dummyRaster).height = 0;
    RWRASTERGLOBAL(dummyRaster).depth = 0;
    RWRASTERGLOBAL(dummyRaster).cFlags = rwRASTERDONTALLOCATE;
    RWRASTERGLOBAL(dummyRaster).cpPixels = NULL;
    RWRASTERGLOBAL(dummyRaster).palette = NULL;
    RWRASTERGLOBAL(dummyRaster).cType = rwRASTERTYPENORMAL;
    RWRASTERGLOBAL(rasterSP) = 0;
    RWRASTERGLOBAL(rasterStack[0]) = &RWRASTERGLOBAL(dummyRaster);

    RWRASTERGLOBAL(rasterFreeList) = RwFreeListCreateAndPreallocateSpace(
        rasterTKList.sizeOfStruct, _rwRasterFreeListBlockSize, sizeof(RwUInt32),
        _rwRasterFreeListPreallocBlocks, &_rwRasterFreeList, rwMEMHINTDUR_GLOBAL | rwID_RASTERMODULE);
    if (RWRASTERGLOBAL(rasterFreeList) == NULL) {
        return NULL;
    }

    rasterModule.numInstances++;

    return instance;
} // 0x80330890
