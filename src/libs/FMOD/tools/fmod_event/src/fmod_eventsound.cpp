/*
 * fmod_eventsound.cpp: FMOD::EventSound, one playing instance of a sound definition in an event
 * (a layer's sound, or the one sound of a simple event), with the sounds a oneshot spawns, and its
 * shared definition EventSoundDef. Allocation tags carry the original file's line numbers (#line,
 * from the target's constants).
 */
// Names and layout: Gormiti link map and DWARF (fmod_event.a fmod_eventsound.obj)

#include <alloca.h>
#include <string.h>

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod.hpp>
#include <libs/FMOD/src/fmod_3d.h>
#include <libs/FMOD/src/fmod_channeli.h>
#include <libs/FMOD/src/fmod_dsp.h>
#include <libs/FMOD/src/fmod_file.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/src/fmod_soundi.h>
#include <libs/FMOD/src/fmod_string.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_compositionentities.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_event.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventi.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventimpl.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventlayer.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventsound.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventsystemi.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_musicsystemi.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_simplemempool.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_soundbank.h>
#include <new>

namespace FMOD {

// The value of a sound's last channel and last volume before it has played (FMOD's own "unset" marker).
#define EVENTSOUND_UNSET    666

// How long a stopping sound ramps its volume down before its channel is stopped, in milliseconds
// (name invented).
#define EVENTSOUND_RAMPDOWN_MS  20

// The FEV file versions that added a field of a layer's sound (loadFromFEV; names invented).
#define FEV_VERSION_FADETYPES        0x00180000
#define FEV_VERSION_WAITPREVIOUS     0x001E0000
#define FEV_VERSION_LOOPCOUNT        0x001F0000
#define FEV_VERSION_AUTOPITCHATZERO  0x00240000
#define FEV_VERSION_SOUNDDEFINDEX    0x00270000  // the sound definition is stored by index, no longer by name
#define FEV_VERSION_SOUNDFLAG_0x200  0x00310000
#define FEV_VERSION_NOOBSOLETE       0x00340000  // two obsolete fields were dropped

// A layer sound's play style flags in the FEV file (names invented).
#define FEV_SOUND_ONESHOT    0x0001
#define FEV_SOUND_PLAYTOEND  0x0002

/*
====================
EventSound::EventSound
====================
*/
EventSound::EventSound() {
    init( NULL );
} // 0x804CC294

/*
====================
EventSound::init

Resets the sound to play def.
====================
*/
FMOD_RESULT EventSound::init( EventSoundDef *def ) {
    m_def             = def;
    m_layer           = NULL;
    m_previous_sound  = NULL;
    m_eventi          = NULL;
    m_flags           = EVENTSOUND_FLAG_0x02;
    m_sound           = NULL;
    m_notreadysound   = false;
    m_dsp             = NULL;
    m_channel         = NULL;
    m_last_channel    = (Channel *)EVENTSOUND_UNSET;
    m_nextentryindex  = -1;
    m_lastentryindex  = -1;
    m_entryindex      = -1;
    m_shuffletable    = NULL;
    m_shuffleindex    = -1;
    m_shufflesize     = 0;
    m_spawn_timer     = 0.0f;
    m_spawn_current   = 0;
    m_parentsound     = NULL;
    m_sounddefvolume  = 1.0f;
    m_sounddefpitch   = 0.0f;
    FMOD_Vector_Set( &m_sounddefoffset, 0.0f, 0.0f, 0.0f );
    m_last_volume     = -(float)EVENTSOUND_UNSET;
    m_last_freq       = -(float)EVENTSOUND_UNSET;
    m_last_pan        = -(float)EVENTSOUND_UNSET;
    m_stream_time     = 0;
    m_rampdowntime    = (unsigned int)-1;

    return FMOD_OK;
} // 0x804CC2E8

/*
====================
EventSound::release

Unloads the sound and its spawned sounds, releases the definition when releasedef is set and this
was its last user, and frees the sound unless its event came from the instance pool.
The DWARF records no local for next (its successor in the oneshot list).
====================
*/
FMOD_RESULT EventSound::release( bool releasedef ) {
    FMOD_RESULT     result;
    LinkedListNode *node;
    LinkedListNode *next;

    result = unload();
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( m_def && releasedef ) {
        if ( --m_def->m_refcnt == 0 ) {
            CHECK_RESULT( m_def->release() );
        }
    }

    for ( node = m_oneshothead.getNext(); node != &m_oneshothead; node = next ) {
        next = node->getNext();

        result = static_cast<EventSound *>( node )->release( releasedef );
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    if ( m_shuffletable ) {
#line 99
        FMOD_Memory_Free( m_shuffletable );
    }

    if ( !m_eventi->getMemPool() ) {
#line 106
        FMOD_Memory_Free( this );
    }

    return FMOD_OK;
} // 0x804CC380

/*
====================
EventSound::getProgrammerSelectedIndex

Asks the event's callback which entry of a programmer-selected sound definition to play. The
callback gets the definition's name, or with FMOD_EVENT_INIT_DETAILED_SOUNDDEF_INFO a description
of its entries; an index out of range leaves entry 0.
====================
*/
FMOD_RESULT EventSound::getProgrammerSelectedIndex( int *index ) {
    FMOD_RESULT result;

    *index = 0;

    if ( m_eventi->m_data_base.m_eventcallback ) {
        int temp = m_def->m_sounddef->m_numentries;

        if ( g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DETAILED_SOUNDDEF_INFO ) {
            FMOD_EVENT_SOUNDDEFINFO info = { 0 };

            info.name       = m_def->m_sounddef->m_name;
            info.numentries = m_def->m_sounddef->m_numentries;
            info.entrynames = (char **)alloca( info.numentries * sizeof( char * ) );
            info.entrytypes = (FMOD_EVENT_SOUNDDEF_ENTRYTYPE *)alloca( info.numentries * sizeof( FMOD_EVENT_SOUNDDEF_ENTRYTYPE ) );

            for ( int i = 0; i < info.numentries; i++ ) {
                info.entrytypes[i] = (FMOD_EVENT_SOUNDDEF_ENTRYTYPE)m_def->m_sounddef->m_entry[i].m_entrytype;

                if ( info.entrytypes[i] == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE ) {
                    info.entrynames[i] = m_def->m_sounddef->m_entry[i].m_sourcefilename;
                } else {
                    info.entrynames[i] = NULL;
                }
            }

            result = m_eventi->callEventCallback( FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_SELECTINDEX, &info, &temp );
        } else {
            result = m_eventi->callEventCallback( FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_SELECTINDEX,
                                                  m_def->m_sounddef->m_name, &temp );
        }

        if ( result == FMOD_OK && temp >= 0 && temp < m_def->m_sounddef->m_numentries ) {
            *index = temp;
        }
    }

    return FMOD_OK;
} // 0x804CC4CC

/*
====================
EventSound::load

Picks the next entry of the sound's definition and prepares it to play: a wave gets its Sound
(from its sound bank, or from the event callback when the application loads the waves), an
oscillator its DSP unit, a programmer entry the Sound the callback creates; a null entry plays
nothing (dontplay). Returns FMOD_OK with m_notreadysound set while a sound is still opening.
Software or hardware is chosen by mode, falling back to software without hardware channels.
The DWARF records no local for parentsound (the sound whose entry indices are used).
====================
*/
FMOD_RESULT EventSound::load( unsigned int mode, bool *dontplay ) {
    FMOD_RESULT    result;
    EventSound    *parentsound = m_parentsound ? m_parentsound : this;
    SoundDefEntry *nextentry;

    if ( !m_def->m_sounddef->m_numentries ) {
        m_sound = NULL;
        if ( dontplay ) {
            *dontplay = true;
        }
        return FMOD_OK;
    }

    mode &= ( FMOD_2D | FMOD_3D | FMOD_HARDWARE | FMOD_SOFTWARE );

    if ( mode & FMOD_HARDWARE ) {
        int num2d, num3d;

        result = g_eventsystemi->m_system->getHardwareChannels( &num2d, &num3d, NULL );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( mode & FMOD_3D ) {
            if ( !num3d ) {
                mode &= ~FMOD_HARDWARE;
                mode |= FMOD_SOFTWARE;
            }
        } else {
            if ( !num2d ) {
                mode &= ~FMOD_HARDWARE;
                mode |= FMOD_SOFTWARE;
            }
        }
    }

    if ( parentsound->m_nextentryindex == -1 ) {
        if ( m_def->m_sounddef->m_def->getPlayMode() == SOUNDDEF_PLAYMODE_PROGRAMMERSELECTED ) {
            CHECK_RESULT( getProgrammerSelectedIndex( &parentsound->m_nextentryindex ) );
        } else {
            result = m_def->m_sounddef->getEntry( parentsound, &parentsound->m_nextentryindex );
            if ( result != FMOD_OK ) {
                return result;
            }
        }
    }

    if ( !m_notreadysound ) {
        result = unload();
        if ( result != FMOD_OK ) {
            return result;
        }
    }

    if ( parentsound->m_nextentryindex == -1 ) {
        parentsound->m_lastentryindex = -1;
        return FMOD_OK;
    }

    nextentry = &m_def->m_sounddef->m_entry[parentsound->m_nextentryindex];

    if ( dontplay ) {
        *dontplay = false;
    }

    if ( nextentry->m_entrytype == SOUNDDEF_ENTRYTYPE_WAVEFORM ) {
        SoundDefWaveform *waveform = (SoundDefWaveform *)nextentry;

        if ( !waveform->m_soundbank && ( g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER ) ) {
            // The application loads the wave itself, in the SOUNDDEF_CREATE callback.
            m_sound = NULL;

            if ( m_eventi->m_data_base.m_eventcallback ) {
                Sound *s;

                // In: the entry index (-1, a wave); out: the Sound.
                s = (Sound *)-1;

                result = m_eventi->callEventCallback( FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_CREATE, waveform->m_sourcefilename, &s );
                if ( result != FMOD_OK ) {
                    s = NULL;
                }

                if ( s ) {
                    result = s->setMode( mode & ( FMOD_2D | FMOD_3D ) );
                    if ( result != FMOD_OK ) {
                        return result;
                    }
                }

                m_sound = s;
            }
        } else {
            unsigned int   m;
            FMOD_OPENSTATE openstate;

            if ( m_notreadysound ) {
                result = m_sound->getOpenState( &openstate, NULL, NULL );
                if ( result != FMOD_OK ) {
                    return result;
                }

                if ( openstate == FMOD_OPENSTATE_READY || openstate == FMOD_OPENSTATE_STREAMING ) {
                    m_notreadysound = false;
                } else {
                    return FMOD_OK;
                }
            } else {
                result = waveform->m_soundbank->getSoundInstance( mode, &m_sound );
                if ( result == FMOD_ERR_TOOMANYCHANNELS ) {
                    return result;
                } else if ( result == FMOD_ERR_NOTREADY ) {
                    return result;
                } else if ( result != FMOD_OK ) {
                    return result;
                }

                if ( !m_sound ) {
                    return FMOD_ERR_NOTREADY;
                }

                // Find the wave's subsound, or the next one opened in the wanted mode.
                for ( int i = waveform->m_subsoundindex;; i++ ) {
                    SoundI *soundi = (SoundI *)m_sound;
                    SoundI *subsoundi;

                    if ( i >= soundi->mNumSubSounds ) {
                        return FMOD_ERR_EVENT_MISMATCH;
                    }

                    subsoundi = soundi->mSubSound[i];
                    if ( !subsoundi ) {
                        return FMOD_ERR_NOTREADY;
                    }

                    if ( i > (int)waveform->m_subsoundindex ) {
                        unsigned int subsoundflags;

                        result = subsoundi->getUserDataInternal( (void **)&subsoundflags );
                        if ( result != FMOD_OK ) {
                            return result;
                        }

                        if ( subsoundflags != 1 ) {
                            return FMOD_ERR_EVENT_MISMATCH;
                        }
                    }

                    result = subsoundi->getMode( &m );
                    if ( result != FMOD_OK ) {
                        return result;
                    }

                    m &= ( FMOD_2D | FMOD_3D | FMOD_HARDWARE | FMOD_SOFTWARE );

                    if ( ( m & FMOD_SOFTWARE && mode & FMOD_SOFTWARE ) || ( m & FMOD_HARDWARE && mode & FMOD_HARDWARE ) ) {
                        if ( soundi->isStream() ) {
                            result = m_sound->setMode( ( m_flags & EVENTSOUND_FLAG_ONESHOT ) ? FMOD_LOOP_OFF : FMOD_LOOP_NORMAL );
                            if ( result != FMOD_OK ) {
                                return result;
                            }
                        }

                        result = m_sound->getSubSound( i, &m_sound );
                        if ( result != FMOD_OK ) {
                            return result;
                        }

                        result = m_sound->getOpenState( &openstate, NULL, NULL );
                        if ( result != FMOD_OK ) {
                            return result;
                        }

                        if ( openstate != FMOD_OPENSTATE_READY && openstate != FMOD_OPENSTATE_STREAMING ) {
                            m_notreadysound = true;
                            return FMOD_OK;
                        }

                        break;
                    }
                }
            }
        }

        result = m_sound->setMode( ( m_flags & EVENTSOUND_FLAG_ONESHOT ) ? FMOD_LOOP_OFF : FMOD_LOOP_NORMAL );
        if ( result != FMOD_OK ) {
            return result;
        }
    } else if ( nextentry->m_entrytype == SOUNDDEF_ENTRYTYPE_OSCILLATOR ) {
        SoundDefOscillator *osc = (SoundDefOscillator *)nextentry;

        result = g_eventsystemi->m_system->createDSPByType( FMOD_DSP_TYPE_OSCILLATOR, &m_dsp );
        if ( result != FMOD_OK ) {
            return result;
        }

        result = m_dsp->setParameter( FMOD_DSP_OSCILLATOR_TYPE, (float)osc->m_osctype );
        if ( result != FMOD_OK ) {
            return result;
        }

        result = m_dsp->setParameter( FMOD_DSP_OSCILLATOR_RATE, osc->m_frequency );
        if ( result != FMOD_OK ) {
            return result;
        }
    } else if ( nextentry->m_entrytype == SOUNDDEF_ENTRYTYPE_NULL ) {
        m_sound = NULL;
        if ( dontplay ) {
            *dontplay = true;
        }
    } else if ( nextentry->m_entrytype == SOUNDDEF_ENTRYTYPE_PROGRAMMER ) {
        FMOD_OPENSTATE openstate;

        if ( m_notreadysound ) {
            result = m_sound->getOpenState( &openstate, NULL, NULL );
            if ( result != FMOD_OK ) {
                return result;
            }

            if ( openstate == FMOD_OPENSTATE_READY || openstate == FMOD_OPENSTATE_STREAMING ) {
                m_notreadysound = false;
            } else {
                return FMOD_ERR_NOTREADY;
            }
        } else {
            m_sound = NULL;

            if ( m_eventi->m_data_base.m_eventcallback ) {
                Sound *s;

                // In: the entry index; out: the Sound the application created.
                s = (Sound *)parentsound->m_nextentryindex;

                result = m_eventi->callEventCallback( FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_CREATE, m_def->m_sounddef->m_name, &s );
                if ( result != FMOD_OK ) {
                    s = NULL;
                    if ( result != FMOD_ERR_NOTREADY ) {
                        return result;
                    }
                }

                m_sound = s;
                if ( m_sound ) {
                    ( (SoundI *)m_sound )->mFlags |= SOUNDI_FLAG_PROGRAMMERSOUND;

                    result = m_sound->getOpenState( &openstate, NULL, NULL );
                    if ( result != FMOD_OK ) {
                        return result;
                    }

                    if ( openstate != FMOD_OPENSTATE_READY && openstate != FMOD_OPENSTATE_STREAMING ) {
                        m_notreadysound = true;
                        return FMOD_ERR_NOTREADY;
                    }
                }
            } else {
                // The event name a compiled-out report of the missing callback reads: retail keeps its
                // tests (the same in the Release and Debug builds).
                m_eventi->getName();
            }
        }
    } else {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ( m_sound && m_eventi->m_data_base.m_eventcallback ) {
        m_eventi->callEventCallback( FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_INFO, m_def->m_sounddef->m_name, m_sound );
    }

    parentsound->m_lastentryindex = parentsound->m_nextentryindex;
    parentsound->m_nextentryindex = -1;

    return FMOD_OK;
} // 0x804CC688

/*
====================
EventSound::unload

Stops the sound and lets go of its Sound: a programmer sound, or a wave the application loads
itself, is handed back through the event's SOUNDDEF_RELEASE callback.
The DWARF records no local for parentsound (the sound whose entry index is used).
====================
*/
FMOD_RESULT EventSound::unload() {
    FMOD_RESULT  result;
    EventSound  *parentsound = m_parentsound ? m_parentsound : this;
    Sound       *sound       = m_sound;

    result = stopSound( true );
    if ( result != FMOD_OK ) {
        return result;
    }

    if ( sound ) {
        ( (SoundI *)sound )->mFlags &= ~SOUNDI_FLAG_PROGRAMMERSOUND;
    }

    if ( sound ) {
        SoundDefEntry *lastentry = &m_def->m_sounddef->m_entry[parentsound->m_lastentryindex];

        if ( lastentry->m_entrytype == SOUNDDEF_ENTRYTYPE_PROGRAMMER ) {
            if ( m_eventi->m_data_base.m_eventcallback ) {
                m_eventi->callEventCallback( FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_RELEASE, m_def->m_sounddef->m_name, sound );
            }
        } else if ( lastentry->m_entrytype == SOUNDDEF_ENTRYTYPE_WAVEFORM ) {
            SoundDefWaveform *waveform = (SoundDefWaveform *)lastentry;

            if ( !waveform->m_soundbank && ( g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER ) ) {
                if ( m_eventi->m_data_base.m_eventcallback ) {
                    m_eventi->callEventCallback( FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_RELEASE, waveform->m_sourcefilename, sound );
                }
            }
        }
    }

    m_sound         = NULL;
    m_notreadysound = false;

    if ( m_dsp ) {
        m_dsp->release();
        m_dsp = NULL;
    }

    return FMOD_OK;
} // 0x804CCCFC

/*
====================
EventSound::stopSound

Stops the sound's channel: at once when immediate, else a looping sound plays out its loop and any
other ramps its volume down for EVENTSOUND_RAMPDOWN_MS first. Once the channel is gone the sound
lets go of its Sound instance.
====================
*/
FMOD_RESULT EventSound::stopSound( bool immediate ) {
    if ( m_channel ) {
        FMOD_RESULT result;
        bool        killsound = true;

        if ( immediate ) {
            result = m_channel->stop();
            if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                return result;
            }
        } else if ( m_flags & EVENTSOUND_FLAG_0x10 ) {
            bool isplaying = false;

            m_channel->isPlaying( &isplaying );
            if ( isplaying ) {
                unsigned int mode;

                result = m_channel->getMode( &mode );
                if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                    return result;
                }

                if ( !( mode & FMOD_LOOP_OFF ) ) {
                    result = m_channel->setMode( FMOD_LOOP_OFF );
                    if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                        return result;
                    }
                }

                killsound = false;
            }
        } else {
            if ( m_rampdowntime == (unsigned int)-1 ) {
                result = m_channel->setVolume( 0.0f );
                if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                    return result;
                }

                FMOD_OS_Time_GetMs( &m_rampdowntime );
            } else if ( m_rampdowntime ) {
                unsigned int t;

                FMOD_OS_Time_GetMs( &t );
                if ( t - m_rampdowntime >= EVENTSOUND_RAMPDOWN_MS ) {
                    m_rampdowntime = 0;
                }
            }

            if ( m_rampdowntime ) {
                killsound = false;
            } else {
                result = m_channel->stop();
                if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                    return result;
                }

                killsound = true;
            }
        }

        if ( killsound ) {
            m_channel = NULL;

            CHECK_RESULT( m_eventi->m_impl->clearPreviousSoundPointers( this ) );

            if ( ( m_flags & EVENTSOUND_FLAG_0x08 ) == EVENTSOUND_FLAG_0x08 ) {
                m_flags &= ~EVENTSOUND_FLAG_0x08;

                result = m_eventi->m_impl->soundJustStopped( this );
                if ( result != FMOD_OK ) {
                    return result;
                }
            }

            if ( m_sound ) {
                SoundBank *soundbank;   // the bank the Sound came from; 1 marks a subsound of a bank (load)

                result = ( (SoundI *)m_sound )->getUserDataInternal( (void **)&soundbank );
                if ( result != FMOD_OK ) {
                    return result;
                }

                if ( soundbank && soundbank > (SoundBank *)1 ) {
                    result = soundbank->releaseSoundInstance( m_sound );
                    if ( result != FMOD_OK ) {
                        return result;
                    }
                }
            }

            m_notreadysound  = false;
            m_sound          = NULL;
            m_previous_sound = NULL;
        }
    } else {
        if ( m_sound ) {
            FMOD_RESULT result;
            SoundBank  *soundbank;   // as above

            result = ( (SoundI *)m_sound )->getUserDataInternal( (void **)&soundbank );
            if ( result != FMOD_OK ) {
                return result;
            }

            if ( soundbank && soundbank > (SoundBank *)1 ) {
                result = soundbank->releaseSoundInstance( m_sound );
                if ( result != FMOD_OK ) {
                    return result;
                }
            }
        }

        m_notreadysound  = false;
        m_sound          = NULL;
        m_previous_sound = NULL;
    }

    return FMOD_OK;
} // 0x804CCE30

