/*
 * fmod_codec_fsb.cpp: FMOD::CodecFSB, the FMOD Sample Bank (.fsb) codec (FSB3/FSB4).
 * Names and layouts: Gormiti link map and DWARF. Allocation tags carry the original file's line
 * numbers (#line, from the target's constants and the Final ELF's line table).
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_codec_fsb.obj)

#include <new>
#include <string.h>

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codec_fsb.h>
#include <libs/FMOD/src/fmod_file.h>
#include <libs/FMOD/src/fmod_globals.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/src/fmod_output.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <libs/FMOD/src/fmod_string.h>
#include <libs/FMOD/src/fmod_systemi.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/wii/src/fmod_codec_gcadpcm.h>

#define FMOD_FSB_SOURCE_BASICHEADERS    0x00000002
#define FMOD_FSB_SOURCE_BIGENDIANPCM    0x00000008
#define FMOD_FSB_SOURCE_NOTINTERLEAVED  0x00000010
#define FMOD_FSB_SOURCE_SYNCPOINTS      0x00000020

#define FSOUND_LOOP_NORMAL              0x00000002
#define FSOUND_LOOP_BIDI                0x00000004
#define FSOUND_8BITS                    0x00000008
#define FSOUND_16BITS                   0x00000010
#define FSOUND_MPEG                     0x00000200
#define FSOUND_HW3D                     0x00001000
#define FSOUND_2D                       0x00002000
#define FSOUND_SYNCPOINTS_NONAMES       0x00004000
#define FSOUND_HW2D                     0x00080000
#define FSOUND_3D                       0x00100000
#define FSOUND_32BITS                   0x00200000
#define FSOUND_IMAADPCM                 0x00400000
#define FSOUND_VAG                      0x00800000
#define FSOUND_XMA                      0x01000000
#define FSOUND_GCADPCM                  0x02000000
#define FSOUND_CELT                     0x08000000
#define FSOUND_FSB_HAS_SYNCPOINTS       0x80000000

#define FMOD_REVERSE_BITS( _x )                              \
    ( _x ) = ( ( ( ( _x ) & 0x01 ) << 7 ) |                  \
               ( ( ( _x ) & 0x02 ) << 5 ) |                  \
               ( ( ( _x ) & 0x04 ) << 3 ) |                  \
               ( ( ( _x ) & 0x08 ) << 1 ) |                  \
               ( ( ( _x ) & 0x10 ) >> 1 ) |                  \
               ( ( ( _x ) & 0x20 ) >> 3 ) |                  \
               ( ( ( _x ) & 0x40 ) >> 5 ) |                  \
               ( ( ( _x ) & 0x80 ) >> 7 ) )

namespace FMOD {

FMOD_CODEC_DESCRIPTION_EX fsbcodec;
CodecFSBCache             CodecFSB::gCacheHead;

/*
====================
CodecFSB::getDescriptionEx
====================
*/
FMOD_CODEC_DESCRIPTION_EX *CodecFSB::getDescriptionEx() {
    memset( &fsbcodec, 0, sizeof( FMOD_CODEC_DESCRIPTION_EX ) );

    fsbcodec.name            = "FMOD FSB Codec";
    fsbcodec.version         = 0x00010100;
    fsbcodec.timeunits       = FMOD_TIMEUNIT_PCM | FMOD_TIMEUNIT_RAWBYTES;
    fsbcodec.open            = openCallback;
    fsbcodec.close           = closeCallback;
    fsbcodec.read            = readCallback;
    fsbcodec.setposition     = setPositionCallback;
    fsbcodec.getposition     = getPositionCallback;
    fsbcodec.soundcreate     = soundcreateCallback;
    fsbcodec.getwaveformat   = getWaveFormatCallback;
    fsbcodec.reset           = resetCallback;
    fsbcodec.canpoint        = (void *)canPointCallback;

    fsbcodec.mType = FMOD_SOUND_TYPE_FSB;
    fsbcodec.mSize = sizeof( CodecFSB );

    return &fsbcodec;
} // 0x80494424

