/*
 * FMOD::CodecFSB and FSB format headers (fmod_codec_fsb.cpp).
 * Layout: Gormiti DWARF (sibling.exe types CodecFSB, CodecFSBCache, FMOD_FSB_HEADER,
 * FMOD_FSB_SAMPLE_HEADER, FMOD_FSB_SAMPLE_HEADER_BASIC, FMOD_GUID).
 */
#ifndef _FMOD_CODEC_FSB_H
#define _FMOD_CODEC_FSB_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_linkedlist.h>

namespace FMOD {

struct FMOD_GUID {
    unsigned int   Data1;       // 0x00
    unsigned short Data2;       // 0x04
    unsigned short Data3;       // 0x06
    unsigned char  Data4[8];    // 0x08
}; // size 0x10

class FMOD_FSB_HEADER {
public:
    char               id[4];       // 0x00
    int                numsamples;  // 0x04
    unsigned int       shdrsize;    // 0x08
    unsigned int       datasize;    // 0x0C
    unsigned int       version;     // 0x10
    unsigned int       mode;        // 0x14
    unsigned long long hash;        // 0x18
    FMOD_GUID          guid;        // 0x20
}; // size 0x30

class FMOD_FSB_SAMPLE_HEADER {
public:
    unsigned short size;                    // 0x00
    char           name[30];                // 0x02
    unsigned int   lengthsamples;           // 0x20
    unsigned int   lengthcompressedbytes;   // 0x24
    unsigned int   loopstart;               // 0x28
    unsigned int   loopend;                 // 0x2C
    unsigned int   mode;                    // 0x30
    int            deffreq;                 // 0x34
    unsigned short defvol;                  // 0x38
    short          defpan;                  // 0x3A
    unsigned short defpri;                  // 0x3C
    unsigned short numchannels;             // 0x3E
    float          mindistance;             // 0x40
    float          maxdistance;             // 0x44
    unsigned int   size_32bits;             // 0x48
    unsigned short varvol;                  // 0x4C
    short          varpan;                  // 0x4E
}; // size 0x50

class FMOD_FSB_SAMPLE_HEADER_BASIC {
public:
    unsigned int lengthsamples;             // 0x00
    unsigned int lengthcompressedbytes;     // 0x04
}; // size 0x8

class CodecFSBCache : public LinkedListNode {
public:
    FMOD_FSB_HEADER                mHeader;       // 0x10
    FMOD_FSB_SAMPLE_HEADER       **mShdr;         // 0x40
    FMOD_FSB_SAMPLE_HEADER_BASIC **mShdrb;        // 0x44
    char                          *mShdrData;     // 0x48
    unsigned int                  *mDataOffset;   // 0x4C
    int                            mShareCount;   // 0x50
    bool                           mStillLoading; // 0x54
}; // size 0x58

class CodecFSB : public Codec {
public:
    FMOD_FSB_HEADER                mHeader;        // 0x100
    FMOD_FSB_SAMPLE_HEADER       **mShdr;          // 0x130
    FMOD_FSB_SAMPLE_HEADER_BASIC **mShdrb;         // 0x134
    FMOD_FSB_SAMPLE_HEADER        *mFirstSample;   // 0x138
    unsigned int                  *mDataOffset;    // 0x13C
    int                            mCurrentIndex;  // 0x140
    CodecFSBCache                 *mCacheEntry;    // 0x144
    char                         **mSyncPointData; // 0x148
    int                            mChannels;      // 0x14C
    unsigned int                   mUserMode;      // 0x150

    static CodecFSBCache gCacheHead;

    static FMOD_CODEC_DESCRIPTION_EX *getDescriptionEx();

    FMOD_RESULT openInternal( unsigned int usermode, FMOD_CREATESOUNDEXINFO *userexinfo );
    FMOD_RESULT closeInternal();
    FMOD_RESULT readInternal( void *buffer, unsigned int sizebytes, unsigned int *bytesread );
    FMOD_RESULT setPositionInternal( int subsound, unsigned int position, unsigned int postype );
    FMOD_RESULT getPositionInternal( unsigned int *position, unsigned int postype );
    FMOD_RESULT soundcreateInternal( int subsound, FMOD_SOUND *sound );
    FMOD_RESULT getWaveFormatInternal( int index, FMOD_CODEC_WAVEFORMAT *waveformat_out );

    static FMOD_RESULT F_CALLBACK openCallback( FMOD_CODEC_STATE *codec_state, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo );
    static FMOD_RESULT F_CALLBACK closeCallback( FMOD_CODEC_STATE *codec_state );
    static FMOD_RESULT F_CALLBACK readCallback( FMOD_CODEC_STATE *codec_state, void *buffer, unsigned int sizebytes, unsigned int *bytesread );
    static FMOD_RESULT F_CALLBACK setPositionCallback( FMOD_CODEC_STATE *codec_state, int subsound, unsigned int position, unsigned int postype );
    static FMOD_RESULT F_CALLBACK getPositionCallback( FMOD_CODEC_STATE *codec_state, unsigned int *position, unsigned int postype );
    static FMOD_RESULT F_CALLBACK soundcreateCallback( FMOD_CODEC_STATE *codec_state, int subsound, FMOD_SOUND *sound );
    static FMOD_RESULT F_CALLBACK getWaveFormatCallback( FMOD_CODEC_STATE *codec_state, int index, FMOD_CODEC_WAVEFORMAT *waveformat );
    static FMOD_RESULT F_CALLBACK resetCallback( FMOD_CODEC_STATE *codec_state );
    static FMOD_RESULT F_CALLBACK canPointCallback( FMOD_CODEC_STATE *codec_state );
}; // size 0x158

extern FMOD_CODEC_DESCRIPTION_EX fsbcodec;

} // namespace FMOD

#endif /* _FMOD_CODEC_FSB_H */