/*
====================
EventSound::createOneshotSounds

Allocates from mempool the sounds a oneshot definition can spawn (its spawn maximum, or one
without a definition) and links them into the oneshot list. Does nothing when they exist.
The DWARF records no local for sound.
====================
*/
FMOD_RESULT EventSound::createOneshotSounds( SimpleMemPool *mempool ) {
    FMOD_RESULT result;

    if ( m_oneshothead.getNext() != &m_oneshothead ) {
        return FMOD_OK;
    }

    int numsounds = m_def ? m_def->m_sounddef->m_def->m_spawn_max : 1;

    for ( int i = 0; i < numsounds; i++ ) {
#line 883
        EventSound *sound = new ( mempool->alloc( sizeof( EventSound ), __FILE__, __LINE__ ) ) EventSound;

        if ( !sound ) {
            return FMOD_ERR_MEMORY;
        }

        result = sound->init( m_def );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( m_def ) {
            m_def->m_refcnt++;
        }

        sound->m_layer  = m_layer;
        sound->m_eventi = m_eventi;
        sound->m_flags  = EVENTSOUND_FLAG_ONESHOT;
        if ( m_flags & EVENTSOUND_FLAG_WAITPREVIOUS ) {
            sound->m_flags |= EVENTSOUND_FLAG_WAITPREVIOUS;
        }
        sound->m_parentsound = this;

        sound->addBefore( &m_oneshothead );
    }

    return FMOD_OK;
} // 0x804CD108