/*
====================
CodecFSB::openInternal
====================
*/
FMOD_RESULT CodecFSB::openInternal( unsigned int usermode, FMOD_CREATESOUNDEXINFO *userexinfo ) {
    unsigned int   rd;
    int            count, numsamples, subsoundindex;
    char          *shdrblock = NULL;
    FMOD_RESULT    result;
    unsigned int   offset, soffset;
    bool           found;
    CodecFSBCache *current;

    gGlobal = mGlobal;

    mType        = FMOD_SOUND_TYPE_FSB;
    mMetadata    = NULL;
    numsubsounds = 0;
    waveformat   = NULL;

    result = mFile->seek( 0, 0 );
    if ( result != FMOD_OK ) {
        return result;
    }

    result = mFile->read( &mHeader, 1, sizeof( FMOD_FSB_HEADER ), &rd );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( rd != sizeof( FMOD_FSB_HEADER ) ) {
        return FMOD_ERR_FILE_BAD;
    }

    if ( userexinfo && userexinfo->encryptionkey &&
         FMOD_strncmp( mHeader.id, "FSB3", 4 ) && FMOD_strncmp( mHeader.id, "FSB4", 4 ) ) {
        int            keylen = FMOD_strlen( userexinfo->encryptionkey );
        int            offset = 0;
        unsigned char *ptr    = (unsigned char *)&mHeader;

        for ( count = 0; count < (int)sizeof( FMOD_FSB_HEADER ); count++ ) {
            unsigned char __tmp;
            ptr[count] ^= userexinfo->encryptionkey[offset];
            __tmp       = ptr[count];
            FMOD_REVERSE_BITS( __tmp );
            ptr[count]  = __tmp;

            ptr[count] ^= userexinfo->encryptionkey[offset];
            __tmp       = ptr[count];
            FMOD_REVERSE_BITS( __tmp );
            ptr[count]  = __tmp;

            offset++;
            if ( offset >= keylen ) {
                offset = 0;
            }
        }

        mFile->mFlags |= FILE_FLAG_XORFIRST;
    }

    if ( !FMOD_strncmp( mHeader.id, "FSB3", 4 ) ) {
        result = mFile->seek( -24, 1 );
        if ( result != FMOD_OK ) {
            return result;
        }
    } else if ( FMOD_strncmp( mHeader.id, "FSB4", 4 ) ) {
        FMOD_strncmp( mHeader.id, "FSB2", 4 );
        return FMOD_ERR_FORMAT;
    }

    mHeader.numsamples = FMOD_SWAPENDIAN_DWORD( mHeader.numsamples );
    mHeader.shdrsize   = FMOD_SWAPENDIAN_DWORD( mHeader.shdrsize );
    mHeader.datasize   = FMOD_SWAPENDIAN_DWORD( mHeader.datasize );
    mHeader.version    = FMOD_SWAPENDIAN_DWORD( mHeader.version );
    mHeader.mode       = FMOD_SWAPENDIAN_DWORD( mHeader.mode );

    if ( mHeader.version < 0x30001 ) {
        return FMOD_ERR_VERSION;
    }

    mSrcDataOffset = 0;
    mFlags        |= 0x2;
    if ( mHeader.mode & FMOD_FSB_SOURCE_SYNCPOINTS ) {
        mFlags |= 0x8;
    }

    numsamples = mHeader.numsamples;
    if ( numsamples < 1 ) {
        return FMOD_ERR_FILE_BAD;
    }

    if ( userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum &&
         userexinfo->numsubsounds == userexinfo->inclusionlistnum ) {
        numsamples = userexinfo->inclusionlistnum;
    }

    if ( mHeader.mode & 0x1 ) {
        return FMOD_ERR_FORMAT;
    }

    mNonInterleaved = ( mHeader.mode & FMOD_FSB_SOURCE_NOTINTERLEAVED ) ? true : false;
    if ( mNonInterleaved ) {
        if ( ( usermode & FMOD_CREATESTREAM ) || ( usermode & FMOD_SOFTWARE ) ) {
            return FMOD_ERR_FORMAT;
        }

        if ( mSystem->mOutput->mDescription.getsamplemaxchannels ) {
            if ( mSystem->mOutput->mDescription.getsamplemaxchannels( mSystem->mOutput, usermode, FMOD_SOUND_FORMAT_NONE ) > 1 ) {
                return FMOD_ERR_FORMAT;
            }
        }
    }

    found   = false;
    current = NULL;

    if ( mHeader.version >= 0x40000 ) {
        FMOD_FSB_HEADER header;

        FMOD_OS_CriticalSection_Enter( gGlobal->mAsyncCrit );

        memcpy( &header, &mHeader, sizeof( FMOD_FSB_HEADER ) );
        header.numsamples = numsamples;

        for ( current = (CodecFSBCache *)gCacheHead.getNext(); current != &gCacheHead;
              current = (CodecFSBCache *)current->getNext() ) {
            if ( !memcmp( &header, &current->mHeader, sizeof( FMOD_FSB_HEADER ) ) ) {
                found = true;
                break;
            }
        }
    }

    if ( found ) {
        FMOD_OS_CriticalSection_Leave( gGlobal->mAsyncCrit );

        while ( current->mStillLoading ) {
            FMOD_OS_Time_Sleep( 5 );
        }

        result = mFile->seek( mHeader.shdrsize, 1 );
        if ( result != FMOD_OK ) {
            return result;
        }

        shdrblock   = current->mShdrData;
        mShdr       = current->mShdr;
        mShdrb      = current->mShdrb;
        mDataOffset = current->mDataOffset;
        current->mShareCount++;
        mCacheEntry = current;
    } else if ( mHeader.version >= 0x40000 ) {
#line 351
        mCacheEntry = new ( FMOD_Memory_Alloc( sizeof( CodecFSBCache ) ) ) CodecFSBCache;
        if ( !mCacheEntry ) {
            return FMOD_ERR_MEMORY;
        }

        mCacheEntry->addBefore( &gCacheHead );
        mCacheEntry->mShareCount = 0;

        memcpy( &mCacheEntry->mHeader, &mHeader, sizeof( FMOD_FSB_HEADER ) );
        if ( numsamples != mHeader.numsamples ) {
            mCacheEntry->mHeader.numsamples = numsamples;
            mCacheEntry->mShdr              = NULL;
            mCacheEntry->mShdrb             = NULL;
            mCacheEntry->mDataOffset        = NULL;
        }

        mCacheEntry->mStillLoading = true;

        FMOD_OS_CriticalSection_Leave( gGlobal->mAsyncCrit );
    }

    if ( !mShdrb && !mShdr ) {
        if ( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) {
#line 381
            mShdrb = (FMOD_FSB_SAMPLE_HEADER_BASIC **)FMOD_Memory_Calloc( numsamples * sizeof( FMOD_FSB_SAMPLE_HEADER_BASIC * ) );
            if ( !mShdrb ) {
                return FMOD_ERR_MEMORY;
            }
        } else {
#line 389
            mShdr = (FMOD_FSB_SAMPLE_HEADER **)FMOD_Memory_Calloc( numsamples * sizeof( FMOD_FSB_SAMPLE_HEADER * ) );
            if ( !mShdr ) {
                return FMOD_ERR_MEMORY;
            }
        }
    }

    if ( !shdrblock ) {
#line 402
        shdrblock = (char *)FMOD_Memory_Calloc( mHeader.shdrsize );
        if ( !shdrblock ) {
            return FMOD_ERR_MEMORY;
        }

        result = mFile->read( shdrblock, 1, mHeader.shdrsize, &rd );
        if ( result != FMOD_OK ) {
#line 411
            FMOD_Memory_Free( shdrblock );
            return result;
        }

        if ( rd != mHeader.shdrsize ) {
#line 416
            FMOD_Memory_Free( shdrblock );
            return FMOD_ERR_FILE_BAD;
        }
    }

    if ( !mDataOffset ) {
#line 427
        mDataOffset = (unsigned int *)FMOD_Memory_Calloc( numsamples * sizeof( unsigned int ) );
        if ( !mDataOffset ) {
#line 430
            FMOD_Memory_Free( shdrblock );
            return FMOD_ERR_MEMORY;
        }
    }

    if ( !found && mCacheEntry ) {
        mCacheEntry->mShdrData = shdrblock;
        if ( numsamples == mHeader.numsamples ) {
            mCacheEntry->mShdr       = mShdr;
            mCacheEntry->mShdrb      = mShdrb;
            mCacheEntry->mDataOffset = mDataOffset;
        }
    }

    offset = mHeader.shdrsize + ( mHeader.version >= 0x40000 ? 0x30 : 0x18 );

    mSrcDataOffset = offset;
    waveformat     = NULL;
    mFirstSample   = NULL;

    if ( ( usermode & ( FMOD_HARDWARE | FMOD_SOFTWARE ) ) && !( mOriginalMode & ( FMOD_HARDWARE | FMOD_SOFTWARE ) ) ) {
        usermode &= ~( FMOD_HARDWARE | FMOD_SOFTWARE );
    }

    if ( ( mMode & ( FMOD_HARDWARE | FMOD_SOFTWARE ) ) && !( mOriginalMode & ( FMOD_HARDWARE | FMOD_SOFTWARE ) ) ) {
        mMode &= ~( FMOD_HARDWARE | FMOD_SOFTWARE );
    }

    mUserMode = usermode;

    soffset       = 0;
    subsoundindex = 0;

    for ( count = 0; count < mHeader.numsamples; count++ ) {
        bool found = true;

        if ( userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum ) {
            int count2;

            for ( count2 = 0; count2 < userexinfo->inclusionlistnum; count2++ ) {
                if ( userexinfo->inclusionlist[count2] >= mHeader.numsamples ) {
                    return FMOD_ERR_INVALID_PARAM;
                }
                if ( userexinfo->inclusionlist[count2] == count ) {
                    break;
                }
            }

            if ( count2 == userexinfo->inclusionlistnum ) {
                found = false;
            }
        }

        if ( ( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) && count != 0 ) {
            FMOD_FSB_SAMPLE_HEADER_BASIC *s = (FMOD_FSB_SAMPLE_HEADER_BASIC *)( shdrblock + soffset );

            if ( found ) {
                mShdrb[subsoundindex]      = s;
                mDataOffset[subsoundindex] = offset;
            }

            if ( !mCacheEntry || !mCacheEntry->mShareCount ) {
                s->lengthsamples         = FMOD_SWAPENDIAN_DWORD( s->lengthsamples );
                s->lengthcompressedbytes = FMOD_SWAPENDIAN_DWORD( s->lengthcompressedbytes );
            }

            soffset  += sizeof( FMOD_FSB_SAMPLE_HEADER_BASIC );
            offset   += s->lengthcompressedbytes;
            mChannels = mFirstSample->numchannels;

            if ( ( mMode & FMOD_HARDWARE ) && mChannels > mSystem->mMaxInputChannels ) {
                return FMOD_ERR_TOOMANYCHANNELS;
            }

            if ( mFirstSample->mode & FSOUND_GCADPCM ) {
                s->lengthsamples = ( s->lengthsamples / 14 ) * 14;
                soffset         += mFirstSample->size - sizeof( FMOD_FSB_SAMPLE_HEADER );
            } else if ( mFirstSample->mode & FSOUND_XMA ) {
                return FMOD_ERR_FORMAT;
            } else if ( mFirstSample->mode & FSOUND_IMAADPCM ) {
                return FMOD_ERR_FORMAT;
            } else if ( ( mFirstSample->mode & FSOUND_MPEG ) && mFirstSample->numchannels > 2 &&
                        !( usermode & FMOD_CREATESTREAM ) ) {
                return FMOD_ERR_TOOMANYCHANNELS;
            }

            if ( userexinfo ) {
                switch ( userexinfo->speakermap ) {
                    case FMOD_SPEAKERMAPTYPE_ALLMONO:
                        mFirstSample->mode |= SOUNDI_CHANNELMASK_ALLMONO >> 18;
                        break;
                    case FMOD_SPEAKERMAPTYPE_ALLSTEREO:
                        mFirstSample->mode |= SOUNDI_CHANNELMASK_ALLSTEREO >> 18;
                        break;
                    case FMOD_SPEAKERMAPTYPE_51_PROTOOLS:
                        mFirstSample->mode |= SOUNDI_CHANNELMASK_51_PROTOOLS >> 14;
                        break;
                }
            }
        } else {
            FMOD_FSB_SAMPLE_HEADER *s = (FMOD_FSB_SAMPLE_HEADER *)( shdrblock + soffset );
            FMOD_FSB_SAMPLE_HEADER  tmpsample;

            if ( count == 0 ) {
                mFirstSample = s;
            }

            if ( found ) {
                if ( !( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) ) {
                    mShdr[subsoundindex] = s;
                }
                if ( s->name[0] ) {
                    mDataOffset[subsoundindex] = offset;
                } else {
                    if ( count == 0 ) {
                        return FMOD_ERR_FILE_BAD;
                    }
                    mDataOffset[subsoundindex] = mDataOffset[subsoundindex - 1];
                }
            }

            memcpy( &tmpsample, s, sizeof( FMOD_FSB_SAMPLE_HEADER ) );

            if ( !mCacheEntry || !mCacheEntry->mShareCount ) {
                unsigned int *__tmp;

                tmpsample.size                  = FMOD_SWAPENDIAN_WORD( tmpsample.size );
                tmpsample.lengthsamples         = FMOD_SWAPENDIAN_DWORD( tmpsample.lengthsamples );
                tmpsample.lengthcompressedbytes = FMOD_SWAPENDIAN_DWORD( tmpsample.lengthcompressedbytes );
                tmpsample.loopstart             = FMOD_SWAPENDIAN_DWORD( tmpsample.loopstart );
                tmpsample.loopend               = FMOD_SWAPENDIAN_DWORD( tmpsample.loopend );
                tmpsample.mode                  = FMOD_SWAPENDIAN_DWORD( tmpsample.mode );
                tmpsample.deffreq               = FMOD_SWAPENDIAN_DWORD( tmpsample.deffreq );
                tmpsample.defvol                = FMOD_SWAPENDIAN_WORD( tmpsample.defvol );
                tmpsample.defpan                = FMOD_SWAPENDIAN_WORD( tmpsample.defpan );
                tmpsample.defpri                = FMOD_SWAPENDIAN_WORD( tmpsample.defpri );
                tmpsample.numchannels           = FMOD_SWAPENDIAN_WORD( tmpsample.numchannels );

                __tmp  = (unsigned int *)&tmpsample.mindistance;
                *__tmp = FMOD_SWAPENDIAN_DWORD( *__tmp );
                __tmp  = (unsigned int *)&tmpsample.maxdistance;
                *__tmp = FMOD_SWAPENDIAN_DWORD( *__tmp );

                tmpsample.size_32bits = FMOD_SWAPENDIAN_DWORD( tmpsample.size_32bits );
                tmpsample.varvol      = FMOD_SWAPENDIAN_WORD( tmpsample.varvol );
                tmpsample.varpan      = FMOD_SWAPENDIAN_WORD( tmpsample.varpan );
            }

            if ( tmpsample.name[0] ) {
                offset += tmpsample.lengthcompressedbytes;
            }

            if ( tmpsample.size == 0xFFFF ) {
                if ( (int)tmpsample.size_32bits < tmpsample.size ) {
                    return FMOD_ERR_UNSUPPORTED;
                }
                soffset += tmpsample.size_32bits;
            } else {
                soffset += tmpsample.size;
            }

            tmpsample.varvol <<= 2;
            tmpsample.varpan <<= 2;

            if ( tmpsample.mindistance == tmpsample.maxdistance ) {
                tmpsample.mindistance = 1.0f;
                tmpsample.maxdistance = 10000.0f;
            }

            memcpy( s, &tmpsample, sizeof( FMOD_FSB_SAMPLE_HEADER ) );

            if ( s->numchannels == 0 ) {
                return FMOD_ERR_FILE_BAD;
            }

            if ( found && s->numchannels > mChannels ) {
                mChannels = s->numchannels;
            }

            if ( ( mMode & FMOD_HARDWARE ) && mChannels > mSystem->mMaxInputChannels ) {
                return FMOD_ERR_TOOMANYCHANNELS;
            }

            if ( s->mode & FSOUND_GCADPCM ) {
                s->lengthsamples = ( s->lengthsamples / 14 ) * 14;
            }
            if ( ( s->mode & FSOUND_XMA ) && !( usermode & FMOD_HARDWARE ) ) {
                return FMOD_ERR_FORMAT;
            }
            if ( s->mode & FSOUND_IMAADPCM ) {
                return FMOD_ERR_FORMAT;
            }
            if ( ( s->mode & FSOUND_MPEG ) && s->numchannels > 2 && !( usermode & FMOD_CREATESTREAM ) ) {
                return FMOD_ERR_TOOMANYCHANNELS;
            }

            if ( usermode & FMOD_3D ) {
                if ( s->mode & FSOUND_HW3D ) {
                    s->mode &= ~FSOUND_HW3D;
                    s->mode |= FSOUND_HW2D;
                } else if ( s->mode & FSOUND_3D ) {
                    s->mode &= ~FSOUND_3D;
                    s->mode |= FSOUND_2D;
                }
            }

            if ( userexinfo ) {
                switch ( userexinfo->speakermap ) {
                    case FMOD_SPEAKERMAPTYPE_ALLMONO:
                        s->mode |= 0x400;
                        break;
                    case FMOD_SPEAKERMAPTYPE_ALLSTEREO:
                        s->mode |= 0x800;
                        break;
                    case FMOD_SPEAKERMAPTYPE_51_PROTOOLS:
                        s->mode |= 0x10000;
                        break;
                }
            }
        }

        if ( found ) {
            subsoundindex++;
        }
    }

    if ( mFirstSample->mode & FSOUND_GCADPCM ) {
        int                count2;
        FMOD_GCADPCMINFO **info;
        FMOD_GCADPCMINFO **info_ptr;

#line 849
        info = (FMOD_GCADPCMINFO **)FMOD_Memory_Calloc( numsamples * sizeof( FMOD_GCADPCMINFO * ) );
        if ( !info ) {
            return FMOD_ERR_MEMORY;
        }

        info_ptr = info;
        soffset  = 0;

        for ( count2 = 0; count2 < mHeader.numsamples; count2++ ) {
            bool found = true;

            if ( userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum ) {
                int count3;

                for ( count3 = 0; count3 < userexinfo->inclusionlistnum; count3++ ) {
                    if ( userexinfo->inclusionlist[count3] == count2 ) {
                        break;
                    }
                }

                if ( count3 == userexinfo->inclusionlistnum ) {
                    found = false;
                }
            }

            if ( ( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) && count2 != 0 ) {
                FMOD_FSB_SAMPLE_HEADER_BASIC *s = (FMOD_FSB_SAMPLE_HEADER_BASIC *)( shdrblock + soffset );

                if ( found ) {
#line 882
                    *info_ptr = (FMOD_GCADPCMINFO *)FMOD_Memory_Calloc( mFirstSample->numchannels * sizeof( FMOD_GCADPCMINFO ) );
                    if ( !*info_ptr ) {
                        return FMOD_ERR_MEMORY;
                    }
                    memcpy( *info_ptr, (char *)s + sizeof( FMOD_FSB_SAMPLE_HEADER_BASIC ),
                            mFirstSample->numchannels * sizeof( FMOD_GCADPCMINFO ) );
                }

                soffset += sizeof( FMOD_FSB_SAMPLE_HEADER_BASIC ) + ( mFirstSample->size - sizeof( FMOD_FSB_SAMPLE_HEADER ) );
            } else {
                FMOD_FSB_SAMPLE_HEADER *s = (FMOD_FSB_SAMPLE_HEADER *)( shdrblock + soffset );

                if ( found ) {
#line 905
                    *info_ptr = (FMOD_GCADPCMINFO *)FMOD_Memory_Calloc( s->numchannels * sizeof( FMOD_GCADPCMINFO ) );
                    if ( !*info_ptr ) {
                        return FMOD_ERR_MEMORY;
                    }
                    memcpy( *info_ptr, (char *)s + sizeof( FMOD_FSB_SAMPLE_HEADER ),
                            s->numchannels * sizeof( FMOD_GCADPCMINFO ) );
                }

                if ( s->size == 0xFFFF ) {
                    if ( (int)s->size_32bits < s->size ) {
                        return FMOD_ERR_UNSUPPORTED;
                    }
                    soffset += s->size_32bits;
                } else {
                    soffset += s->size;
                }
            }

            if ( found ) {
                info_ptr++;
            }
        }

        plugindata = info;
    } else {
        if ( mFirstSample->mode & FSOUND_XMA ) {
            return FMOD_ERR_FORMAT;
        }
        if ( mFirstSample->mode & FSOUND_IMAADPCM ) {
            return FMOD_ERR_FORMAT;
        }
        if ( mFirstSample->mode & FSOUND_MPEG ) {
            return FMOD_ERR_FORMAT;
        }
        if ( mFirstSample->mode & FSOUND_VAG ) {
            return FMOD_ERR_FORMAT;
        }
        if ( mFirstSample->mode & FSOUND_CELT ) {
            return FMOD_ERR_FORMAT;
        }
    }

    if ( mCacheEntry ) {
        mCacheEntry->mStillLoading = false;
    }

    if ( !( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) ) {
        int subsoundcount = 0;
        soffset           = 0;

        for ( count = 0; count < mHeader.numsamples && subsoundcount < numsamples; count++ ) {
            int                     headersize = sizeof( FMOD_FSB_SAMPLE_HEADER );
            FMOD_FSB_SAMPLE_HEADER *s          = (FMOD_FSB_SAMPLE_HEADER *)( shdrblock + soffset );
            bool                    found      = true;

            if ( userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum ) {
                int count2;

                for ( count2 = 0; count2 < userexinfo->inclusionlistnum; count2++ ) {
                    if ( userexinfo->inclusionlist[count2] == count ) {
                        break;
                    }
                }

                if ( count2 == userexinfo->inclusionlistnum ) {
                    found = false;
                }
            }

            if ( mFirstSample->mode & FSOUND_GCADPCM ) {
                headersize = s->numchannels * sizeof( FMOD_GCADPCMINFO ) + sizeof( FMOD_FSB_SAMPLE_HEADER );
            }

            if ( ( s->mode & FSOUND_FSB_HAS_SYNCPOINTS ) && found ) {
                char *syncpointdata = (char *)s + headersize;

                if ( !FMOD_strncmp( syncpointdata, "SYNC", 4 ) ) {
                    if ( !mSyncPointData ) {
#line 1436
                        mSyncPointData = (char **)FMOD_Memory_Calloc( numsamples * sizeof( char * ) );
                        if ( !mSyncPointData ) {
                            return FMOD_ERR_MEMORY;
                        }
                    }

                    mSyncPointData[subsoundcount] = syncpointdata;
                }
            }

            if ( s->size == 0xFFFF ) {
                if ( (int)s->size_32bits < s->size ) {
                    return FMOD_ERR_UNSUPPORTED;
                }
                soffset += s->size_32bits;
            } else {
                soffset += s->size;
            }

            if ( found ) {
                subsoundcount++;
            }
        }
    }

    if ( !( usermode & FMOD_CREATECOMPRESSEDSAMPLE ) ) {
        if ( mReadBufferLength ) {
#line 1480
            mReadBuffer = (unsigned char *)FMOD_Memory_Calloc( mReadBufferLength );
            if ( !mReadBuffer ) {
                return FMOD_ERR_MEMORY;
            }
        }

        if ( mPCMBufferLengthBytes ) {
#line 1489
            mPCMBufferMemory = (unsigned char *)FMOD_Memory_Calloc( mPCMBufferLengthBytes + 16 );
            if ( !mPCMBufferMemory ) {
                return FMOD_ERR_MEMORY;
            }
            mPCMBuffer = (unsigned char *)( ( (unsigned int)mPCMBufferMemory + 15 ) & ~15 );
        }
    }

    numsubsounds = numsamples;

    if ( userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum &&
         userexinfo->numsubsounds == userexinfo->inclusionlistnum ) {
        mHeader.numsamples           = numsamples;
        userexinfo->inclusionlist    = NULL;
        userexinfo->inclusionlistnum = 0;
    }

    return result;
} // 0x804944FC

