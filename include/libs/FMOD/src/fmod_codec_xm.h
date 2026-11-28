/*
 * FMOD::CodecXM and FMOD::MusicChannelXM (fmod_codec_xm.cpp).
 * Layout: Gormiti DWARF (sibling.exe types CodecXM, MusicChannelXM).
 */
#ifndef _FMOD_CODEC_XM_H
#define _FMOD_CODEC_XM_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_music.h>

namespace FMOD {

class MusicChannelXM : public MusicChannel {
public:
    FMOD_RESULT vibrato();
    FMOD_RESULT tremolo();
    FMOD_RESULT instrumentVibrato( MusicInstrument *iptr );
    FMOD_RESULT processVolumeByte( unsigned char volume );
}; // size 0x2B8

class CodecXM : public MusicSong {
public:
    MusicSample **mSample;            // 0x8A0
    ChannelPool  *mChannelPoolMemory; // 0x8A4

    static FMOD_CODEC_DESCRIPTION_EX *getDescriptionEx();

    FMOD_RESULT updateFlags( MusicChannel *cptr, MusicVirtualChannel *vcptr, MusicSample *sptr );
    FMOD_RESULT processEnvelope( MusicEnvelopeState *env, MusicVirtualChannel *vcptr, int NumPoints,
                                 unsigned short *Points, int IType, int LoopStart, int LoopEnd,
                                 unsigned char ISustain, unsigned char control );
    FMOD_RESULT processNote( MusicNote *current, MusicChannelXM *cptr, MusicVirtualChannel *vcptr,
                             MusicInstrument *iptr, MusicSample *sptr );
    FMOD_RESULT updateNote( bool audible );
    FMOD_RESULT updateEffects();
    FMOD_RESULT update( bool audible );
    FMOD_RESULT openInternal( unsigned int usermode, FMOD_CREATESOUNDEXINFO *userexinfo );
    FMOD_RESULT closeInternal();
    FMOD_RESULT readInternal( void *buffer, unsigned int sizebytes, unsigned int *bytesread );
    FMOD_RESULT setPositionInternal( int subsound, unsigned int position, unsigned int postype );

    static FMOD_RESULT F_CALLBACK openCallback( FMOD_CODEC_STATE *codec_state, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo );
    static FMOD_RESULT F_CALLBACK closeCallback( FMOD_CODEC_STATE *codec_state );
    static FMOD_RESULT F_CALLBACK readCallback( FMOD_CODEC_STATE *codec_state, void *buffer, unsigned int sizebytes, unsigned int *bytesread );
    static FMOD_RESULT F_CALLBACK setPositionCallback( FMOD_CODEC_STATE *codec_state, int subsound, unsigned int position, unsigned int postype );
    static FMOD_RESULT F_CALLBACK updateCallback( FMOD_CODEC_STATE *codec_state );
}; // size 0x8A8

extern FMOD_CODEC_DESCRIPTION_EX xmcodec;

} // namespace FMOD

#endif /* _FMOD_CODEC_XM_H */