/*
====================
EventSound::isWaitPrevious
====================
*/
bool EventSound::isWaitPrevious() {
    return ( m_flags & EVENTSOUND_FLAG_WAITPREVIOUS ) ? true : false;
} // 0x804CD260

/*
====================
EventSound::isSoundPlaying

Whether the top-level sound or any sound it spawned is playing.
====================
*/
bool EventSound::isSoundPlaying() {
    EventSound *toplevel = getTopLevelSound();

    if ( ( toplevel->m_flags & EVENTSOUND_FLAG_0x08 ) == EVENTSOUND_FLAG_0x08 ) {
        return true;
    }

    for ( LinkedListNode *oneshotnode = toplevel->m_oneshothead.getNext(); oneshotnode != &toplevel->m_oneshothead;
          oneshotnode = oneshotnode->getNext() ) {
        if ( ( static_cast<EventSound *>( oneshotnode )->m_flags & EVENTSOUND_FLAG_0x08 ) == EVENTSOUND_FLAG_0x08 ) {
            return true;
        }
    }

    return false;
} // 0x804CD26C

/*
====================
EventSound::willTerminate

Whether the sound ends by itself: a oneshot that spawns no further sounds.
====================
*/
bool EventSound::willTerminate() const {
    int spawnmin = m_def->m_sounddef->m_def->m_spawntime_min;
    int spawnmax = m_def->m_sounddef->m_def->m_spawntime_max;

    if ( ( m_flags & EVENTSOUND_FLAG_ONESHOT ) && !spawnmin && !spawnmax ) {
        return true;
    }

    return false;
} // 0x804CD2E4