/*
====================
CodecFSB::closeInternal
====================
*/
FMOD_RESULT CodecFSB::closeInternal() {
    if ( mCacheEntry ) {
        if ( mCacheEntry->mShdrData ) {
            mFirstSample = NULL;
        }
        if ( mCacheEntry->mShdr ) {
            mShdr = NULL;
        }
        if ( mCacheEntry->mShdrb ) {
            mShdrb = NULL;
        }
        if ( mCacheEntry->mDataOffset ) {
            mDataOffset = NULL;
        }

        FMOD_OS_CriticalSection_Enter( gGlobal->mAsyncCrit );

        if ( mCacheEntry->mShareCount == 0 ) {
            if ( mCacheEntry->mShdrData ) {
#line 1696
                FMOD_Memory_Free( mCacheEntry->mShdrData );
            }
            if ( mCacheEntry->mShdr ) {
#line 1700
                FMOD_Memory_Free( mCacheEntry->mShdr );
            }
            if ( mCacheEntry->mShdrb ) {
#line 1704
                FMOD_Memory_Free( mCacheEntry->mShdrb );
            }
            if ( mCacheEntry->mDataOffset ) {
#line 1708
                FMOD_Memory_Free( mCacheEntry->mDataOffset );
            }
            mCacheEntry->removeNode();
#line 1712
            FMOD_Memory_Free( mCacheEntry );
            mCacheEntry = NULL;
        } else {
            mCacheEntry->mShareCount--;
        }

        FMOD_OS_CriticalSection_Leave( gGlobal->mAsyncCrit );
    }

    if ( mFirstSample ) {
#line 1726
        FMOD_Memory_Free( mFirstSample );
        mFirstSample = NULL;
    }
    if ( mShdr ) {
#line 1731
        FMOD_Memory_Free( mShdr );
        mShdr = NULL;
    }
    if ( mShdrb ) {
#line 1736
        FMOD_Memory_Free( mShdrb );
        mShdrb = NULL;
    }
    if ( mDataOffset ) {
#line 1741
        FMOD_Memory_Free( mDataOffset );
        mDataOffset = NULL;
    }
    if ( mSyncPointData ) {
#line 1746
        FMOD_Memory_Free( mSyncPointData );
        mSyncPointData = NULL;
    }
    if ( mPCMBufferMemory ) {
#line 1751
        FMOD_Memory_Free( mPCMBufferMemory );
        mPCMBufferMemory = NULL;
        mPCMBuffer       = NULL;
    }
    mPCMBufferLengthBytes = 0;

    if ( mReadBuffer ) {
#line 1758
        FMOD_Memory_Free( mReadBuffer );
        mReadBuffer = NULL;
    }
    mReadBufferLength = 0;

    {
        FMOD_GCADPCMINFO **info = (FMOD_GCADPCMINFO **)plugindata;

        if ( info ) {
            int count;

            for ( count = 0; count < mHeader.numsamples; count++ ) {
                if ( info[count] ) {
#line 1773
                    FMOD_Memory_Free( info[count] );
                    info[count] = NULL;
                }
            }
        }

        if ( plugindata ) {
#line 1782
            FMOD_Memory_Free( plugindata );
            plugindata = NULL;
        }
    }

    return FMOD_OK;
} // 0x80495900

