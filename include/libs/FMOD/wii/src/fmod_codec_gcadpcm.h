/*
 * fmod_codec_gcadpcm.h: the GameCube/Wii DSP-ADPCM codec. Minimal: only the declarations in use so far.
 */
#ifndef _FMOD_CODEC_GCADPCM_H
#define _FMOD_CODEC_GCADPCM_H

namespace FMOD {

// The DSP-ADPCM decoder state of one channel of a sample: the predictor coefficients, the initial
// state and the loop state. Layout: Gormiti DWARF (sibling.exe types FMOD_GCADPCMINFO), size 0x2E.
class FMOD_GCADPCMINFO {
public:
    short           coef[16];           // 0x00
    unsigned short  gain;               // 0x20
    unsigned short  pred_scale;         // 0x22
    short           yn1;                // 0x24
    short           yn2;                // 0x26
    unsigned short  loop_pred_scale;    // 0x28
    short           loop_yn1;           // 0x2A
    short           loop_yn2;           // 0x2C
};

} // namespace FMOD

#endif /* _FMOD_CODEC_GCADPCM_H */