/*
====================
EventSound::clearPending

Clears the layer's pending sound when it is this sound's top-level sound.
====================
*/
FMOD_RESULT EventSound::clearPending() {
    EventSound *toplevel = getTopLevelSound();

    if ( toplevel->m_layer ) {
        if ( toplevel->m_layer->m_pendingsound == toplevel ) {
            toplevel->m_layer->m_pendingsound = NULL;
        }
    }

    return FMOD_OK;
} // 0x804CD324

/*
====================
EventSound::isStartPending
====================
*/
bool EventSound::isStartPending() {
    EventSound *toplevel = getTopLevelSound();

    if ( toplevel->m_layer ) {
        return toplevel->m_layer->m_pendingsound == toplevel;
    }

    return false;
} // 0x804CD374

/*
====================
EventSound::setStartPending
====================
*/
FMOD_RESULT EventSound::setStartPending() {
    if ( m_layer ) {
        m_layer->m_pendingsound = this;
    }

    return FMOD_OK;
} // 0x804CD3C4

/*
====================
EventSound::getTopLevelSound

The sound at the top of the chain of sounds that spawned this one.
====================
*/
EventSound *EventSound::getTopLevelSound() {
    EventSound *sound = m_parentsound;

    if ( !sound ) {
        return this;
    }

    while ( sound->m_parentsound ) {
        sound = sound->m_parentsound;
    }

    return sound;
} // no copy in retail (inlined)

