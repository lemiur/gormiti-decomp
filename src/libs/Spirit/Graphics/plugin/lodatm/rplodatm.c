// Unit name and boundary: Gormiti link map and DWARF (RpLodatm.a rplodatm.obj)
// Names, parameters, locals and statement order: Gormiti DWARF (RpLodatm.a rplodatm.obj), Final and Debug builds.
// Inlined helpers (LODAtomicDefaultLODZero, LODAtomicSelectLOD, LODAtomicHookRender, LODAtomicUnHookRender,
// LODAtomicInitCache, LODAtomicNewCache, LODAtomicCopyCache, LODAtomicDestroyCache): Gormiti Debug build
// (functions there; inlined into their callers in Final).
/*
 * rplodatm.c: the RpLODAtomic plugin. Attaches up to 10 level-of-detail geometries to an
 * RpAtomic via a cached plugin extension, hooks the atomic's render callback to select and swap
 * the active geometry per frame based on a LOD selection callback, and streams the cache and its
 * geometries.
 */
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/babinary.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bavector.h>
#include <libs/Spirit/Graphics/src/RwCore/baframe.h>
#include <libs/Spirit/Graphics/src/RwCore/bacamera.h>
#include <libs/Spirit/Graphics/plugin/lodatm/rplodatm.h>

/* The library linked here was built from an SDK build whose RWBUILDNUMBER was 0x55 (the core's is 0x65). */
#undef RWBUILDNUMBER
#define RWBUILDNUMBER 0x55

/* The plugin's globals: engine/atomic extension offsets, camera and cache free list. */
_rpLODAtomicGlobalVars RpLODAtomicGlobals;

/* The LOD cache free list and its sizing parameters. */
static RwFreeList _rpLODAtomicCacheFreeList;
static RwInt32 _rpLODAtomicCacheFreeListBlockSize = 60;
static RwInt32 _rpLODAtomicCacheFreeListPreallocBlocks = 1;

static RwInt32 LODAtomicCallBackSelectLOD(RpAtomic* atomic, void* data);
static RpAtomic* LODAtomicCallBackRender(RpAtomic* atomic);

/*
 * ==================== LODAtomicDefaultLODZero ====================
 * Sets LOD slot 0 to the atomic's current geometry when a cache is first created (inlined).
 */
static inline RpAtomic* LODAtomicDefaultLODZero(RpAtomic* atomic,
                                                _rpLODAtomicCache* rpLODAtomicCache) {
    RpAtomic* result = NULL;
    RpGeometry* geom;

    if (rpLODAtomicCache != NULL) {
        geom = RpAtomicGetGeometry(atomic);
        if (geom != NULL) {
            RpGeometryAddRef(geom);
        }
        rpLODAtomicCache->lodGeometry[0] = geom;
        result = atomic;
    }

    return result;
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicCallBackSelectLOD ====================
 * Default LOD selection callback: projects the camera-to-atomic vector onto the camera at vector
 * and scales by invFarRange, clamping to [0, rpLODATOMICMAXLOD - 1].
 */
static RwInt32 LODAtomicCallBackSelectLOD(RpAtomic* atomic, void* data) {
    _rpLODAtomicCache* rpLODAtomicCache;
    RwInt32 result;
    RwInt32 offset;
    RwV3d vAt;
    RwV3d atomicPos;
    RwV3d cameraPos;
    RwV3d cameraAt;
    RwReal dot;
    RwCamera* camera;

    result = -1;
    camera = (RwCamera*)RWSRCGLOBAL(curCamera);
    offset = RpLODAtomicGlobals.atmCacheOffset;
    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset);

    if (rpLODAtomicCache != NULL) {
        atomicPos = *RwMatrixGetPos(RwFrameGetLTM(RpAtomicGetFrame(atomic)));
        cameraPos = *RwMatrixGetPos(RwFrameGetLTM(RwCameraGetFrame(camera)));
        cameraAt = *RwMatrixGetAt(RwFrameGetLTM(RwCameraGetFrame(camera)));

        RwV3dSubMacro(&vAt, &atomicPos, &cameraPos);
        dot = RwV3dDotProductMacro(&vAt, &cameraAt);
        result = (RwInt32)(dot * rpLODAtomicCache->invFarRange);
        result = (result < 0) ? 0 : ((result >= rpLODATOMICMAXLOD) ? (rpLODATOMICMAXLOD - 1) : result);
    }

    return result;
} // 0x802F4188