/*
====================
CodecFSB::readInternal
====================
*/
FMOD_RESULT CodecFSB::readInternal( void *buffer, unsigned int sizebytes, unsigned int *bytesread ) {
    unsigned int          mode;
    FMOD_RESULT           result;
    unsigned int          bytesreadinternal;
    FMOD_CODEC_WAVEFORMAT waveformat;

    if ( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) {
        mode = mFirstSample->mode;
    } else {
        mode = mShdr[mCurrentIndex]->mode;
    }

    getWaveFormatInternal( mCurrentIndex, &waveformat );

    result = mFile->read( buffer, 1, ( sizebytes / (unsigned int)mChannels ) * waveformat.channels, &bytesreadinternal );
    if ( result != FMOD_OK && result != FMOD_ERR_FILE_EOF ) {
        return result;
    }

    if ( waveformat.format == FMOD_SOUND_FORMAT_PCM8 ) {
        unsigned int   len = bytesreadinternal >> 3;
        unsigned char *src = (unsigned char *)buffer;

        while ( len ) {
            src[0] ^= 0x80;
            src[1] ^= 0x80;
            src[2] ^= 0x80;
            src[3] ^= 0x80;
            src[4] ^= 0x80;
            src[5] ^= 0x80;
            src[6] ^= 0x80;
            src[7] ^= 0x80;
            src    += 8;
            len--;
        }

        len = bytesreadinternal & 7;
        while ( len ) {
            *src++ ^= 0x80;
            len--;
        }
    }

    if ( !( mHeader.mode & FMOD_FSB_SOURCE_BIGENDIANPCM ) ) {
        if ( waveformat.format == FMOD_SOUND_FORMAT_PCM16 ) {
            short       *wptr = (short *)buffer;
            unsigned int count;

            for ( count = 0; count < ( bytesreadinternal >> 1 ); count++ ) {
                wptr[count] = FMOD_SWAPENDIAN_WORD( wptr[count] );
            }
        } else if ( waveformat.format == FMOD_SOUND_FORMAT_PCMFLOAT ) {
            unsigned int *wptr = (unsigned int *)buffer;
            unsigned int  count;

            for ( count = 0; count < ( bytesreadinternal >> 1 ); count++ ) {
                wptr[count] = FMOD_SWAPENDIAN_DWORD( wptr[count] );
            }
        }
    }

    if ( waveformat.channels < mChannels ) {
        int   count, block;
        int   blocksize, numblocks;
        char *srcptr, *destptr;

        if ( ( mode & FSOUND_IMAADPCM ) && waveformat.format == FMOD_SOUND_FORMAT_IMAADPCM && mChannels == 2 ) {
            blocksize = 4;
        } else if ( waveformat.format == FMOD_SOUND_FORMAT_GCADPCM ) {
            blocksize = 2;
        } else if ( ( mode & FSOUND_VAG ) && waveformat.format == FMOD_SOUND_FORMAT_PCM16 ) {
            blocksize = 2;
        } else {
            blocksize = waveformat.blockalign / waveformat.channels;
        }

        srcptr    = (char *)buffer + bytesreadinternal - blocksize * waveformat.channels;
        numblocks = bytesreadinternal / ( blocksize * waveformat.channels );
        destptr   = (char *)buffer + ( bytesreadinternal / waveformat.channels ) * mChannels - blocksize * mChannels;

        if ( blocksize == 1 ) {
            for ( block = 0; block < numblocks; block++ ) {
                int srcchannel = waveformat.channels - 1;
                for ( count = mChannels - 1; count >= 0; count-- ) {
                    if ( count > srcchannel ) {
                        destptr[count] = 0;
                    } else {
                        destptr[count] = srcptr[srcchannel--];
                    }
                }
                srcptr  -= waveformat.channels;
                destptr -= mChannels;
            }
        } else if ( blocksize == 2 ) {
            for ( block = 0; block < numblocks; block++ ) {
                int    srcchannel = waveformat.channels - 1;
                short *srcptrw    = (short *)srcptr + srcchannel;
                short *destptrw   = (short *)destptr;

                for ( count = mChannels - 1; count >= 0; count-- ) {
                    if ( count > srcchannel ) {
                        destptrw[count] = 0;
                    } else {
                        destptrw[count] = *srcptrw;
                        srcptrw--;
                        srcchannel--;
                    }
                }
                srcptr  -= 2 * waveformat.channels;
                destptr -= 2 * mChannels;
            }
        } else if ( blocksize == 4 ) {
            for ( block = 0; block < numblocks; block++ ) {
                int  srcchannel = waveformat.channels - 1;
                int *srcptrd    = (int *)srcptr + srcchannel;
                int *destptrd   = (int *)destptr;

                for ( count = mChannels - 1; count >= 0; count-- ) {
                    if ( count > srcchannel ) {
                        destptrd[count] = 0;
                    } else {
                        destptrd[count] = *srcptrd;
                        srcptrd--;
                        srcchannel--;
                    }
                }
                srcptr  -= 4 * waveformat.channels;
                destptr -= 4 * mChannels;
            }
        } else {
            for ( block = 0; block < numblocks; block++ ) {
                int srcchannel = waveformat.channels - 1;

                for ( count = mChannels - 1; count >= 0; count-- ) {
                    if ( count > srcchannel ) {
                        memset( destptr + count * blocksize, 0, blocksize );
                    } else {
                        memcpy( destptr + count * blocksize, srcptr + srcchannel * blocksize, blocksize );
                        srcchannel--;
                    }
                }
                srcptr  -= blocksize * waveformat.channels;
                destptr -= blocksize * mChannels;
            }
        }

        *bytesread = ( bytesreadinternal * mChannels ) / waveformat.channels;
    } else {
        *bytesread = bytesreadinternal;
    }

    return result;
} // 0x80495C78

