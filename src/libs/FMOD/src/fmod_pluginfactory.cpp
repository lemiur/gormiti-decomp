// Reference: SHSM src/fmod/fmod_pluginfactory.cpp
// Parked (NonMatching): 23/23 exact; layout wall: retail emits Codec's weak defaultMetaData, defaultFileSeek and defaultFileRead first, in reverse order, as an unused file-static object initialised with them would; no such object is evidenced, so this source emits them after createCodec.
/*
 * fmod_pluginfactory.cpp: FMOD::PluginFactory, the lists of DSP units, codecs and outputs a system can
 * create. Allocation tags carry the original file's line numbers (#line, from the target's constants and
 * the Final ELF's line table). Codec's default callbacks are inline in fmod_codeci.h and emitted here.
 */
// Unit name and boundary: Gormiti link map (fmodex.a fmod_pluginfactory.obj)

#include <new>
#include <string.h>

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_codec_raw.h>
#include <libs/FMOD/src/fmod_codeci.h>
#include <libs/FMOD/src/fmod_dsp_codec.h>
#include <libs/FMOD/src/fmod_dsp_resampler.h>
#include <libs/FMOD/src/fmod_dsp_resampler_multiinput.h>
#include <libs/FMOD/src/fmod_dsp_soundcard.h>
#include <libs/FMOD/src/fmod_dsp_wavetable.h>
#include <libs/FMOD/src/fmod_dspi.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_output.h>
#include <libs/FMOD/src/fmod_output_polled.h>
#include <libs/FMOD/src/fmod_pluginfactory.h>
#include <libs/FMOD/src/fmod_string.h>