/*
====================
EventSound::isCurrentlyLooping

Whether a looping sound's channel is still playing with looping on.
====================
*/
FMOD_RESULT EventSound::isCurrentlyLooping( bool *looping ) {
    bool tmp = false;

    if ( m_flags & EVENTSOUND_FLAG_0x02 || m_flags & EVENTSOUND_FLAG_0x10 ) {
        FMOD_RESULT result;
        bool        playing = false;

        result = m_channel->isPlaying( &playing );
        if ( result == FMOD_ERR_INVALID_HANDLE || result == FMOD_ERR_CHANNEL_STOLEN ) {
            result = FMOD_OK;
        }
        CHECK_RESULT( result );

        if ( playing ) {
            unsigned int mode;

            CHECK_RESULT( m_channel->getMode( &mode ) );

            if ( !( mode & FMOD_LOOP_OFF ) ) {
                tmp = true;
            }
        }
    }

    *looping = tmp;

    return FMOD_OK;
} // 0x804CD3DC

/*
====================
EventSound::getEndTime

The DSP clock at which the sound's channel finishes (0 when it is not playing): from its scheduled
start when it has not started yet, else from now and the part still to play.
====================
*/
FMOD_RESULT EventSound::getEndTime( unsigned long long *end_time ) {
    unsigned long long tmp = 0;

    if ( m_channel ) {
        FMOD_RESULT result;
        bool        playing = false;

        result = m_channel->isPlaying( &playing );
        if ( result == FMOD_ERR_INVALID_HANDLE || result == FMOD_ERR_CHANNEL_STOLEN ) {
            result = FMOD_OK;
        }
        CHECK_RESULT( result );

        if ( playing ) {
            unsigned int length;
            CHECK_RESULT( m_sound->getLength( &length, FMOD_TIMEUNIT_PCM ) );

            ChannelI *channeli;
            CHECK_RESULT( ChannelI::validate( m_channel, &channeli ) );

            float freq;
            CHECK_RESULT( channeli->getFinalFrequency( &freq ) );

            int samplerate;
            CHECK_RESULT( g_eventsystemi->m_system->getSoftwareFormat( &samplerate, NULL, NULL, NULL, NULL, NULL ) );

            FMOD_UINT64P start_time;
            CHECK_RESULT( m_channel->getDelay( FMOD_DELAYTYPE_DSPCLOCK_START, &start_time.mHi, &start_time.mLo ) );

            FMOD_UINT64P system_time;
            CHECK_RESULT( g_eventsystemi->m_system->getDSPClock( &system_time.mHi, &system_time.mLo ) );

            if ( start_time.mValue > system_time.mValue ) {
                float              length_samples = (float)length / freq * samplerate;
                unsigned long long length_pcm     = (unsigned long long)( length_samples + 0.5f );

                tmp  = start_time.mValue + length_pcm;
                tmp += 1;
            } else {
                unsigned int position;
                CHECK_RESULT( m_channel->getPosition( &position, FMOD_TIMEUNIT_PCM ) );

                if ( length > position ) {
                    length -= position;
                } else {
                    length = 0;
                }

                float              length_samples = (float)length / freq * samplerate;
                unsigned long long length_pcm     = (unsigned long long)( length_samples + 0.5f );

                tmp  = system_time.mValue + length_pcm;
                tmp += 1;
            }
        }
    }

    *end_time = tmp;

    return FMOD_OK;
} // 0x804CD4A0