/*
 * ==================== LODAtomicSelectLOD ====================
 * Invokes the atomic's LOD callback, swaps its geometry if needed, and returns atomic when a
 * geometry is present (inlined into LODAtomicCallBackRender).
 */
static inline RpAtomic* LODAtomicSelectLOD(RpAtomic* atomic, _rpLODAtomicCache* rpLODAtomicCache) {
    RpAtomic* result;
    RwInt32 lodIdx;
    RpGeometry* lodGeom;
    RpGeometry* geom;

    result = NULL;
    lodIdx = rpLODAtomicCache->atomicSelectLOD(atomic, rpLODAtomicCache->atomicSelectLODData);
    lodIdx = (lodIdx < 0) ? rpLODAtomicCache->curLOD :
                            ((lodIdx >= rpLODATOMICMAXLOD) ? (rpLODATOMICMAXLOD - 1) : lodIdx);

    lodGeom = rpLODAtomicCache->lodGeometry[lodIdx];
    geom = RpAtomicGetGeometry(atomic);
    if (lodGeom != geom) {
        RpAtomicSetGeometry(atomic, lodGeom, 0);
    }
    rpLODAtomicCache->curLOD = lodIdx;
    if (lodGeom != NULL) {
        result = atomic;
    }

    return result;
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicCallBackRender ====================
 * Render callback hook: selects the active LOD and delegates to the original render callback.
 */
static RpAtomic* LODAtomicCallBackRender(RpAtomic* atomic) {
    _rpLODAtomicCache* rpLODAtomicCache;
    RpAtomic* result;
    RwInt32 offset;

    offset = RpLODAtomicGlobals.atmCacheOffset;
    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset);

    if (rpLODAtomicCache != NULL) {
        result = LODAtomicSelectLOD(atomic, rpLODAtomicCache);
        if (result != NULL) {
            result = rpLODAtomicCache->atomicRender(atomic);
        }
    } else {
        result = NULL;
    }

    return result;
} // 0x802F42C0

/*
 * ==================== LODAtomicHookRender ====================
 * Hooks the atomic's render callback to LODAtomicCallBackRender if not already hooked (inlined).
 */
