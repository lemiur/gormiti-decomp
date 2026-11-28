// Layout and names: Gormiti DWARF (RpLodatm.a rplodatm.obj)
#ifndef RWSDK_PLUGIN_LODATM_RPLODATM_H
#define RWSDK_PLUGIN_LODATM_RPLODATM_H

#include <libs/Spirit/Graphics/rwtypes.h>
#include <libs/Spirit/Graphics/src/RwCore/bacamera.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamemory.h>
#include <libs/Spirit/Graphics/plugin/world/baclump.h>
#include <libs/Spirit/Graphics/plugin/world/bageomet.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The plugin's ID, in its plugin registrations, stream chunks and memory hints. */
#ifndef rwID_LODATMPLUGIN
#define rwID_LODATMPLUGIN MAKECHUNKID(rwVENDORID_CRITERIONTK, 0x12)
#endif

/* Number of LOD slots cached per atomic. */
#define rpLODATOMICMAXLOD 10

/* Callback selecting which LOD index to render for an atomic. */
typedef RwInt32 (*RpLODAtomicCallBack)(RpAtomic* atomic, void* data);

/* Per-atomic LOD cache extension. */
typedef struct _rpLODAtomicCache _rpLODAtomicCache;
struct _rpLODAtomicCache {
    RwBool hook;                                /* 0x00 */
    RpAtomicCallBackRender atomicRender;        /* 0x04 */
    RpLODAtomicCallBack atomicSelectLOD;        /* 0x08 */
    void* atomicSelectLODData;                  /* 0x0C */
    RwReal farRange;                            /* 0x10 */
    RwReal invFarRange;                         /* 0x14 */
    RwInt32 curLOD;                             /* 0x18 */
    RpGeometry* lodGeometry[rpLODATOMICMAXLOD]; /* 0x1C */
}; /* size 0x44 */

/* LOD atomic plugin global state. */
typedef struct _rpLODAtomicGlobalVars _rpLODAtomicGlobalVars;
struct _rpLODAtomicGlobalVars {
    RwInt32 engineOffset;           /* 0x00 */
    RwInt32 atmCacheOffset;         /* 0x04 */
    RwCamera* atmCamera;            /* 0x08 */
    RwFreeList* atmCacheFreeList;   /* 0x0C */
}; /* size 0x10 */

extern _rpLODAtomicGlobalVars RpLODAtomicGlobals;

RwBool RpLODAtomicPluginAttach(void);
RpAtomic* RpLODAtomicSetGeometry(RpAtomic* atomic, RwInt32 lodIdx, RpGeometry* lodGeom);
RpGeometry* RpLODAtomicGetGeometry(RpAtomic* atomic, RwInt32 lodIdx);
RpAtomic* RpLODAtomicSetLODCallBack(RpAtomic* atomic, RpLODAtomicCallBack callback, void* data);
RpAtomic* RpLODAtomicHookRender(RpAtomic* atomic);

#ifdef __cplusplus
}
#endif

#endif