/*
====================
EventSound::getLatestEndTime

The latest end time of the top-level sound and the sounds it spawned, and the sound that has it.
====================
*/
FMOD_RESULT EventSound::getLatestEndTime( unsigned long long *end_time, EventSound **sound ) {
    unsigned long long max = 0, tmp;
    EventSound        *max_sound = NULL;

    EventSound *toplevel = getTopLevelSound();

    CHECK_RESULT( toplevel->getEndTime( &tmp ) );
    if ( tmp > max ) {
        max       = tmp;
        max_sound = toplevel;
    }

    for ( LinkedListNode *node = toplevel->m_oneshothead.getNext(); node != &toplevel->m_oneshothead;
          node = node->getNext() ) {
        EventSound *oneshotsound = static_cast<EventSound *>( node );

        CHECK_RESULT( oneshotsound->getEndTime( &tmp ) );
        if ( tmp > max ) {
            max       = tmp;
            max_sound = oneshotsound;
        }
    }

    *end_time = max;
    *sound    = max_sound;

    return FMOD_OK;
} // 0x804CD72C

/*
====================
EventSound::reschedule

When a reschedule is pending, delays the sound's channel to start when the sound it waits for
(m_previous_sound) ends.
====================
*/
FMOD_RESULT EventSound::reschedule() {
    if ( !( m_flags & EVENTSOUND_FLAG_RESCHEDULE ) ) {
        return FMOD_OK;
    }

    m_flags &= ~EVENTSOUND_FLAG_RESCHEDULE;

    if ( m_channel && m_previous_sound ) {
        bool        playing;
        FMOD_RESULT result;

        result = m_channel->isPlaying( &playing );
        if ( result == FMOD_ERR_INVALID_HANDLE || result == FMOD_ERR_CHANNEL_STOLEN ) {
            result = FMOD_OK;
        }
        CHECK_RESULT( result );

        if ( playing ) {
            CHECK_RESULT( m_previous_sound->reschedule() );

            FMOD_UINT64P end_time;
            CHECK_RESULT( m_previous_sound->getEndTime( &end_time.mValue ) );

            CHECK_RESULT( m_channel->setDelay( FMOD_DELAYTYPE_DSPCLOCK_START, end_time.mHi, end_time.mLo ) );
        }
    }

    return FMOD_OK;
} // 0x804CD834

/*
====================
EventSound::rescheduleAll

Reschedules the top-level sound and the sounds it spawned.
====================
*/
FMOD_RESULT EventSound::rescheduleAll() {
    EventSound *toplevel = getTopLevelSound();

    CHECK_RESULT( toplevel->reschedule() );

    for ( LinkedListNode *node = toplevel->m_oneshothead.getNext(); node != &toplevel->m_oneshothead;
          node = node->getNext() ) {
        CHECK_RESULT( static_cast<EventSound *>( node )->reschedule() );
    }

    return FMOD_OK;
} // 0x804CD918

/*
====================
EventSound::setReschedulePending

Marks the top-level sound and the sounds it spawned for rescheduling.
====================
*/
FMOD_RESULT EventSound::setReschedulePending() {
    EventSound *toplevel = getTopLevelSound();

    toplevel->m_flags |= EVENTSOUND_FLAG_RESCHEDULE;

    for ( LinkedListNode *node = toplevel->m_oneshothead.getNext(); node != &toplevel->m_oneshothead;
          node = node->getNext() ) {
        static_cast<EventSound *>( node )->m_flags |= EVENTSOUND_FLAG_RESCHEDULE;
    }

    return FMOD_OK;
} // 0x804CD9AC

/*
====================
EventSound::clearPreviousPointers

Forgets sound wherever the top-level sound or the sounds it spawned wait for it.
====================
*/
FMOD_RESULT EventSound::clearPreviousPointers( EventSound *sound ) {
    EventSound *toplevel = getTopLevelSound();

    if ( toplevel->m_previous_sound == sound ) {
        toplevel->m_previous_sound = NULL;
    }

    for ( LinkedListNode *node = toplevel->m_oneshothead.getNext(); node != &toplevel->m_oneshothead;
          node = node->getNext() ) {
        EventSound *oneshotsound = static_cast<EventSound *>( node );

        if ( oneshotsound->m_previous_sound == sound ) {
            oneshotsound->m_previous_sound = NULL;
        }
    }

    return FMOD_OK;
} // 0x804CDA0C

