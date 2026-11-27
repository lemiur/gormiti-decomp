/*
 * fmod_plugin.h: FMOD::Plugin, the base of the systems' loadable units (DSP units, codecs, outputs).
 * Header name: Gormiti DWARF (fmod_plugin.cpp's line table); layout: Gormiti DWARF (sibling.exe types Plugin).
 */
// Reference: SHSM include/fmod/fmod_dspi.h
#ifndef _FMOD_PLUGIN_H
#define _FMOD_PLUGIN_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_globals.h>
#include <libs/FMOD/src/fmod_linkedlist.h>

namespace FMOD {

class SystemI;

// Base of the systems' loadable units; it owns the object's vtable pointer (0x18).
class Plugin : public SortedLinkedListNode {
public:
    SystemI *mSystem;                           // 0x10
    Global  *mGlobal;                           // 0x14

    Plugin() {
        mGlobal = gGlobal;
    }

    virtual FMOD_RESULT release();              // slot 0
};

} // namespace FMOD

#endif /* _FMOD_PLUGIN_H */
