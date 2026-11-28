// Unit name and boundary: Gormiti link map (RwCore.a osintf.obj)
// Locals and names: Gormiti DWARF (Final and Debug builds)
/*
 * osintf.c: OS interface path helper for Wii.
 */
#include <libs/Spirit/Graphics/rwtypes.h>
#include <libs/Spirit/Graphics/src/RwCore/baimage.h>

/* Returns TRUE if path has a Windows drive prefix or starts with a backslash. */
RwBool _rwpathisabsolute(const RwChar* path) {
    if (path[1] == ':' &&
        ((unsigned char)(path[0] - 'A') <= ('Z' - 'A') || (unsigned char)(path[0] - 'a') <= ('z' - 'a'))) {
        return TRUE;
    }

    if (path[0] == '\\') {
        return TRUE;
    }

    return FALSE;
} // 0x80341038