/*
====================
CodecFSB::setPositionInternal
====================
*/
FMOD_RESULT CodecFSB::setPositionInternal( int subsound, unsigned int position, unsigned int postype ) {
    FMOD_RESULT result;

    if ( subsound < 0 || ( numsubsounds != 0 && subsound >= numsubsounds ) ) {
        return FMOD_ERR_INVALID_POSITION;
    }

    if ( mFile->mFlags & FILE_FLAG_SEEKABLE ) {
        unsigned int          pos = 0;
        FMOD_CODEC_WAVEFORMAT waveformat;

        if ( subsound != mCurrentIndex ) {
            mCurrentIndex = subsound;
        }

        getWaveFormatInternal( mCurrentIndex, &waveformat );

        if ( postype == FMOD_TIMEUNIT_RAWBYTES ) {
            return mFile->seek( mDataOffset[mCurrentIndex] + position, 0 );
        }

        result = SoundI::getBytesFromSamples( position, &pos, waveformat.channels, waveformat.format );
        if ( result != FMOD_OK ) {
            return result;
        }

        return mFile->seek( mDataOffset[mCurrentIndex] + pos, 0 );
    }

    return FMOD_OK;
} // 0x80496288

/*
====================
CodecFSB::getPositionInternal
====================
*/
FMOD_RESULT CodecFSB::getPositionInternal( unsigned int *position, unsigned int postype ) {
    FMOD_RESULT           result;
    unsigned int          pos;
    FMOD_CODEC_WAVEFORMAT waveformat;

    getWaveFormatInternal( mCurrentIndex, &waveformat );

    result = mFile->tell( &pos );
    if ( result != FMOD_OK ) {
        return result;
    }

    pos -= mDataOffset[mCurrentIndex];

    if ( postype == FMOD_TIMEUNIT_PCM && waveformat.format == FMOD_SOUND_FORMAT_GCADPCM ) {
        SoundI::getSamplesFromBytes( pos, position, waveformat.channels, waveformat.format );
    } else {
        return FMOD_ERR_INVALID_PARAM;
    }

    return FMOD_OK;
} // 0x804964EC

