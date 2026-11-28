// Reference: SHSM include/fmod/fmod_channel_realmanual3d.h
/*
 * FMOD::ChannelRealManual3D: the base of the real channels that FMOD pans in 3D itself (software and
 * Revolution voices), from the listener's position and the channel's (fmod_channel_realmanual3d.cpp).
 * Layout: Gormiti DWARF (sibling.exe types ChannelRealManual3D), size 0x68; the overrides are the slots of
 * its vtable __vt__Q24FMOD19ChannelRealManual3D that differ from ChannelReal's.
 */
#ifndef _FMOD_CHANNEL_REALMANUAL3D_H
#define _FMOD_CHANNEL_REALMANUAL3D_H

#include <libs/FMOD/src/fmod_channel_real.h>

namespace FMOD {

class ChannelRealManual3D : public ChannelReal {
public:
    float mAngleToListener;                 // 0x64

    ChannelRealManual3D();

    virtual FMOD_RESULT set2DFreqVolumePanFor3D();
    virtual             ~ChannelRealManual3D() {}
    virtual FMOD_RESULT alloc();
};

} // namespace FMOD

#endif /* _FMOD_CHANNEL_REALMANUAL3D_H */
