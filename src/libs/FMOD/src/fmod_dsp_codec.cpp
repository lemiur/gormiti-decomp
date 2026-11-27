// Reference: SHSM src/fmod/fmod_dsp_codec.cpp
/*
 * fmod_dsp_codec.cpp: FMOD::DSPCodec, the DSP unit for playing through a codec.
 * Names and layout: Gormiti link map and DWARF (fmodex.a fmod_dsp_codec.obj)
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_dsp_codec.obj)

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_dsp_codec.h>
#include <libs/FMOD/src/fmod_memory.h>

namespace FMOD {

// The description DSPCodec::getDescriptionEx fills in (no copy in retail; the Gormiti map lists it UNUSED).
// Its constructor, run by this unit's static initialiser, links the description's own list node.
FMOD_DSP_DESCRIPTION_EX dspcodec;

/*
====================
DSPCodec::release

Closes the codec, releases the resampler, and frees this object.
====================
*/
// 0x80484EC0
FMOD_RESULT DSPCodec::release( bool freethis ) {
    FMOD_RESULT result;

    result = mCodec->mDescription.close( mCodec );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = DSPResampler::release( false );
    if ( freethis ) {
#line 152
        gGlobal->mMemPool->free( this, __FILE__, __LINE__, ( mWaveFormat.format == FMOD_SOUND_FORMAT_XMA ) ? FMOD_MEMORY_XBOX360_PHYSICAL : FMOD_MEMORY_NORMAL );
    }

    return result;
}

} // namespace FMOD