/*
====================
CodecFSB::soundcreateInternal
====================
*/
FMOD_RESULT CodecFSB::soundcreateInternal( int subsound, FMOD_SOUND *sound ) {
    FMOD_RESULT           result;
    SoundI               *s = (SoundI *)sound;
    FMOD_CODEC_WAVEFORMAT waveformat;

    getWaveFormatInternal( subsound, &waveformat );

    if ( !( mMode & FMOD_CREATESTREAM ) ) {
        mChannels = waveformat.channels;
    }

    {
        FMOD_FSB_SAMPLE_HEADER tmp;
        float                  pan;

        memcpy( &tmp, ( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) ? mFirstSample : mShdr[subsound],
                sizeof( FMOD_FSB_SAMPLE_HEADER ) );

        if ( tmp.defpan == 0 ) {
            pan = -1.0f;
        } else if ( tmp.defpan == 255 ) {
            pan = 1.0f;
        } else if ( tmp.defpan == 128 ) {
            pan = 0.0f;
        } else {
            pan = ( 2.0f * ( (float)tmp.defpan / 255.0f ) ) - 1.0f;
        }

        result = s->setDefaults( (float)tmp.deffreq, (float)tmp.defvol / 255.0f, pan, tmp.defpri );
        if ( result != FMOD_OK ) {
            return result;
        }

        result = s->set3DMinMaxDistance( tmp.mindistance, tmp.maxdistance );
        if ( result != FMOD_OK && result != FMOD_ERR_NEEDS3D ) {
            return result;
        }
    }

    if ( mSyncPointData ) {
        int numsyncpoints;
        int count;

        if ( !mSyncPointData[subsound] ) {
            result        = FMOD_OK;
            numsyncpoints = 0;
        } else {
            result        = FMOD_OK;
            numsyncpoints = FMOD_SWAPENDIAN_DWORD( *(int *)( mSyncPointData[subsound] + 4 ) );
        }

        if ( result == FMOD_OK ) {
            for ( count = 0; count < numsyncpoints; count++ ) {
                char *name;
                int   offset;

                if ( mShdr[subsound]->mode & FSOUND_SYNCPOINTS_NONAMES ) {
                    offset = FMOD_SWAPENDIAN_DWORD( *(int *)( mSyncPointData[subsound] + 8 + count * 4 ) );
                    name   = NULL;
                } else {
                    offset = FMOD_SWAPENDIAN_DWORD( *(int *)( mSyncPointData[subsound] + 8 + count * 0x104 ) );
                    name   = mSyncPointData[subsound] + 8 + count * 0x104 + 4;
                }

                s->addSyncPointInternal( offset, FMOD_TIMEUNIT_PCM, name, NULL, subsound, false );
            }

            s->syncPointFixIndicies();
        }
    }

    return FMOD_OK;
} // 0x804966CC