static inline RpAtomic* LODAtomicHookRender(RpAtomic* atomic, _rpLODAtomicCache* rpLODAtomicCache) {
    if (!rpLODAtomicCache->hook) {
        rpLODAtomicCache->atomicRender = RpAtomicGetRenderCallBack(atomic);
        RpAtomicSetRenderCallBack(atomic, LODAtomicCallBackRender);
        rpLODAtomicCache->hook = TRUE;
    }

    return atomic;
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicUnHookRender ====================
 * Restores the atomic's original render callback when hooked (inlined into destructor).
 */
static inline RpAtomic* LODAtomicUnHookRender(RpAtomic* atomic,
                                              _rpLODAtomicCache* rpLODAtomicCache) {
    if (rpLODAtomicCache->hook) {
        if (rpLODAtomicCache->atomicRender != NULL) {
            RpAtomicSetRenderCallBack(atomic, rpLODAtomicCache->atomicRender);
        }
        rpLODAtomicCache->atomicRender = NULL;
        rpLODAtomicCache->hook = FALSE;
    }

    return atomic;
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicInitCache ====================
 * Resets a cache entry to default state (inlined into LODAtomicNewCache and LODAtomicDestroyCache).
 */
static inline _rpLODAtomicCache* LODAtomicInitCache(_rpLODAtomicCache* rpLODAtomicCache) {
    RwInt32 i;

    rpLODAtomicCache->hook = FALSE;
    rpLODAtomicCache->atomicRender = NULL;
    rpLODAtomicCache->atomicSelectLOD = LODAtomicCallBackSelectLOD;
    rpLODAtomicCache->farRange = -1.0f;
    rpLODAtomicCache->invFarRange = -1.0f;
    rpLODAtomicCache->curLOD = -1;
    for (i = 0; i < rpLODATOMICMAXLOD; i++) {
        rpLODAtomicCache->lodGeometry[i] = NULL;
    }

    return rpLODAtomicCache;
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicNewCache ====================
 * Allocates and initialises a new LOD cache entry from the plugin's free list (inlined).
 */
static inline _rpLODAtomicCache* LODAtomicNewCache(void) {
    _rpLODAtomicCache* rpLODAtomicCache;

    rpLODAtomicCache = (_rpLODAtomicCache*)RwFreeListAlloc(
        RpLODAtomicGlobals.atmCacheFreeList, rwMEMHINTDUR_EVENT | rwID_LODATMPLUGIN);
    if (rpLODAtomicCache != NULL) {
        LODAtomicInitCache(rpLODAtomicCache);
    }

    return rpLODAtomicCache;
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicCopyCache ====================
 * Copies fields and adds geometry references from source cache to destination cache (inlined).
 */
static inline _rpLODAtomicCache* LODAtomicCopyCache(_rpLODAtomicCache* rpDstLODAtomicCache,
                                                    const _rpLODAtomicCache* rpSrcLODAtomicCache) {
    RwInt32 i;

    rpDstLODAtomicCache->hook = rpSrcLODAtomicCache->hook;
    rpDstLODAtomicCache->atomicRender = rpSrcLODAtomicCache->atomicRender;
    rpDstLODAtomicCache->atomicSelectLOD = rpSrcLODAtomicCache->atomicSelectLOD;
    rpDstLODAtomicCache->farRange = rpSrcLODAtomicCache->farRange;
    rpDstLODAtomicCache->invFarRange = rpSrcLODAtomicCache->invFarRange;
    rpDstLODAtomicCache->curLOD = rpSrcLODAtomicCache->curLOD;

    for (i = 0; i < rpLODATOMICMAXLOD; i++) {
        rpDstLODAtomicCache->lodGeometry[i] = rpSrcLODAtomicCache->lodGeometry[i];
        if (rpDstLODAtomicCache->lodGeometry[i] != NULL) {
            RpGeometryAddRef(rpDstLODAtomicCache->lodGeometry[i]);
        }
    }

    return rpDstLODAtomicCache;
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicDestroyCache ====================
 * Destroys cached geometries, resets the cache entry, and returns it to the free list (inlined).
 */
static inline void LODAtomicDestroyCache(_rpLODAtomicCache* rpLODAtomicCache) {
    RwInt32 i;

    for (i = 0; i < rpLODATOMICMAXLOD; i++) {
        if (rpLODAtomicCache->lodGeometry[i] != NULL) {
            RpGeometryDestroy(rpLODAtomicCache->lodGeometry[i]);
        }
    }
    LODAtomicInitCache(rpLODAtomicCache);
    RwFreeListFree(RpLODAtomicGlobals.atmCacheFreeList, rpLODAtomicCache);
} // no copy in retail (inlined)

/*
 * ==================== LODAtomicCallBackReadChunk ====================
 * Reads an atomic's LOD cache and non-active LOD geometries from a stream, then hooks render.
 */
static RwStream* LODAtomicCallBackReadChunk(RwStream* stream, RwInt32 binaryLength, RpAtomic* atomic,
                                            RwInt32 offsetInObject, RwInt32 sizeInObject) {
    RwStream* result;
    RwUInt32 structSize;
    RwUInt32 version;

    result = NULL;
    if (RwStreamFindChunk(stream, rwID_STRUCT, &structSize, &version)) {
        RwInt32 i;
        RpGeometry* lodGeometry;
        _rpLODAtomicCache* rpLODAtomicCache;

        result = stream;
        rpLODAtomicCache = LODAtomicNewCache();

        RwStreamRead(stream, rpLODAtomicCache, structSize);
        RwMemNative32(rpLODAtomicCache, sizeof(_rpLODAtomicCache));

        for (i = 0; i < rpLODATOMICMAXLOD; i++) {
            if (rpLODAtomicCache->lodGeometry[i] != NULL && i != rpLODAtomicCache->curLOD) {
                if (RwStreamFindChunk(stream, rwID_GEOMETRY, NULL, &version)) {
                    lodGeometry = RpGeometryStreamRead(stream);
                    RpGeometryAddRef(lodGeometry);
                    rpLODAtomicCache->lodGeometry[i] = lodGeometry;
                }
            }
        }

        if (rpLODAtomicCache->curLOD >= 0) {
            lodGeometry = RpAtomicGetGeometry(atomic);
            RpGeometryAddRef(lodGeometry);
            rpLODAtomicCache->lodGeometry[rpLODAtomicCache->curLOD] = lodGeometry;
        }

        rpLODAtomicCache->atomicSelectLOD = LODAtomicCallBackSelectLOD;
        rpLODAtomicCache->hook = FALSE;
        LODAtomicHookRender(atomic, rpLODAtomicCache);

        *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offsetInObject) = rpLODAtomicCache;
    } else {
        *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offsetInObject) = NULL;
    }

    return result;
} // 0x802F4394

/*
 * ==================== LODAtomicCallBackWriteChunk ====================
 * Writes an atomic's LOD cache header and non-active LOD geometries to a stream.
 */
static RwStream* LODAtomicCallBackWriteChunk(RwStream* stream, RwInt32 binaryLength, RpAtomic* atomic,
                                             RwInt32 offsetInObject, RwInt32 sizeInObject) {
    RwInt32 i;
    _rpLODAtomicCache* rpLODAtomicCache;

    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offsetInObject);
    if (rpLODAtomicCache != NULL) {
        _rpLODAtomicCache tmpLODAtomicCache;

        RwStreamWriteChunkHeader(stream, rwID_STRUCT, sizeof(_rpLODAtomicCache));
        tmpLODAtomicCache = *rpLODAtomicCache;
        RwMemLittleEndian32(&tmpLODAtomicCache, sizeof(_rpLODAtomicCache));
        RwStreamWrite(stream, rpLODAtomicCache, sizeof(_rpLODAtomicCache));

        for (i = 0; i < rpLODATOMICMAXLOD; i++) {
            if (rpLODAtomicCache->lodGeometry[i] != NULL && i != rpLODAtomicCache->curLOD) {
                RpGeometryStreamWrite(rpLODAtomicCache->lodGeometry[i], stream);
            }
        }
    }

    return stream;
} // 0x802F4568

/*
 * ==================== LODAtomicCallBackGetChunkSize ====================
 * Returns the streamed byte size of an atomic's LOD cache extension.
 */
static RwInt32 LODAtomicCallBackGetChunkSize(const void* object, RwInt32 offsetInObject,
                                             RwInt32 sizeInObject) {
    RwInt32 i;
    RwInt32 totalsize;
    RwInt32 geomsize;
    const _rpLODAtomicCache* rpLODAtomicCache;

    totalsize = 0;
    rpLODAtomicCache = *RWPLUGINOFFSETCONST(_rpLODAtomicCache*, object, offsetInObject);
    if (rpLODAtomicCache != NULL) {
        totalsize = rwCHUNKHEADERSIZE + sizeof(_rpLODAtomicCache);
        for (i = 0; i < rpLODATOMICMAXLOD; i++) {
            if (rpLODAtomicCache->lodGeometry[i] != NULL && i != rpLODAtomicCache->curLOD) {
                geomsize = RpGeometryStreamGetSize(rpLODAtomicCache->lodGeometry[i]) + rwCHUNKHEADERSIZE;
                totalsize += geomsize;
            }
        }
    }

    return totalsize;
} // 0x802F4650

/*
 * ==================== LODAtomicCallBackConstructor ====================
 * Initialises an atomic's LOD cache pointer to NULL.
 */
static void* LODAtomicCallBackConstructor(void* object, RwInt32 offsetInObject,
                                          RwInt32 sizeInObject) {
    *RWPLUGINOFFSET(_rpLODAtomicCache*, object, offsetInObject) = NULL;
    return object;
} // 0x802F46E0

/*
 * ==================== LODAtomicCallBackCopy ====================
 * Duplicates the source atomic's LOD cache and increments geometry reference counts.
 */
static void* LODAtomicCallBackCopy(void* dstObject, const void* srcObject,
                                   RwInt32 offsetInObject, RwInt32 sizeInObject) {
    const _rpLODAtomicCache* rpSrcLODAtomicCache;
    _rpLODAtomicCache* rpDstLODAtomicCache;

    rpSrcLODAtomicCache = *RWPLUGINOFFSETCONST(_rpLODAtomicCache*, srcObject, offsetInObject);
    if (rpSrcLODAtomicCache != NULL) {
        rpDstLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, dstObject, offsetInObject);
        if (rpDstLODAtomicCache == NULL) {
            rpDstLODAtomicCache = LODAtomicNewCache();
        }
        if (rpDstLODAtomicCache != NULL) {
            LODAtomicCopyCache(rpDstLODAtomicCache, rpSrcLODAtomicCache);
        }
        *RWPLUGINOFFSET(_rpLODAtomicCache*, dstObject, offsetInObject) = rpDstLODAtomicCache;
    }

    return (void*)srcObject;
} // 0x802F46EC

/*
 * ==================== LODAtomicCallBackDestructor ====================
 * Unhooks the atomic's render callback, destroys cached LOD geometries, and frees the cache.
 */
static void* LODAtomicCallBackDestructor(void* object, RwInt32 offsetInObject,
                                         RwInt32 sizeInObject) {
    RpAtomic* atomic = (RpAtomic*)object;
    _rpLODAtomicCache* rpLODAtomicCache;

    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offsetInObject);
    if (rpLODAtomicCache != NULL) {
        LODAtomicUnHookRender(atomic, rpLODAtomicCache);
        LODAtomicDestroyCache(rpLODAtomicCache);
        *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offsetInObject) = NULL;
    }

    return object;
} // 0x802F4830