/*
====================
EventSound::loadFromFEV

Reads the sound's instance in a layer from an FEV file: its sound definition (an index, or the
name in files before 0x270000, resolved later by EventSystemI::dereferenceSoundname), position,
play style and the definition's properties. Older file versions lack some fields.
====================
*/
FMOD_RESULT EventSound::loadFromFEV( File *file, unsigned int fileversion ) {
    unsigned short tmpshort;
    unsigned int   name_len;

    if ( fileversion >= FEV_VERSION_SOUNDDEFINDEX ) {
        CHECK_RESULT( file->read( &tmpshort, 2, 1, NULL ) );
        // The definition's index until dereferenceSoundname resolves it.
        m_def->m_sounddef = (SoundDef *)tmpshort;
    } else {
        CHECK_RESULT( file->read( &name_len, 4, 1, NULL ) );

        // The definition's name until dereferenceSoundname resolves it.
#line 1309
        m_def->m_sounddef = (SoundDef *)FMOD_Memory_Calloc( name_len );
        if ( !m_def->m_sounddef ) {
            return FMOD_ERR_MEMORY;
        }

        CHECK_RESULT( file->read( m_def->m_sounddef, 1, name_len, NULL ) );
    }

    CHECK_RESULT( file->read( &m_def->m_x, 4, 1, NULL ) );
    CHECK_RESULT( file->read( &m_def->m_width, 4, 1, NULL ) );

    unsigned int flags;

    m_flags = 0;
    if ( fileversion >= FEV_VERSION_WAITPREVIOUS ) {
        CHECK_RESULT( file->read( &flags, 4, 1, NULL ) );
        m_flags &= ~EVENTSOUND_FLAG_WAITPREVIOUS;
        m_flags |= flags ? EVENTSOUND_FLAG_WAITPREVIOUS : 0;
    }

    CHECK_RESULT( file->read( &flags, 4, 1, NULL ) );
    if ( flags & FEV_SOUND_PLAYTOEND ) {
        m_flags |= EVENTSOUND_FLAG_0x10;
    } else if ( flags & FEV_SOUND_ONESHOT ) {
        m_flags |= EVENTSOUND_FLAG_ONESHOT;
    } else {
        m_flags |= EVENTSOUND_FLAG_0x02;
    }

    if ( fileversion >= FEV_VERSION_SOUNDFLAG_0x200 ) {
        m_def->m_flags |= flags & EVENTSOUNDDEF_FLAG_0x200;
    }

    if ( fileversion >= FEV_VERSION_LOOPCOUNT ) {
        unsigned int loopcount;

        CHECK_RESULT( file->read( &loopcount, 4, 1, NULL ) );
        m_def->m_loopcount = loopcount;
    } else {
        m_def->m_loopcount = -1;
    }

    unsigned int autopitchenabled;

    CHECK_RESULT( file->read( &autopitchenabled, 4, 1, NULL ) );
    m_def->m_flags |= autopitchenabled ? EVENTSOUNDDEF_FLAG_AUTOPITCH : 0;
    CHECK_RESULT( file->read( &m_def->m_autopitchreference, 4, 1, NULL ) );
    if ( fileversion >= FEV_VERSION_AUTOPITCHATZERO ) {
        CHECK_RESULT( file->read( &m_def->m_autopitchatzero, 4, 1, NULL ) );
    }
    CHECK_RESULT( file->read( &m_def->m_finetune, 4, 1, NULL ) );

    if ( fileversion < FEV_VERSION_NOOBSOLETE ) {
        int temp;

        // Two obsolete fields.
        CHECK_RESULT( file->read( &temp, 4, 1, NULL ) );
        CHECK_RESULT( file->read( &temp, 4, 1, NULL ) );
    }

    CHECK_RESULT( file->read( &m_def->m_volume, 4, 1, NULL ) );
    CHECK_RESULT( file->read( &m_def->m_fadein, 4, 1, NULL ) );
    CHECK_RESULT( file->read( &m_def->m_fadeout, 4, 1, NULL ) );

    unsigned int fadeintype  = 0;
    unsigned int fadeouttype = 0;

    if ( fileversion >= FEV_VERSION_FADETYPES ) {
        CHECK_RESULT( file->read( &fadeintype, 4, 1, NULL ) );
        CHECK_RESULT( file->read( &fadeouttype, 4, 1, NULL ) );
    }

    m_def->m_flags |= fadeintype << EVENTSOUNDDEF_FADEIN_SHIFT;
    m_def->m_flags |= fadeouttype << EVENTSOUNDDEF_FADEOUT_SHIFT;

    return FMOD_OK;
} // 0x804CDA7C

/*
====================
EventSound::setMode

Sets the mode of the channels of the sound and the sounds it spawned.
====================
*/
FMOD_RESULT EventSound::setMode( unsigned int mode ) {
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = static_cast<EventSound *>( m_oneshothead.getNext() );

    do {
        if ( sound->m_channel ) {
            result = sound->m_channel->setMode( mode );
            if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = static_cast<EventSound *>( nextsound->getNext() );
    } while ( sound != &m_oneshothead );

    return FMOD_OK;
} // 0x804CDF28

/*
====================
EventSound::setMinMaxDistance

Sets the 3D distances of the channels of the sound and the sounds it spawned.
====================
*/
FMOD_RESULT EventSound::setMinMaxDistance( float min, float max ) {
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = static_cast<EventSound *>( m_oneshothead.getNext() );

    do {
        if ( sound->m_channel ) {
            result = sound->m_channel->set3DMinMaxDistance( min, max );
            if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = static_cast<EventSound *>( nextsound->getNext() );
    } while ( sound != &m_oneshothead );

    return FMOD_OK;
} // 0x804CDFAC

/*
====================
EventSound::setReverbWetLevelDB

Sets the wet (room) level of each of the four reverb instances on the channels of the sound and
the sounds it spawned; an instance a channel does not use is skipped.
====================
*/
FMOD_RESULT EventSound::setReverbWetLevelDB( float db ) {
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = static_cast<EventSound *>( m_oneshothead.getNext() );

    do {
        if ( sound->m_channel ) {
            for ( int instance = 0; instance < 4; instance++ ) {
                FMOD_REVERB_CHANNELPROPERTIES prop;

                memset( &prop, 0, sizeof( FMOD_REVERB_CHANNELPROPERTIES ) );
                switch ( instance ) {
                    case 0:
                        prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE0;
                        break;
                    case 1:
                        prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE1;
                        break;
                    case 2:
                        prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE2;
                        break;
                    case 3:
                        prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE3;
                        break;
                }

                result = sound->m_channel->getReverbProperties( &prop );
                if ( result == FMOD_ERR_REVERB_INSTANCE ) {
                    continue;
                }
                if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                    return result;
                }

                prop.Room = dBToReverbLevel( db );

                result = sound->m_channel->setReverbProperties( &prop );
                if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_ERR_UNSUPPORTED &&
                     result != FMOD_OK ) {
                    return result;
                }
            }
        }

        sound     = nextsound;
        nextsound = static_cast<EventSound *>( nextsound->getNext() );
    } while ( sound != &m_oneshothead );

    return FMOD_OK;
} // 0x804CE040

