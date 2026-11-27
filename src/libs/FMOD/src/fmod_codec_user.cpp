// Reference: SHSM src/fmod/fmod_codec_user.cpp
// Unit name and boundary: Gormiti link map (fmodex.a fmod_codec_user.obj)
//
// File::getSize (inline virtual, weak) is also emitted in this object, as in every object that calls it
// out of line; the link keeps the first copy (fmod_systemi.obj), so this one is discarded.

#include <libs/FMOD/src/fmod_codec_user.h>
#include <libs/FMOD/src/fmod_file.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <string.h>  // memset

namespace FMOD {

// The codec description. Its constructor is the static initialiser; getDescriptionEx fills it in.
FMOD_CODEC_DESCRIPTION_EX usercodec;

// 0x80497710
FMOD_CODEC_DESCRIPTION_EX *CodecUser::getDescriptionEx()
{
    memset( &usercodec, 0, sizeof( usercodec ) );
    usercodec.name = "FMOD User Reader Codec";
    usercodec.version = 0x00010100;    // 1.01.00, FMOD's hexadecimal version form
    usercodec.timeunits = FMOD_TIMEUNIT_PCM;
    usercodec.open = openCallback;
    usercodec.close = closeCallback;
    usercodec.read = readCallback;
    usercodec.setposition = setPositionCallback;
    usercodec.mType = FMOD_SOUND_TYPE_USER;
    usercodec.mSize = sizeof( CodecUser );
    return &usercodec;
}

// The size in bytes of one block of the format for the given number of interleaved channels, the format's
// block alignment (helper name invented; 64-bit shift as in SoundI::getBytesFromSamples, which it resembles).
static inline FMOD_RESULT getBlockAlign( int *blockalign, int channels, FMOD_SOUND_FORMAT format )
{
    int bits = 0;

    SoundI::getBitsFromFormat( format, &bits );
    if ( bits )
    {
        *blockalign = (int)( (long long)bits >> 3 );
    }
    else
    {
        switch ( format )
        {
            case FMOD_SOUND_FORMAT_GCADPCM:  *blockalign = 8;  break;
            case FMOD_SOUND_FORMAT_IMAADPCM: *blockalign = 36; break;
            case FMOD_SOUND_FORMAT_VAG:      *blockalign = 16; break;
            case FMOD_SOUND_FORMAT_XMA:      *blockalign = 1;  return FMOD_OK;
            case FMOD_SOUND_FORMAT_MPEG:     *blockalign = 1;  return FMOD_OK;
            case FMOD_SOUND_FORMAT_NONE:     *blockalign = 0;  break;
            default:                         return FMOD_OK;
        }
    }
    *blockalign *= channels;
    return FMOD_OK;
}

// FMOD_CODEC_DESCRIPTION_EX hook: opens a user-created sound; the sound's format, channels and rate come from
// the FMOD_CREATESOUNDEXINFO the user passed, the length from its length member.
// 0x804977AC
FMOD_RESULT CodecUser::openInternal( unsigned int usermode, FMOD_CREATESOUNDEXINFO *userexinfo )
{
    FMOD_RESULT result;

    gGlobal = mGlobal;
    mType = FMOD_SOUND_TYPE_USER;
    mMetadata = 0;
    numsubsounds = 0;
    waveformat = 0;
    result = mFile->seek( 0, 0 );
    if ( result != FMOD_OK )
    {
        return result;
    }
    waveformat = &mWaveFormat;
    if ( userexinfo->format < FMOD_SOUND_FORMAT_PCM8 || userexinfo->format > FMOD_SOUND_FORMAT_PCMFLOAT )
    {
        return FMOD_ERR_FORMAT;
    }
    result = mFile->getSize( &waveformat->lengthbytes );
    if ( result != FMOD_OK )
    {
        return result;
    }
    mSrcDataOffset = 0;
    if ( userexinfo->length )
    {
        mFlags |= CODEC_FLAG_USERLENGTH;
    }
    waveformat->format = userexinfo->format;
    waveformat->channels = userexinfo->numchannels;
    waveformat->frequency = userexinfo->defaultfrequency;
    SoundI::getSamplesFromBytes( userexinfo->length, &waveformat->lengthpcm, userexinfo->numchannels, userexinfo->format );
    getBlockAlign( &waveformat->blockalign, userexinfo->numchannels, userexinfo->format );
    numsubsounds = 0;
    return result;
}

// no copy in retail (inlined)
inline FMOD_RESULT CodecUser::closeInternal()
{
    return FMOD_OK;
}

// no copy in retail (inlined)
inline FMOD_RESULT CodecUser::readInternal( void *buffer, unsigned int sizebytes, unsigned int *bytesread )
{
    *bytesread = sizebytes;
    return FMOD_OK;
}

// no copy in retail (inlined)
inline FMOD_RESULT CodecUser::setPositionInternal( int subsound, unsigned int position, unsigned int postype )
{
    return FMOD_OK;
}

// 0x80497B18
FMOD_RESULT F_CALLBACK CodecUser::openCallback( FMOD_CODEC_STATE *codec_state, unsigned int usermode, FMOD_CREATESOUNDEXINFO *userexinfo )
{
    return static_cast<CodecUser *>( codec_state )->openInternal( usermode, userexinfo );
}

// 0x80497B28
FMOD_RESULT F_CALLBACK CodecUser::closeCallback( FMOD_CODEC_STATE *codec_state )
{
    return static_cast<CodecUser *>( codec_state )->closeInternal();
}

// 0x80497B30
FMOD_RESULT F_CALLBACK CodecUser::readCallback( FMOD_CODEC_STATE *codec_state, void *buffer, unsigned int sizebytes, unsigned int *bytesread )
{
    return static_cast<CodecUser *>( codec_state )->readInternal( buffer, sizebytes, bytesread );
}

// 0x80497B3C
FMOD_RESULT F_CALLBACK CodecUser::setPositionCallback( FMOD_CODEC_STATE *codec_state, int subsound, unsigned int position, unsigned int postype )
{
    return static_cast<CodecUser *>( codec_state )->setPositionInternal( subsound, position, postype );
}

} // namespace FMOD
