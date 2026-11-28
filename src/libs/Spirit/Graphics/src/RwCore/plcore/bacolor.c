// Reference: SHSM src/rwsdk/src/plcore/bacolor.c
/*
 * bacolor.c: the colour module (rwID_COLORMODULE). It registers no globals; only its open and close
 * survive in this build.
 */
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bacolor.h>

/* The colour module's registration (it has no globals, so only the open count is kept). */
static RwModuleInfo colorModule;

/* Opens the colour module. */
void* _rwColorOpen(void* instance, RwInt32 offset, RwInt32 size) {
    colorModule.numInstances++;

    return instance;
} // 0x80328A00

/* Closes the colour module. */
void* _rwColorClose(void* instance, RwInt32 offset, RwInt32 size) {
    colorModule.numInstances--;

    return instance;
} // 0x80328A14