/*
 * ==================== LODAtomicCallBackOpen ====================
 * Creates the LOD cache free list when an engine instance opens.
 */
static void* LODAtomicCallBackOpen(void* ptr, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    void* result;

    result = ptr;
    RpLODAtomicGlobals.atmCacheFreeList = RwFreeListCreateAndPreallocateSpace(
        sizeof(_rpLODAtomicCache),
        _rpLODAtomicCacheFreeListBlockSize,
        sizeof(RwUInt32),
        _rpLODAtomicCacheFreeListPreallocBlocks,
        &_rpLODAtomicCacheFreeList,
        rwMEMHINTDUR_EVENT | rwID_LODATMPLUGIN);

    if (RpLODAtomicGlobals.atmCacheFreeList == NULL) {
        result = NULL;
    }

    return result;
} // 0x802F494C

/*
 * ==================== LODAtomicCallBackClose ====================
 * Destroys the LOD cache free list when an engine instance closes.
 */
static void* LODAtomicCallBackClose(void* ptr, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    if (RpLODAtomicGlobals.atmCacheFreeList != NULL) {
        RwFreeListDestroy(RpLODAtomicGlobals.atmCacheFreeList);
    }
    RpLODAtomicGlobals.atmCacheFreeList = NULL;

    return ptr;
} // 0x802F49B4