namespace FMOD {

/*
====================
PluginFactory::PluginFactory

The three lists start empty and the first handle is 1.
====================
*/
PluginFactory::PluginFactory() {
    mSystem              = NULL;
    mCurrentPluginHandle = 1;

    memset( mPluginPath, 0, sizeof( mPluginPath ) );

    mDSPHead.initNode();
    mCodecHead.initNode();
    mOutputHead.initNode();
} // 0x804685A4

/*
====================
PluginFactory::release

Unloads every codec, DSP unit and output, then frees the factory itself.
====================
*/
FMOD_RESULT PluginFactory::release() {
    FMOD_RESULT result;
    int         count;
    int         numcodecs;
    int         numdsps;
    int         numoutputs;

    result = getNumCodecs( &numcodecs );
    if ( result != FMOD_OK ) {
        return result;
    }

    for ( count = 0; count < numcodecs; count++ ) {
        unsigned int handle;

        result = getCodecHandle( 0, &handle );
        result = unloadPlugin( handle );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    result = getNumDSPs( &numdsps );
    if ( result != FMOD_OK ) {
        return result;
    }

    for ( count = 0; count < numdsps; count++ ) {
        unsigned int handle;

        result = getDSPHandle( 0, &handle );
        result = unloadPlugin( handle );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    result = getNumOutputs( &numoutputs );
    if ( result != FMOD_OK ) {
        return result;
    }

    for ( count = 0; count < numoutputs; count++ ) {
        unsigned int handle;

        result = getOutputHandle( 0, &handle );
        result = unloadPlugin( handle );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

#line 153
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // 0x80468668

/*
====================
PluginFactory::setSystem
====================
*/
FMOD_RESULT PluginFactory::setSystem( SystemI *system ) {
    mSystem = system;

    return FMOD_OK;
} // 0x804688B8

/*
====================
PluginFactory::setPluginPath

The directory plugins are loaded from; it must fit mPluginPath.
====================
*/
FMOD_RESULT PluginFactory::setPluginPath( const char *path ) {
    if ( FMOD_strlen( path ) >= (int)sizeof( mPluginPath ) ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    FMOD_strncpy( mPluginPath, path, sizeof( mPluginPath ) );

    return FMOD_OK;
} // 0x804688C4

/*
====================
PluginFactory::unloadPlugin

Takes the plugin registered under handle out of whichever list holds it and frees its description.
====================
*/
FMOD_RESULT PluginFactory::unloadPlugin( unsigned int handle ) {
    FMOD_RESULT                 result;
    FMOD_OUTPUT_DESCRIPTION_EX *output;
    FMOD_CODEC_DESCRIPTION_EX  *codec;
    FMOD_DSP_DESCRIPTION_EX    *dsp;

    result = getOutput( handle, &output );
    if ( result == FMOD_OK ) {
        output->removeNode();
#line 594
        FMOD_Memory_Free( output );
        return FMOD_OK;
    }

    if ( result == FMOD_ERR_PLUGIN_MISSING ) {
        result = getCodec( handle, &codec );
        if ( result == FMOD_OK ) {
            codec->removeNode();
#line 609
            FMOD_Memory_Free( codec );
        } else if ( result == FMOD_ERR_PLUGIN_MISSING ) {
            result = getDSP( handle, &dsp );
            if ( result == FMOD_OK ) {
                dsp->removeNode();
#line 633
                FMOD_Memory_Free( dsp );
            }
        }
    }

    return result;
} // 0x80468924

/*
====================
PluginFactory::registerCodec

Adds a copy of the codec description to the list, ahead of the first codec of higher priority, and
hands back its handle.
====================
*/
FMOD_RESULT PluginFactory::registerCodec( FMOD_CODEC_DESCRIPTION_EX *description, unsigned int *handle,
                                          unsigned int priority ) {
    FMOD_CODEC_DESCRIPTION_EX *newcodec;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

#line 666
    newcodec = new ( FMOD_Memory_Calloc( sizeof( FMOD_CODEC_DESCRIPTION_EX ) ) ) FMOD_CODEC_DESCRIPTION_EX;
    if ( !newcodec ) {
        return FMOD_ERR_MEMORY;
    }

    newcodec->name                    = description->name;
    newcodec->version                 = description->version;
    newcodec->timeunits               = description->timeunits;
    newcodec->defaultasstream         = description->defaultasstream;
    newcodec->open                    = description->open;
    newcodec->close                   = description->close;
    newcodec->read                    = description->read;
    newcodec->getlength               = description->getlength;
    newcodec->setposition             = description->setposition;
    newcodec->getposition             = description->getposition;
    newcodec->soundcreate             = description->soundcreate;
    newcodec->getwaveformat           = description->getwaveformat;
    newcodec->mType                   = description->mType;
    newcodec->mSize                   = description->mSize;
    newcodec->mModule                 = description->mModule;
    newcodec->reset                   = description->reset;
    newcodec->canpoint                = description->canpoint;
    newcodec->getmusicnumchannels     = description->getmusicnumchannels;
    newcodec->setmusicchannelvolume   = description->setmusicchannelvolume;
    newcodec->getmusicchannelvolume   = description->getmusicchannelvolume;
    newcodec->gethardwaremusicchannel = description->gethardwaremusicchannel;
    newcodec->update                  = description->update;
    newcodec->getmemoryused           = description->getmemoryused;

    newcodec->mHandle = mCurrentPluginHandle++;

    newcodec->addSorted( &mCodecHead, priority );

    if ( handle ) {
        *handle = newcodec->mHandle;
    }

    return FMOD_OK;
} // 0x80468B58

/*
====================
PluginFactory::registerCodec

The public-description form of registerCodec: adds a codec built from an FMOD_CODEC_DESCRIPTION. No
copy in retail (Gormiti map: UNUSED); the body is compiled, since the target's .data holds the file-name
tag of its allocation. Modelled on its live twin registerCodec( FMOD_CODEC_DESCRIPTION_EX * ); which
fields it sets beyond the public ones is unconfirmed.
====================
*/
FMOD_RESULT PluginFactory::registerCodec( FMOD_CODEC_DESCRIPTION *description, unsigned int *handle,
                                          unsigned int priority ) {
    FMOD_CODEC_DESCRIPTION_EX *newcodec;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    newcodec = new ( FMOD_Memory_Calloc( sizeof( FMOD_CODEC_DESCRIPTION_EX ) ) ) FMOD_CODEC_DESCRIPTION_EX;
    if ( !newcodec ) {
        return FMOD_ERR_MEMORY;
    }

    newcodec->name            = description->name;
    newcodec->version         = description->version;
    newcodec->timeunits       = description->timeunits;
    newcodec->defaultasstream = description->defaultasstream;
    newcodec->open            = description->open;
    newcodec->close           = description->close;
    newcodec->read            = description->read;
    newcodec->getlength       = description->getlength;
    newcodec->setposition     = description->setposition;
    newcodec->getposition     = description->getposition;
    newcodec->soundcreate     = description->soundcreate;
    newcodec->getwaveformat   = description->getwaveformat;

    newcodec->mHandle = mCurrentPluginHandle++;

    newcodec->addSorted( &mCodecHead, priority );

    if ( handle ) {
        *handle = newcodec->mHandle;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped)

/*
====================
PluginFactory::registerDSP

Adds a copy of the DSP description to the end of the list and hands back its handle. No copy in retail
(Gormiti map: UNUSED); the body is compiled, since the target's .data holds the file-name tag of its
allocation. Modelled on its live twin registerOutput; the copy of each field is unconfirmed.
====================
*/
FMOD_RESULT PluginFactory::registerDSP( FMOD_DSP_DESCRIPTION_EX *description, unsigned int *handle ) {
    FMOD_DSP_DESCRIPTION_EX *newdsp;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    newdsp = new ( FMOD_Memory_Calloc( sizeof( FMOD_DSP_DESCRIPTION_EX ) ) ) FMOD_DSP_DESCRIPTION_EX;
    if ( !newdsp ) {
        return FMOD_ERR_MEMORY;
    }

    FMOD_strncpy( newdsp->name, description->name, sizeof( newdsp->name ) );
    newdsp->version               = description->version;
    newdsp->channels              = description->channels;
    newdsp->create                = description->create;
    newdsp->release               = description->release;
    newdsp->reset                 = description->reset;
    newdsp->read                  = description->read;
    newdsp->setposition           = description->setposition;
    newdsp->numparameters         = description->numparameters;
    newdsp->paramdesc             = description->paramdesc;
    newdsp->setparameter          = description->setparameter;
    newdsp->getparameter          = description->getparameter;
    newdsp->config                = description->config;
    newdsp->configwidth           = description->configwidth;
    newdsp->configheight          = description->configheight;
    newdsp->userdata              = description->userdata;
    newdsp->mFormat               = description->mFormat;
    newdsp->mType                 = description->mType;
    newdsp->mSize                 = description->mSize;
    newdsp->mCategory             = description->mCategory;
    newdsp->mResamplerBlockLength = description->mResamplerBlockLength;
    newdsp->mDSPSoundCard         = description->mDSPSoundCard;
    newdsp->getmemoryused         = description->getmemoryused;
    newdsp->update                = description->update;

    newdsp->mHandle = mCurrentPluginHandle++;

    newdsp->addBefore( &mDSPHead );

    if ( handle ) {
        *handle = newdsp->mHandle;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped)

/*
====================
PluginFactory::registerDSP

The public-description form of registerDSP. No copy in retail (Gormiti map: UNUSED); the body is
compiled, since the target's .data holds the file-name tag of its allocation. Modelled on its twin
registerDSP( FMOD_DSP_DESCRIPTION_EX * ); which fields it sets beyond the public ones is unconfirmed.
====================
*/
FMOD_RESULT PluginFactory::registerDSP( FMOD_DSP_DESCRIPTION *description, unsigned int *handle ) {
    FMOD_DSP_DESCRIPTION_EX *newdsp;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    newdsp = new ( FMOD_Memory_Calloc( sizeof( FMOD_DSP_DESCRIPTION_EX ) ) ) FMOD_DSP_DESCRIPTION_EX;
    if ( !newdsp ) {
        return FMOD_ERR_MEMORY;
    }

    FMOD_strncpy( newdsp->name, description->name, sizeof( newdsp->name ) );
    newdsp->version       = description->version;
    newdsp->channels      = description->channels;
    newdsp->create        = description->create;
    newdsp->release       = description->release;
    newdsp->reset         = description->reset;
    newdsp->read          = description->read;
    newdsp->setposition   = description->setposition;
    newdsp->numparameters = description->numparameters;
    newdsp->paramdesc     = description->paramdesc;
    newdsp->setparameter  = description->setparameter;
    newdsp->getparameter  = description->getparameter;
    newdsp->config        = description->config;
    newdsp->configwidth   = description->configwidth;
    newdsp->configheight  = description->configheight;
    newdsp->userdata      = description->userdata;

    newdsp->mHandle = mCurrentPluginHandle++;

    newdsp->addBefore( &mDSPHead );

    if ( handle ) {
        *handle = newdsp->mHandle;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped)

/*
====================
PluginFactory::registerOutput

Adds a copy of the output description to the end of the list and hands back its handle. The start and
stop callbacks are copied twice.
====================
*/
FMOD_RESULT PluginFactory::registerOutput( FMOD_OUTPUT_DESCRIPTION_EX *description, unsigned int *handle ) {
    FMOD_OUTPUT_DESCRIPTION_EX *newoutput;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

#line 938
    newoutput = new ( FMOD_Memory_Calloc( sizeof( FMOD_OUTPUT_DESCRIPTION_EX ) ) ) FMOD_OUTPUT_DESCRIPTION_EX;
    if ( !newoutput ) {
        return FMOD_ERR_MEMORY;
    }

    newoutput->name                 = description->name;
    newoutput->version              = description->version;
    newoutput->polling              = description->polling;
    newoutput->getnumdrivers        = description->getnumdrivers;
    newoutput->getdrivername        = description->getdrivername;
    newoutput->getdrivercaps        = description->getdrivercaps;
    newoutput->init                 = description->init;
    newoutput->close                = description->close;
    newoutput->start                = description->start;
    newoutput->stop                 = description->stop;
    newoutput->update               = description->update;
    newoutput->gethandle            = description->gethandle;
    newoutput->getposition          = description->getposition;
    newoutput->lock                 = description->lock;
    newoutput->unlock               = description->unlock;
    newoutput->getsamplemaxchannels = description->getsamplemaxchannels;
    newoutput->getdriverinfo        = description->getdriverinfo;
    newoutput->getdrivercapsex      = description->getdrivercapsex;
    newoutput->getdrivercapsex2     = description->getdrivercapsex2;
    newoutput->initex               = description->initex;
    newoutput->start                = description->start;
    newoutput->stop                 = description->stop;
    newoutput->updatefinished       = description->updatefinished;
    newoutput->createsample         = description->createsample;
    newoutput->getsoundram          = description->getsoundram;
    newoutput->record_getnumdrivers = description->record_getnumdrivers;
    newoutput->record_getdriverinfo = description->record_getdriverinfo;
    newoutput->record_getdrivercaps = description->record_getdrivercaps;
    newoutput->record_start         = description->record_start;
    newoutput->record_stop          = description->record_stop;
    newoutput->record_getposition   = description->record_getposition;
    newoutput->record_lock          = description->record_lock;
    newoutput->record_unlock        = description->record_unlock;
    newoutput->reverb_setproperties = description->reverb_setproperties;
    newoutput->postmixcallback      = description->postmixcallback;
    newoutput->mType                = description->mType;
    newoutput->mSize                = description->mSize;
    newoutput->mModule              = description->mModule;
    newoutput->getmemoryused        = description->getmemoryused;

    newoutput->mHandle = mCurrentPluginHandle++;

    newoutput->addBefore( &mOutputHead );

    if ( handle ) {
        *handle = newoutput->mHandle;
    }

    return FMOD_OK;
} // 0x80468D2C

/*
====================
PluginFactory::registerOutput

The public-description form of registerOutput. No copy in retail (Gormiti map: UNUSED); the body is
compiled, since the target's .data holds the file-name tag of its allocation. Modelled on its live twin
registerOutput( FMOD_OUTPUT_DESCRIPTION_EX * ); which fields it sets beyond the public ones is unconfirmed.
====================
*/
FMOD_RESULT PluginFactory::registerOutput( FMOD_OUTPUT_DESCRIPTION *description, unsigned int *handle ) {
    FMOD_OUTPUT_DESCRIPTION_EX *newoutput;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    newoutput = new ( FMOD_Memory_Calloc( sizeof( FMOD_OUTPUT_DESCRIPTION_EX ) ) ) FMOD_OUTPUT_DESCRIPTION_EX;
    if ( !newoutput ) {
        return FMOD_ERR_MEMORY;
    }

    newoutput->name          = description->name;
    newoutput->version       = description->version;
    newoutput->polling       = description->polling;
    newoutput->getnumdrivers = description->getnumdrivers;
    newoutput->getdrivername = description->getdrivername;
    newoutput->getdrivercaps = description->getdrivercaps;
    newoutput->init          = description->init;
    newoutput->close         = description->close;
    newoutput->update        = description->update;
    newoutput->gethandle     = description->gethandle;
    newoutput->getposition   = description->getposition;
    newoutput->lock          = description->lock;
    newoutput->unlock        = description->unlock;

    newoutput->mHandle = mCurrentPluginHandle++;

    newoutput->addBefore( &mOutputHead );

    if ( handle ) {
        *handle = newoutput->mHandle;
    }

    return FMOD_OK;
} // no copy in retail (dead-stripped)

/*
====================
PluginFactory::getNumCodecs

The number of codecs registered.
====================
*/
FMOD_RESULT PluginFactory::getNumCodecs( int *numcodecs ) {
    if ( !numcodecs ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numcodecs = mCodecHead.count();

    return FMOD_OK;
} // 0x80468F44

/*
====================
PluginFactory::getNumDSPs

The number of DSP units registered.
====================
*/
FMOD_RESULT PluginFactory::getNumDSPs( int *numdsps ) {
    if ( !numdsps ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numdsps = mDSPHead.count();

    return FMOD_OK;
} // 0x80468F80

/*
====================
PluginFactory::getNumOutputs

The number of outputs registered.
====================
*/
FMOD_RESULT PluginFactory::getNumOutputs( int *numoutputs ) {
    if ( !numoutputs ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numoutputs = mOutputHead.count();

    return FMOD_OK;
} // 0x80468FBC

/*
====================
PluginFactory::getCodecHandle

The handle of the index-th codec.
====================
*/
FMOD_RESULT PluginFactory::getCodecHandle( int index, unsigned int *handle ) {
    LinkedListNode            *node;
    FMOD_CODEC_DESCRIPTION_EX *codec;

    if ( !handle ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    node = mCodecHead.getNodeByIndex( index );
    if ( !node ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    codec   = static_cast<FMOD_CODEC_DESCRIPTION_EX *>( node );
    *handle = codec->mHandle;

    return FMOD_OK;
} // 0x80468FF8

/*
====================
PluginFactory::getDSPHandle

The handle of the index-th DSP unit.
====================
*/
FMOD_RESULT PluginFactory::getDSPHandle( int index, unsigned int *handle ) {
    LinkedListNode          *node;
    FMOD_DSP_DESCRIPTION_EX *dsp;

    if ( !handle ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    node = mDSPHead.getNodeByIndex( index );
    if ( !node ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    dsp     = static_cast<FMOD_DSP_DESCRIPTION_EX *>( node );
    *handle = dsp->mHandle;

    return FMOD_OK;
} // 0x8046906C

/*
====================
PluginFactory::getOutputHandle

The handle of the index-th output.
====================
*/
FMOD_RESULT PluginFactory::getOutputHandle( int index, unsigned int *handle ) {
    LinkedListNode             *node;
    FMOD_OUTPUT_DESCRIPTION_EX *output;

    if ( !handle ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    node = mOutputHead.getNodeByIndex( index );
    if ( !node ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    output  = static_cast<FMOD_OUTPUT_DESCRIPTION_EX *>( node );
    *handle = output->mHandle;

    return FMOD_OK;
} // 0x804690E0

/*
====================
PluginFactory::getCodec

The codec registered under handle.
====================
*/
FMOD_RESULT PluginFactory::getCodec( unsigned int handle, FMOD_CODEC_DESCRIPTION_EX **description ) {
    FMOD_CODEC_DESCRIPTION_EX *head;
    FMOD_CODEC_DESCRIPTION_EX *current;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *description = NULL;

    head = &mCodecHead;
    for ( current = static_cast<FMOD_CODEC_DESCRIPTION_EX *>( head->getNext() ); current != head;
          current = static_cast<FMOD_CODEC_DESCRIPTION_EX *>( current->getNext() ) ) {
        if ( current->mHandle == handle ) {
            *description = current;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_PLUGIN_MISSING;
} // 0x80469154

/*
====================
PluginFactory::getDSP

The DSP unit registered under handle.
====================
*/
FMOD_RESULT PluginFactory::getDSP( unsigned int handle, FMOD_DSP_DESCRIPTION_EX **description ) {
    FMOD_DSP_DESCRIPTION_EX *head;
    FMOD_DSP_DESCRIPTION_EX *current;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *description = NULL;

    head = &mDSPHead;
    for ( current = static_cast<FMOD_DSP_DESCRIPTION_EX *>( head->getNext() ); current != head;
          current = static_cast<FMOD_DSP_DESCRIPTION_EX *>( current->getNext() ) ) {
        if ( current->mHandle == handle ) {
            *description = current;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_PLUGIN_MISSING;
} // 0x804691BC

/*
====================
PluginFactory::getOutput

The output registered under handle.
====================
*/
FMOD_RESULT PluginFactory::getOutput( unsigned int handle, FMOD_OUTPUT_DESCRIPTION_EX **description ) {
    FMOD_OUTPUT_DESCRIPTION_EX *head;
    FMOD_OUTPUT_DESCRIPTION_EX *current;

    if ( !description ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *description = NULL;

    head = &mOutputHead;
    for ( current = static_cast<FMOD_OUTPUT_DESCRIPTION_EX *>( head->getNext() ); current != head;
          current = static_cast<FMOD_OUTPUT_DESCRIPTION_EX *>( current->getNext() ) ) {
        if ( current->mHandle == handle ) {
            *description = current;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_PLUGIN_MISSING;
} // 0x80469224

/*
====================
PluginFactory::createCodec

Makes a codec from its description: at least sizeof( Codec ) bytes, or the size the description asks
for (a codec class of its own derives from Codec), with a copy of the description.
====================
*/
FMOD_RESULT PluginFactory::createCodec( FMOD_CODEC_DESCRIPTION_EX *codecdesc, Codec **codec ) {
    Codec *newcodec;

    if ( !codecdesc || !codec ) {
        return FMOD_ERR_INVALID_PARAM;
    }

#line 1409
    newcodec = new ( FMOD_Memory_Calloc( codecdesc->mSize < sizeof( Codec ) ? sizeof( Codec ) : codecdesc->mSize ) ) Codec;
    if ( !newcodec ) {
        return FMOD_ERR_MEMORY;
    }

    memcpy( &newcodec->mDescription, codecdesc, sizeof( FMOD_CODEC_DESCRIPTION_EX ) );

    *codec = newcodec;

    if ( !newcodec->mDescription.getwaveformat ) {
        newcodec->mDescription.getwaveformat = Codec::defaultGetWaveFormat;
    }

    return FMOD_OK;
} // 0x8046928C

/*
====================
PluginFactory::createDSP

Makes a DSP unit from its description when the caller's pointer is empty: the unit's class follows the
description's category, each at least as big as its class or the size the description asks for. The
unit is then initialised by its alloc callback and handed its create callback.
====================
*/
FMOD_RESULT PluginFactory::createDSP( FMOD_DSP_DESCRIPTION_EX *dspdesc, DSPI **dsp ) {
    FMOD_RESULT  result;
    DSPI        *newdsp;
    unsigned int size;

    if ( !dspdesc || !dsp ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    size = dspdesc->mSize;

    if ( *dsp ) {
        newdsp = *dsp;
    } else {
        switch ( dspdesc->mCategory ) {
        case FMOD_DSP_CATEGORY_FILTER:
            dspdesc->mSize = size < sizeof( DSPFilter ) ? sizeof( DSPFilter ) : size;
#line 1542
            newdsp = (DSPI *)FMOD_Memory_Calloc( dspdesc->mSize );
            if ( !newdsp ) {
                return FMOD_ERR_MEMORY;
            }

            newdsp = new ( newdsp ) DSPFilter;
            break;

        case FMOD_DSP_CATEGORY_DSPCODECMPEG:
        case FMOD_DSP_CATEGORY_DSPCODECADPCM:
        case FMOD_DSP_CATEGORY_DSPCODECXMA:
        case FMOD_DSP_CATEGORY_DSPCODECRAW:
            size = size < sizeof( DSPCodec ) ? sizeof( DSPCodec ) : size;
#line 1680
            newdsp = (DSPI *)FMOD_Memory_CallocType( size, FMOD_MEMORY_PERSISTENT );
            if ( !newdsp ) {
                return FMOD_ERR_MEMORY;
            }

            if ( dspdesc->mCategory == FMOD_DSP_CATEGORY_DSPCODECRAW ) {
                newdsp = new ( newdsp ) DSPCodecRaw;
            } else {
                return FMOD_ERR_FORMAT;
            }
            break;

        case FMOD_DSP_CATEGORY_RESAMPLER:
            size = size < sizeof( DSPResamplerMultiInput ) ? sizeof( DSPResamplerMultiInput ) : size;
#line 1752
            newdsp = (DSPI *)FMOD_Memory_Calloc( size );
            if ( !newdsp ) {
                return FMOD_ERR_MEMORY;
            }

            newdsp = new ( newdsp ) DSPResamplerMultiInput;
            break;

        case FMOD_DSP_CATEGORY_SOUNDCARD:
            dspdesc->mSize = size < sizeof( DSPSoundCard ) ? sizeof( DSPSoundCard ) : size;
#line 1772
            newdsp = new ( FMOD_Memory_Calloc( dspdesc->mSize < sizeof( DSPSoundCard ) ? sizeof( DSPSoundCard ) : dspdesc->mSize ) ) DSPSoundCard;
            break;

        case FMOD_DSP_CATEGORY_WAVETABLE:
            size = size < sizeof( DSPWaveTable ) ? sizeof( DSPWaveTable ) : size;
#line 1802
            newdsp = (DSPI *)FMOD_Memory_Calloc( size );
            if ( !newdsp ) {
                return FMOD_ERR_MEMORY;
            }

            newdsp = new ( newdsp ) DSPWaveTable;
            break;

        default:
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    if ( !newdsp ) {
        *dsp = NULL;
        return FMOD_ERR_MEMORY;
    }

    newdsp->mSystem = mSystem;

    result = newdsp->alloc( dspdesc );
    if ( result != FMOD_OK ) {
#line 1835
        FMOD_Memory_Free( newdsp );
        return result;
    }

    if ( dspdesc->create ) {
        newdsp->instance = (FMOD_DSP *)newdsp;

        result = dspdesc->create( newdsp );
        if ( result != FMOD_OK ) {
#line 1886
            FMOD_Memory_Free( newdsp );
            return result;
        }
    }

    *dsp = newdsp;

    return FMOD_OK;
} // 0x80469458

/*
====================
PluginFactory::createOutput

Makes an output from its description: a polled output (with its own thread) when the description asks
for polling, a plain one otherwise, each at least as big as its class or the size the description asks
for.
====================
*/
FMOD_RESULT PluginFactory::createOutput( FMOD_OUTPUT_DESCRIPTION_EX *outputdesc, Output **output ) {
    Output *newoutput;

    if ( !outputdesc || !output ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( outputdesc->polling ) {
#line 1937
        newoutput = new ( FMOD_Memory_Calloc( outputdesc->mSize < sizeof( OutputPolled ) ? sizeof( OutputPolled ) : outputdesc->mSize ) ) OutputPolled;
    } else {
#line 1941
        newoutput = new ( FMOD_Memory_Calloc( outputdesc->mSize < sizeof( Output ) ? sizeof( Output ) : outputdesc->mSize ) ) Output;
    }

    if ( !newoutput ) {
        *output = NULL;
        return FMOD_ERR_MEMORY;
    }

    memcpy( &newoutput->mDescription, outputdesc, sizeof( FMOD_OUTPUT_DESCRIPTION_EX ) );

    newoutput->mSystem       = mSystem;
    newoutput->readfrommixer = Output::mixCallback;

    *output = newoutput;

    return FMOD_OK;
} // 0x8046984C

} // namespace FMOD
