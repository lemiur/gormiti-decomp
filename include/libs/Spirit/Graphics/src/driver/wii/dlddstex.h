// Unit name: Gormiti link map (RwCore.a dlddstex, driver/wii/dlddstex.c)
// Signature: Gormiti DWARF (RwGameCubeDDSTextureRead)
#ifndef RWSDK_DRIVER_WII_DLDDSTEX_H
#define RWSDK_DRIVER_WII_DLDDSTEX_H

#include <libs/Spirit/Graphics/src/RwCore/batextur.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Reads a GameCube/Wii CMPR-encoded DDS texture by base name. */
RwTexture* RwGameCubeDDSTextureRead(char* name);

/* Declared here until baimage.h is updated (baimage.c is parked). */
RwChar* RwImageGetPath(void);

#ifdef __cplusplus
}
#endif

#endif
