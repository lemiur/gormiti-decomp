// Unit name: Gormiti link map (RwCore.a dlsprite, driver/wii/dlsprite.c)
#ifndef RWSDK_DRIVER_WII_DLSPRITE_H
#define RWSDK_DRIVER_WII_DLSPRITE_H

#include <libs/Spirit/Graphics/rwtypes.h>
#include <libs/Spirit/Graphics/src/RwCore/baraster.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bacolor.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/batypes.h>

#ifdef __cplusplus
extern "C" {
#endif

RwBool _rwDlRasterRender(void* rasterIn, void* rectIn);
RwBool _rwDlRasterRenderFast(void* rasterIn, void* rectIn);
RwBool _rwDlRasterRenderScaled(void* rasterIn, void* rectIn);
void _rwDlRasterCamera_ZClearRect(RwRaster* raster, RwRect* rect, RwRGBA* color, int clearFlags);
RwBool _rwDlRasterClearRect(void* pOut, void* rectIn, RwInt32 packedColor);
RwBool _rwDlRasterClear(void* pOut, void* pInOut, RwInt32 packedColor);
RwBool _rwDlSetRasterContext(void* pOut, void* rasIn);

#ifdef __cplusplus
}
#endif

#endif
