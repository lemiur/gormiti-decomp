// Reference: SHSM include/rwsdk/driver/wii/dldevice.h ("retail" in this file's comments is SHSM's retail build)
// Name and type: Gormiti DWARF (RwCore.a dldevice, driver/wii/dldevice.c)
#ifndef RWSDK_DRIVER_WII_DLDEVICE_H
#define RWSDK_DRIVER_WII_DLDEVICE_H

#include <revolution/gx/GXEnum.h>
#include <revolution/gx/GXStruct.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamatrix.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Driver device registration and handle accessors. */
RwBool _rwDeviceRegisterPlugin(void);
RwDevice* _rwDeviceGetHandle(void);

/* The number of frames the device has begun to render (what the skin cache stamps its entries with). */
extern int _RwSysFrameID;

/* The inverse of the camera's local transformation matrix, set up when a camera begins to update (the lights go into view space with it). */
extern RwMatrix _RwDlInvCamLTM;

/* Current GX render mode, FSAA state, and EFB pixel formats (dldevice.c). */
extern GXRenderModeObj* _RwDlRenderMode;
extern RwBool _RwDlFSAA;
extern RwBool _RwDlFSAATop;
extern RwInt32 _RwDlHalfHeight;
extern GXPixelFmt _RwDlPixelFormat;
extern GXPixelFmt _RwDlCurPixelFormat;

/* Sets up the object-to-view transform (and normal matrix if normals is nonzero) in GX. */
extern void _rwDlTransformSetup(RwMatrix* ltm, int normals);

/* Calls a GX display list (cxGXCallDisplayList in Gormiti). */
extern void cxGXCallDisplayList(void* list, unsigned int nbytes);

#ifdef __cplusplus
}
#endif

#endif