/*
====================
CodecFSB::getWaveFormatInternal
====================
*/
FMOD_RESULT CodecFSB::getWaveFormatInternal( int index, FMOD_CODEC_WAVEFORMAT *waveformat_out ) {
    memset( waveformat_out, 0, sizeof( FMOD_CODEC_WAVEFORMAT ) );

    if ( mHeader.mode & FMOD_FSB_SOURCE_BASICHEADERS ) {
        unsigned int mode = 0;

        if ( ( mFirstSample->mode & FSOUND_HW3D ) || ( mFirstSample->mode & FSOUND_HW2D ) ) {
            mode |= FMOD_HARDWARE;
            if ( mFirstSample->mode & FSOUND_HW2D ) {
                mode |= FMOD_2D;
            }
            if ( mFirstSample->mode & FSOUND_HW3D ) {
                mode |= FMOD_3D;
            }
        } else {
            mode |= FMOD_SOFTWARE;
            if ( mFirstSample->mode & FSOUND_2D ) {
                mode |= FMOD_2D;
            }
            if ( mFirstSample->mode & FSOUND_3D ) {
                mode |= FMOD_3D;
            }
        }

        waveformat_out->mode = mode;
        FMOD_strncpy( waveformat_out->name, mFirstSample->name, sizeof( waveformat_out->name ) );
        waveformat_out->channels  = mFirstSample->numchannels;
        waveformat_out->frequency = mFirstSample->deffreq;

        if ( mFirstSample->mode & FSOUND_8BITS ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_PCM8;
        } else if ( mFirstSample->mode & FSOUND_16BITS ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
        } else if ( mFirstSample->mode & FSOUND_32BITS ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_PCMFLOAT;
        } else if ( mFirstSample->mode & FSOUND_IMAADPCM ) {
            return FMOD_ERR_FORMAT;
        } else if ( mFirstSample->mode & FSOUND_VAG ) {
            return FMOD_ERR_FORMAT;
        } else if ( mFirstSample->mode & FSOUND_GCADPCM ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_GCADPCM;
        }

        if ( !waveformat_out->blockalign ) {
            if ( waveformat_out->format == FMOD_SOUND_FORMAT_GCADPCM ) {
                waveformat_out->blockalign = waveformat_out->channels * 32;
            } else {
                SoundI::getBytesFromSamples( 1, (unsigned int *)&waveformat_out->blockalign, waveformat_out->channels,
                                             waveformat_out->format );
            }
        }

        if ( index ) {
            waveformat_out->lengthbytes = mShdrb[index]->lengthcompressedbytes;
            waveformat_out->lengthpcm   = mShdrb[index]->lengthsamples;
        } else if ( mShdrb[index] ) {
            waveformat_out->lengthbytes = mShdrb[index]->lengthcompressedbytes;
            waveformat_out->lengthpcm   = mShdrb[index]->lengthsamples;
        } else {
            waveformat_out->lengthpcm   = mFirstSample->lengthsamples;
            waveformat_out->lengthbytes = mFirstSample->lengthcompressedbytes;
        }

        if ( ( mFirstSample->mode & 0x00010C00 ) == 0x400 ) {
            waveformat_out->channelmask = SOUNDI_CHANNELMASK_ALLMONO;
        } else if ( ( mFirstSample->mode & 0x00010C00 ) == 0x800 ) {
            waveformat_out->channelmask = SOUNDI_CHANNELMASK_ALLSTEREO;
        } else if ( ( mFirstSample->mode & 0x00010C00 ) == 0x10000 ) {
            waveformat_out->channelmask = SOUNDI_CHANNELMASK_51_PROTOOLS;
        }
    } else {
        unsigned int mode = 0;

        if ( ( mShdr[index]->mode & FSOUND_HW3D ) || ( mShdr[index]->mode & FSOUND_HW2D ) ) {
            mode |= FMOD_HARDWARE;
            if ( mShdr[index]->mode & FSOUND_HW2D ) {
                mode |= FMOD_2D;
            }
            if ( mShdr[index]->mode & FSOUND_HW3D ) {
                mode |= FMOD_3D;
            }
        } else {
            mode |= FMOD_SOFTWARE;
            if ( mShdr[index]->mode & FSOUND_2D ) {
                mode |= FMOD_2D;
            }
            if ( mShdr[index]->mode & FSOUND_3D ) {
                mode |= FMOD_3D;
            }
        }

        if ( mShdr[index]->mode & FSOUND_LOOP_NORMAL ) {
            mode |= FMOD_LOOP_NORMAL;
        } else if ( mShdr[index]->mode & FSOUND_LOOP_BIDI ) {
            mode |= FMOD_LOOP_BIDI;
        }

        waveformat_out->mode = mode;
        FMOD_strncpy( waveformat_out->name, mShdr[index]->name, sizeof( waveformat_out->name ) );
        memset( waveformat_out->name + sizeof( mShdr[index]->name ), 0,
                sizeof( waveformat_out->name ) - sizeof( mShdr[index]->name ) );

        waveformat_out->channels    = mShdr[index]->numchannels;
        waveformat_out->frequency   = mShdr[index]->deffreq;
        waveformat_out->lengthpcm   = mShdr[index]->lengthsamples;
        waveformat_out->loopstart   = mShdr[index]->loopstart;
        waveformat_out->loopend     = mShdr[index]->loopend;
        waveformat_out->lengthbytes = mShdr[index]->lengthcompressedbytes;

        if ( mShdr[index]->mode & FSOUND_8BITS ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_PCM8;
        } else if ( mShdr[index]->mode & FSOUND_16BITS ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
        } else if ( mShdr[index]->mode & FSOUND_32BITS ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_PCMFLOAT;
        } else if ( mShdr[index]->mode & FSOUND_IMAADPCM ) {
            return FMOD_ERR_FORMAT;
        } else if ( mShdr[index]->mode & FSOUND_VAG ) {
            return FMOD_ERR_FORMAT;
        } else if ( mShdr[index]->mode & FSOUND_GCADPCM ) {
            waveformat_out->format = FMOD_SOUND_FORMAT_GCADPCM;
        }

        if ( !waveformat_out->blockalign ) {
            if ( waveformat_out->format == FMOD_SOUND_FORMAT_GCADPCM ) {
                waveformat_out->blockalign = waveformat_out->channels * 32;
            } else {
                SoundI::getBytesFromSamples( 1, (unsigned int *)&waveformat_out->blockalign, waveformat_out->channels,
                                             waveformat_out->format );
            }
        }

        if ( ( mShdr[index]->mode & 0x00010C00 ) == 0x400 ) {
            waveformat_out->channelmask = SOUNDI_CHANNELMASK_ALLMONO;
        } else if ( ( mShdr[index]->mode & 0x00010C00 ) == 0x800 ) {
            waveformat_out->channelmask = SOUNDI_CHANNELMASK_ALLSTEREO;
        } else if ( ( mShdr[index]->mode & 0x00010C00 ) == 0x10000 ) {
            waveformat_out->channelmask = SOUNDI_CHANNELMASK_51_PROTOOLS;
        }
    }

    if ( !waveformat_out->channelmask ) {
        if ( waveformat_out->channels == 4 ) {
            waveformat_out->channelmask = 0x33;
        } else if ( waveformat_out->channels == 6 ) {
            waveformat_out->channelmask = 0x3F;
        }
    }

    return FMOD_OK;
} // 0x8049694C

