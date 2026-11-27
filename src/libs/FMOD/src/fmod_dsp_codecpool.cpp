/*
 * fmod_dsp_codecpool.cpp: FMOD::DSPCodecPool, a pool of DSPCodec units a system hands out to its streams.
 * The link dropped all four of its functions (Gormiti map: init, close, alloc and areAnyFree UNUSED), so
 * the object contributes no bytes: they are declared only, in fmod_dsp_codecpool.h (dead-stripped
 * functions ruling), and nothing else of this unit's data survives (the map gives it no data sections).
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_dsp_codecpool.obj) and DWARF compile unit
// (libs/FMOD/src/fmod_dsp_codecpool.cpp, whose line table names the headers below).

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codec_raw.h>
#include <libs/FMOD/src/fmod_dsp_codec.h>
#include <libs/FMOD/src/fmod_dsp_codecpool.h>
#include <libs/FMOD/src/fmod_pluginfactory.h>