/*
 * ==================== RpLODAtomicPluginAttach ====================
 * Registers the LOD atomic plugin with the engine, atomic object, and stream system.
 */
RwBool RpLODAtomicPluginAttach(void) {
    RwBool result;

    RpLODAtomicGlobals.engineOffset = RwEngineRegisterPlugin(
        0, rwID_LODATMPLUGIN, LODAtomicCallBackOpen, LODAtomicCallBackClose);

    RpLODAtomicGlobals.atmCacheOffset = RpAtomicRegisterPlugin(
        sizeof(_rpLODAtomicCache*), rwID_LODATMPLUGIN,
        LODAtomicCallBackConstructor, LODAtomicCallBackDestructor, LODAtomicCallBackCopy);

    RpAtomicRegisterPluginStream(
        rwID_LODATMPLUGIN,
        (RwPluginDataChunkReadCallBack)LODAtomicCallBackReadChunk,
        (RwPluginDataChunkWriteCallBack)LODAtomicCallBackWriteChunk,
        LODAtomicCallBackGetChunkSize);

    RpLODAtomicGlobals.atmCamera = NULL;
    RpLODAtomicGlobals.atmCacheFreeList = NULL;
    result = (RpLODAtomicGlobals.atmCacheOffset >= 0);

    return result;
} // 0x802F4A08