/*
====================
CodecFSB::openCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::openCallback( FMOD_CODEC_STATE *codec_state, FMOD_MODE usermode,
                                               FMOD_CREATESOUNDEXINFO *userexinfo ) {
    return static_cast<CodecFSB *>( codec_state )->openInternal( usermode, userexinfo );
} // 0x80497008

/*
====================
CodecFSB::closeCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::closeCallback( FMOD_CODEC_STATE *codec_state ) {
    return static_cast<CodecFSB *>( codec_state )->closeInternal();
} // 0x80497018

/*
====================
CodecFSB::readCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::readCallback( FMOD_CODEC_STATE *codec_state, void *buffer, unsigned int sizebytes,
                                               unsigned int *bytesread ) {
    return static_cast<CodecFSB *>( codec_state )->readInternal( buffer, sizebytes, bytesread );
} // 0x80497028

/*
====================
CodecFSB::setPositionCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::setPositionCallback( FMOD_CODEC_STATE *codec_state, int subsound,
                                                      unsigned int position, unsigned int postype ) {
    return static_cast<CodecFSB *>( codec_state )->setPositionInternal( subsound, position, postype );
} // 0x80497038

/*
====================
CodecFSB::getPositionCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::getPositionCallback( FMOD_CODEC_STATE *codec_state, unsigned int *position,
                                                      unsigned int postype ) {
    CodecFSB *fsb = static_cast<CodecFSB *>( codec_state );
    return fsb->getPositionInternal( position, postype );
} // 0x80497048

/*
====================
CodecFSB::soundcreateCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::soundcreateCallback( FMOD_CODEC_STATE *codec_state, int subsound, FMOD_SOUND *sound ) {
    return static_cast<CodecFSB *>( codec_state )->soundcreateInternal( subsound, sound );
} // 0x80497238

/*
====================
CodecFSB::getWaveFormatCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::getWaveFormatCallback( FMOD_CODEC_STATE *codec_state, int index,
                                                        FMOD_CODEC_WAVEFORMAT *waveformat ) {
    return static_cast<CodecFSB *>( codec_state )->getWaveFormatInternal( index, waveformat );
} // 0x80497248

/*
====================
CodecFSB::resetCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::resetCallback( FMOD_CODEC_STATE *codec_state ) {
    return FMOD_OK;
} // 0x80497258

/*
====================
CodecFSB::canPointCallback
====================
*/
FMOD_RESULT F_CALLBACK CodecFSB::canPointCallback( FMOD_CODEC_STATE *codec_state ) {
    return FMOD_OK;
} // 0x80497260

} // namespace FMOD