/*
====================
EventSound::setReverbDryLevelDB

Sets the dry (direct) level on the channels of the sound and the sounds it spawned.
====================
*/
FMOD_RESULT EventSound::setReverbDryLevelDB( float db ) {
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = static_cast<EventSound *>( m_oneshothead.getNext() );

    do {
        if ( sound->m_channel ) {
            FMOD_REVERB_CHANNELPROPERTIES prop;

            memset( &prop, 0, sizeof( FMOD_REVERB_CHANNELPROPERTIES ) );

            result = sound->m_channel->getReverbProperties( &prop );
            if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                return result;
            }

            prop.Direct = dBToReverbLevel( db );

            result = sound->m_channel->setReverbProperties( &prop );
            if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_ERR_UNSUPPORTED &&
                 result != FMOD_OK ) {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = static_cast<EventSound *>( nextsound->getNext() );
    } while ( sound != &m_oneshothead );

    return FMOD_OK;
} // 0x804CE1A0

/*
====================
EventSound::set3DAttributes

Sets the 3D position, velocity and cone orientation of the 3D channels of the sound and the
sounds it spawned.
====================
*/
FMOD_RESULT EventSound::set3DAttributes( const FMOD_VECTOR *position, const FMOD_VECTOR *velocity,
                                         const FMOD_VECTOR *orientation ) {
    FMOD_RESULT  result;
    unsigned int mode;
    EventSound  *sound     = this;
    EventSound  *nextsound = static_cast<EventSound *>( m_oneshothead.getNext() );

    do {
        if ( sound->m_channel ) {
            result = sound->m_channel->getMode( &mode );
            if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                return result;
            }

            if ( mode & FMOD_3D ) {
                result = sound->m_channel->set3DAttributes( position, velocity );
                if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                    return result;
                }

                result = sound->m_channel->set3DConeOrientation( (FMOD_VECTOR *)orientation );
                if ( result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_CHANNEL_STOLEN && result != FMOD_OK ) {
                    return result;
                }
            }
        }

        sound     = nextsound;
        nextsound = static_cast<EventSound *>( nextsound->getNext() );
    } while ( sound != &m_oneshothead );

    return FMOD_OK;
} // 0x804CE280

/*
====================
EventSoundDef::EventSoundDef
====================
*/
EventSoundDef::EventSoundDef() {
    init();
} // 0x804CE360

/*
====================
EventSoundDef::init
====================
*/
FMOD_RESULT EventSoundDef::init() {
    m_refcnt             = 0;
    m_sounddef           = NULL;
    m_sounddefname       = NULL;
    m_x                  = 0.0f;
    m_width              = 0.0f;
    m_volume             = 1.0f;
    m_fadein             = 0.0f;
    m_fadeout            = 0.0f;
    m_autopitchreference = -1.0f;
    m_autopitchatzero    = 0.0f;
    m_finetune           = 0.0f;
    m_loopcount          = -1;

    m_flags  = 0;
    m_flags |= EVENTSOUNDDEF_FADETYPE_2 << EVENTSOUNDDEF_FADEIN_SHIFT;
    m_flags |= EVENTSOUNDDEF_FADETYPE_2 << EVENTSOUNDDEF_FADEOUT_SHIFT;

    return FMOD_OK;
} // 0x804CE390

/*
====================
EventSoundDef::release

Frees the definition and its sound definition name.
Body kept (Gormiti map: UNUSED out-of-line copy): EventSound::release inlines it, and the out-of-line
copy owns two file-name literals of the target's .data.
====================
*/
FMOD_RESULT EventSoundDef::release() {
    if ( m_sounddefname ) {
#line 1775
        FMOD_Memory_Free( m_sounddefname );
    }

#line 1778
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // no copy in retail (inlined)

/*
====================
EventSoundDef::setSoundDefName

Keeps a copy of the name of the sound definition the sound plays, until it is resolved.
Body kept (Gormiti map: UNUSED out-of-line copy): the copy owns a file-name literal of the target's
.data. Modelled on FMOD's string copies; the body is unconfirmed beyond its one allocation.
====================
*/
FMOD_RESULT EventSoundDef::setSoundDefName( const char *name ) {
    m_sounddefname = (char *)FMOD_Memory_Calloc( FMOD_strlen( name ) + 1 );
    if ( !m_sounddefname ) {
        return FMOD_ERR_MEMORY;
    }

    FMOD_strcpy( m_sounddefname, name );

    return FMOD_OK;
} // no copy in retail (dead-stripped)

} // namespace FMOD