/*
 * ==================== RpLODAtomicSetGeometry ====================
 * Assigns a geometry to the given LOD slot of an atomic, creating the LOD cache if needed.
 */
RpAtomic* RpLODAtomicSetGeometry(RpAtomic* atomic, RwInt32 lodIdx, RpGeometry* lodGeom) {
    _rpLODAtomicCache* rpLODAtomicCache;
    RpAtomic* result;
    RwInt32 offset;

    result = NULL;
    offset = RpLODAtomicGlobals.atmCacheOffset;
    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset);

    if (rpLODAtomicCache == NULL) {
        rpLODAtomicCache = LODAtomicNewCache();
        *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset) = rpLODAtomicCache;
        LODAtomicDefaultLODZero(atomic, rpLODAtomicCache);
    }

    if (rpLODAtomicCache != NULL) {
        if (lodGeom != NULL) {
            RpGeometryAddRef(lodGeom);
        }
        if (rpLODAtomicCache->lodGeometry[lodIdx] != NULL) {
            RpGeometryDestroy(rpLODAtomicCache->lodGeometry[lodIdx]);
        }
        rpLODAtomicCache->lodGeometry[lodIdx] = lodGeom;
        LODAtomicHookRender(atomic, rpLODAtomicCache);
        result = atomic;
    }

    return result;
} // 0x802F4AB4

/*
 * ==================== RpLODAtomicGetGeometry ====================
 * Returns the geometry stored in the given LOD slot of an atomic, or NULL if uncached.
 */
RpGeometry* RpLODAtomicGetGeometry(RpAtomic* atomic, RwInt32 lodIdx) {
    _rpLODAtomicCache* rpLODAtomicCache;
    RpGeometry* result;
    RwInt32 offset;

    result = NULL;
    offset = RpLODAtomicGlobals.atmCacheOffset;
    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset);
    if (rpLODAtomicCache != NULL) {
        result = rpLODAtomicCache->lodGeometry[lodIdx];
    }

    return result;
} // 0x802F4C1C

/*
 * ==================== RpLODAtomicSetLODCallBack ====================
 * Sets the LOD selection callback and user data on an atomic, creating the LOD cache if needed.
 */
RpAtomic* RpLODAtomicSetLODCallBack(RpAtomic* atomic, RpLODAtomicCallBack callback, void* data) {
    _rpLODAtomicCache* rpLODAtomicCache;
    RpAtomic* result;
    RwInt32 offset;

    result = NULL;
    offset = RpLODAtomicGlobals.atmCacheOffset;
    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset);

    if (rpLODAtomicCache == NULL) {
        rpLODAtomicCache = LODAtomicNewCache();
        *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset) = rpLODAtomicCache;
        LODAtomicDefaultLODZero(atomic, rpLODAtomicCache);
    }

    if (rpLODAtomicCache != NULL) {
        rpLODAtomicCache->atomicSelectLOD = callback;
        rpLODAtomicCache->atomicSelectLODData = data;
        LODAtomicHookRender(atomic, rpLODAtomicCache);
        result = atomic;
    }

    return result;
} // 0x802F4C4C

/*
 * ==================== RpLODAtomicHookRender ====================
 * Hooks the atomic's render callback to LODAtomicCallBackRender if an LOD cache exists.
 */
RpAtomic* RpLODAtomicHookRender(RpAtomic* atomic) {
    _rpLODAtomicCache* rpLODAtomicCache;
    RpAtomic* result;
    RwInt32 offset;

    result = NULL;
    offset = RpLODAtomicGlobals.atmCacheOffset;
    rpLODAtomicCache = *RWPLUGINOFFSET(_rpLODAtomicCache*, atomic, offset);
    if (rpLODAtomicCache != NULL) {
        LODAtomicHookRender(atomic, rpLODAtomicCache);
        result = atomic;
    }

    return result;
} // 0x802F4D90
