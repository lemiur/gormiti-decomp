// Reference: SHSM src/fmod/fmod_codec_raw.cpp
// Unit name and boundary: Gormiti link map (fmodex.a fmod_codec_raw.obj)
//
// File::getSize (inline virtual, weak) is also emitted in this object, as in every object that calls it
// out of line; the link keeps the first copy (fmod_systemi.obj), so this one is discarded.

#include <libs/FMOD/src/fmod_codec_raw.h>
#include <libs/FMOD/src/fmod_file.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <string.h>  // memset

namespace FMOD {

// The codec description. Its constructor is the static initialiser; getDescriptionEx fills it in.
FMOD_CODEC_DESCRIPTION_EX rawcodec;

// 0x804972A4
FMOD_CODEC_DESCRIPTION_EX *CodecRaw::getDescriptionEx()
{
    memset( &rawcodec, 0, sizeof( rawcodec ) );
    rawcodec.name = "FMOD Raw Codec";
    rawcodec.version = 0x00010100;     // 1.01.00, FMOD's hexadecimal version form
    rawcodec.timeunits = FMOD_TIMEUNIT_PCM | FMOD_TIMEUNIT_RAWBYTES;
    rawcodec.open = openCallback;
    rawcodec.close = closeCallback;
    rawcodec.read = readCallback;
    rawcodec.setposition = setPositionCallback;
    rawcodec.canpoint = (void *)canPointCallback;
    rawcodec.mType = FMOD_SOUND_TYPE_RAW;
    rawcodec.mSize = sizeof( CodecRaw );
    return &rawcodec;
}

// FMOD_CODEC_DESCRIPTION_EX hook: opens the raw PCM file; the sound's format, channels and rate come from the
// FMOD_CREATESOUNDEXINFO the user passed, the length from the file size.
// 0x8049734C
FMOD_RESULT CodecRaw::openInternal( unsigned int usermode, FMOD_CREATESOUNDEXINFO *userexinfo )
{
    FMOD_RESULT result;

    gGlobal = mGlobal;
    mType = FMOD_SOUND_TYPE_RAW;
    mMetadata = 0;
    numsubsounds = 0;
    waveformat = 0;
    result = mFile->seek( 0, 0 );
    if ( result != FMOD_OK )
    {
        return result;
    }
    waveformat = &mWaveFormat;
    result = mFile->getSize( &waveformat->lengthbytes );
    if ( result != FMOD_OK )
    {
        return result;
    }
    mSrcDataOffset = 0;
    if ( usermode & FMOD_SOFTWARE )
    {
        if ( usermode & FMOD_CREATECOMPRESSEDSAMPLE )
        {
            return FMOD_ERR_FORMAT;
        }
        if ( userexinfo->format < FMOD_SOUND_FORMAT_PCM8 || userexinfo->format > FMOD_SOUND_FORMAT_PCMFLOAT )
        {
            return FMOD_ERR_FORMAT;
        }
    }
    waveformat->format = userexinfo->format;
    waveformat->channels = userexinfo->numchannels;
    waveformat->frequency = userexinfo->defaultfrequency;
    SoundI::getSamplesFromBytes( waveformat->lengthbytes, &waveformat->lengthpcm, userexinfo->numchannels, userexinfo->format );
    waveformat->blockalign = ( waveformat->channels * 16 ) / 8;
    numsubsounds = 0;
    return result;
}

// no copy in retail (inlined)
inline FMOD_RESULT CodecRaw::closeInternal()
{
    return FMOD_OK;
}

// no copy in retail (inlined)
inline FMOD_RESULT CodecRaw::readInternal( void *buffer, unsigned int sizebytes, unsigned int *bytesread )
{
    FMOD_RESULT result;

    if ( waveformat->format == FMOD_SOUND_FORMAT_PCM16 )
    {
        result = mFile->read( buffer, 2, sizebytes / 2, bytesread );
        *bytesread *= 2;
    }
    else
    {
        result = mFile->read( buffer, 1, sizebytes, bytesread );
    }
    return result;
}

// no copy in retail (inlined)
inline FMOD_RESULT CodecRaw::setPositionInternal( int subsound, unsigned int position, unsigned int postype )
{
    FMOD_RESULT result;
    unsigned int offset;

    if ( postype == FMOD_TIMEUNIT_RAWBYTES )
    {
        offset = position;
    }
    else
    {
        offset = (unsigned int)( ( (unsigned long long)position * waveformat->lengthbytes ) / waveformat->lengthpcm );
        offset /= waveformat->blockalign;
        offset *= waveformat->blockalign;
    }
    result = mFile->seek( mSrcDataOffset + offset, 0 );
    if ( result != FMOD_OK )
    {
        return result;
    }
    return FMOD_OK;
}

// no copy in retail (inlined)
inline FMOD_RESULT CodecRaw::canPointInternal()
{
    return FMOD_OK;
}

// 0x804975B0
FMOD_RESULT F_CALLBACK CodecRaw::openCallback( FMOD_CODEC_STATE *codec_state, unsigned int usermode, FMOD_CREATESOUNDEXINFO *userexinfo )
{
    return static_cast<CodecRaw *>( codec_state )->openInternal( usermode, userexinfo );
}

// 0x804975C0
FMOD_RESULT F_CALLBACK CodecRaw::closeCallback( FMOD_CODEC_STATE *codec_state )
{
    return static_cast<CodecRaw *>( codec_state )->closeInternal();
}

// 0x804975C8
FMOD_RESULT F_CALLBACK CodecRaw::readCallback( FMOD_CODEC_STATE *codec_state, void *buffer, unsigned int sizebytes, unsigned int *bytesread )
{
    return static_cast<CodecRaw *>( codec_state )->readInternal( buffer, sizebytes, bytesread );
}

// Seeks to a sample position or a byte offset of the raw data, rounded down to a whole block.
// 0x80497644
FMOD_RESULT F_CALLBACK CodecRaw::setPositionCallback( FMOD_CODEC_STATE *codec_state, int subsound, unsigned int position, unsigned int postype )
{
    return static_cast<CodecRaw *>( codec_state )->setPositionInternal( subsound, position, postype );
}

// 0x804976E0
FMOD_RESULT F_CALLBACK CodecRaw::canPointCallback( FMOD_CODEC_STATE *codec_state )
{
    return static_cast<CodecRaw *>( codec_state )->canPointInternal();
}

} // namespace FMOD
