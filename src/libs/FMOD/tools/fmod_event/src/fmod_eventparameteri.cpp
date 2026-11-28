// Parked: update (99.6%: register allocation, see its header) and EventParameterDef::init (99.6%: register
// allocation of its zero constant) are not exact.
/*
 * fmod_eventparameteri.cpp: FMOD::EventParameterI, a parameter of an event instance, with its shared
 * definition EventParameterDef and the public EventParameter handle. update moves the value: the
 * automatic parameters (distance, listener angle, event angle) follow the 3D positions, the others
 * seek towards a target or run at their velocity, stopping at sustain points. Allocation tags carry
 * the original file's line numbers (#line, from the target's constants).
 */
// Names and layout: Gormiti link map and DWARF (fmod_event.a fmod_eventparameteri.obj)

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_3d.h>
#include <libs/FMOD/src/fmod_memory.h>
#include <libs/FMOD/src/fmod_string.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_event.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventenvelope.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventi.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventimpl.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventimpl_complex.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventparameteri.h>
#include <libs/FMOD/tools/fmod_event/src/fmod_eventsystemi.h>

namespace FMOD {

// The listener angle's fixed-point arc tangent: the direction is scaled to integers, angles carry
// 10 fraction bits (names invented).
#define ANGLE_INPUT_SCALE   256.0f
#define FIXED_PI_4          804     // pi / 4 << 10
#define FIXED_3PI_4         2412    // 3 pi / 4 << 10
#define FIXED_PI            3216    // pi << 10

/*
====================
fixedAtan2Degrees

The angle of the vector (x, y) from the x axis, in whole degrees, 0 to 359 (0 for the zero vector).
A fast approximation of atan2 in fixed point. Name invented; no out-of-line copy in retail.
====================
*/
static inline int fixedAtan2Degrees( int y, int x ) {
    int abs_y;
    int angle;

    if ( x == 0 && y == 0 ) {
        return 0;
    }

    y <<= 10;
    x <<= 10;
    abs_y = abs( y ) + 1;
    if ( x >= 0 ) {
        angle = FIXED_PI_4 - ( ( ( x - abs_y ) / ( ( x + abs_y ) >> 10 ) ) * FIXED_PI_4 >> 10 );
    } else {
        angle = FIXED_3PI_4 - ( ( ( x + abs_y ) / ( ( abs_y - x ) >> 10 ) ) * FIXED_PI_4 >> 10 );
    }
    if ( y < 0 ) {
        angle = -angle;
    }

    angle = angle * 180 / FIXED_PI;
    if ( angle < 0 ) {
        angle += 360;
    } else if ( angle >= 360 ) {
        angle -= 360;
    }

    return angle;
}

/*
====================
EventParameterI::EventParameterI
====================
*/
EventParameterI::EventParameterI() {
    init( NULL );
} // 0x804C81D0

/*
====================
EventParameterI::init
====================
*/
FMOD_RESULT EventParameterI::init( EventParameterDef *def ) {
    m_def        = def;
    m_value      = 0.0f;
    m_oldvalue   = 0.0f;
    m_eventi     = NULL;
    m_envelope   = NULL;
    m_keyoff     = 0;
    m_flags      = 0;
    m_rangemin   = def ? def->m_rangemin_original : 0.0f;
    m_rangemax   = m_def ? m_def->m_rangemax_original : 0.0f;
    m_seektarget = 0.0f;
    m_userdata   = NULL;

    if ( def ) {
        if ( def->m_numenvelopes ) {
#line 55
            m_envelope = (EventEnvelope **)FMOD_Memory_Calloc( def->m_numenvelopes * sizeof( EventEnvelope * ) );
            if ( !m_envelope ) {
                return FMOD_ERR_MEMORY;
            }
        } else {
            m_envelope = NULL;
        }
    }

    return FMOD_OK;
} // 0x804C8220

/*
====================
EventParameterI::release

Drops the reference to the definition (freeing it with the last one) and frees the parameter,
unless it lives in its event's memory pool.
====================
*/
FMOD_RESULT EventParameterI::release() {
    FMOD_RESULT result;

    if ( m_def ) {
        if ( --m_def->m_refcnt == 0 ) {
            result = m_def->release();
            if ( result != FMOD_OK ) {
                return result;
            }
        }
    }

    if ( m_envelope ) {
#line 89
        FMOD_Memory_Free( m_envelope );
    }

    if ( !m_eventi->getMemPool() ) {
#line 96
        FMOD_Memory_Free( this );
    }

    return FMOD_OK;
} // 0x804C82F8

/*
====================
EventParameterI::update

Moves the value on by delta milliseconds and flags the envelopes when it changed.
Wall (register/schedule): in the event-angle branch retail keeps m_eventi in r29 from its last load
across the sqrt calls to the final dot product (this build reloads it, so the loop counter takes r29),
the fixed-point angle lives in r4, and the head-relative listener-angle memcpy computes its source
first. Same calls, blocks and constants.
====================
*/
FMOD_RESULT EventParameterI::update( unsigned int delta ) {
    FMOD_RESULT  result;
    unsigned int auto_type = m_def->m_flags & EVENTPARAMETERDEF_FLAG_AUTOMATIC;

    m_oldvalue = m_value;
    m_flags &= ~EVENTPARAMETER_FLAG_WRAPPED;

    if ( m_eventi->isPaused() ) {
        return FMOD_OK;
    }

    if ( auto_type == EVENTPARAMETERDEF_AUTOMATIC_DISTANCE ) {
        if ( ( g_eventsystemi->m_flags & EVENTSYSTEMI_FLAG_LISTENERCHANGED ) || ( m_eventi->getFlags() & EVENTI_FLAG_3DCHANGED ) ) {
            FMOD_VECTOR listenerpos;

            m_eventi->setFlags( m_eventi->getFlags() & ~EVENTI_FLAG_3DCHANGED );

            result = g_eventsystemi->get3DListenerAttributes( 0, &listenerpos, NULL, NULL, NULL );
            if ( result != FMOD_OK ) {
                return result;
            }

            if ( m_eventi->getMode() & FMOD_3D_HEADRELATIVE ) {
                m_value = FMOD_Vector_GetLength( &m_eventi->m_data_3d.m_pos );
            } else {
                FMOD_VECTOR diff;
                int         numlisteners;

                result = g_eventsystemi->get3DNumListeners( &numlisteners );
                if ( result != FMOD_OK ) {
                    return result;
                }

                // The nearest listener's distance.
                FMOD_Vector_Subtract( &listenerpos, &m_eventi->m_data_3d.m_pos, &diff );
                m_value = FMOD_Vector_GetLength( &diff );

                for ( int i = 1; i < numlisteners; i++ ) {
                    float temp;

                    result = g_eventsystemi->get3DListenerAttributes( i, &listenerpos, NULL, NULL, NULL );
                    if ( result != FMOD_OK ) {
                        return result;
                    }

                    FMOD_Vector_Subtract( &listenerpos, &m_eventi->m_data_3d.m_pos, &diff );
                    temp = FMOD_Vector_GetLength( &diff );
                    if ( temp < m_value ) {
                        m_value = temp;
                    }
                }
            }

            result = setValueInternal( m_value );
            if ( result != FMOD_OK ) {
                return result;
            }
        }
    } else if ( auto_type == EVENTPARAMETERDEF_AUTOMATIC_LISTENERANGLE ) {
        FMOD_VECTOR currdiff;
        FMOD_VECTOR front, right;
        float       distance;
        float       x, z;
        int         numlisteners;

        result = g_eventsystemi->get3DNumListeners( &numlisteners );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( m_eventi->getMode() & FMOD_3D_HEADRELATIVE ) {
            FMOD_Vector_Set( &front, 0.0f, 0.0f, 1.0f );
            FMOD_Vector_Set( &right, 1.0f, 0.0f, 0.0f );

            memcpy( &currdiff, &m_eventi->m_data_3d.m_pos, sizeof( FMOD_VECTOR ) );
            distance = FMOD_Vector_GetLength( &currdiff );
        } else {
            FMOD_VECTOR listenerpos;
            FMOD_VECTOR up;

            result = g_eventsystemi->get3DListenerAttributes( 0, &listenerpos, NULL, &front, &up );
            if ( result != FMOD_OK ) {
                return result;
            }

            FMOD_Vector_Subtract( &m_eventi->m_data_3d.m_pos, &listenerpos, &currdiff );
            distance = FMOD_Vector_GetLength( &currdiff );

            // The nearest listener. Quirk: every pass reads listener 0 again, so only listener 0 counts.
            for ( int i = 1; i < numlisteners; i++ ) {
                float       dist;
                FMOD_VECTOR diff, f, u;

                result = g_eventsystemi->get3DListenerAttributes( 0, &listenerpos, NULL, &f, &u );
                if ( result != FMOD_OK ) {
                    return result;
                }

                FMOD_Vector_Subtract( &m_eventi->m_data_3d.m_pos, &listenerpos, &diff );
                dist = FMOD_Vector_GetLength( &diff );
                if ( dist < distance ) {
                    currdiff = diff;
                    front    = f;
                    up       = u;
                    distance = dist;
                }
            }

            FMOD_Vector_CrossProduct( &front, &up, &right );
        }

        if ( g_eventsystemi->m_system_initflags & FMOD_INIT_3D_RIGHTHANDED ) {
            front.z    = -front.z;
            currdiff.z = -currdiff.z;
        }

        if ( distance <= 0.0f ) {
            FMOD_Vector_Set( &currdiff, 0.0f, 0.0f, 0.0f );
        } else {
            FMOD_Vector_Scale( &currdiff, 1.0f / distance, &currdiff );
        }

        x = FMOD_Vector_DotProduct( &currdiff, &right );
        z = FMOD_Vector_DotProduct( &currdiff, &front );

        m_value = (float)fixedAtan2Degrees( (int)( ANGLE_INPUT_SCALE * x ), (int)( ANGLE_INPUT_SCALE * z ) );
        if ( m_value >= 180.0f ) {
            m_value -= 360.0f;
        }

        result = setValueInternal( m_value );
        if ( result != FMOD_OK ) {
            return result;
        }
    } else if ( auto_type == EVENTPARAMETERDEF_AUTOMATIC_EVENTANGLE ) {
        FMOD_VECTOR currdiff;
        float       distance;
        int         numlisteners;

        // An event without an orientation has no angle.
        if ( FMOD_Vector_DotProduct( &m_eventi->m_data_3d.m_orientation, &m_eventi->m_data_3d.m_orientation ) == 0.0f ) {
            result = setValueInternal( 0.0f );
            return result;
        }

        result = g_eventsystemi->get3DNumListeners( &numlisteners );
        if ( result != FMOD_OK ) {
            return result;
        }

        if ( m_eventi->getMode() & FMOD_3D_HEADRELATIVE ) {
            FMOD_Vector_Scale( &m_eventi->m_data_3d.m_pos, -1.0f, &currdiff );
            distance = FMOD_Vector_GetLength( &currdiff );
        } else {
            FMOD_VECTOR listenerpos;

            result = g_eventsystemi->get3DListenerAttributes( 0, &listenerpos, NULL, NULL, NULL );
            if ( result != FMOD_OK ) {
                return result;
            }

            FMOD_Vector_Subtract( &listenerpos, &m_eventi->m_data_3d.m_pos, &currdiff );
            distance = FMOD_Vector_GetLength( &currdiff );

            // The nearest listener. Quirk: every pass reads listener 0 again, so only listener 0 counts.
            for ( int i = 1; i < numlisteners; i++ ) {
                float       dist;
                FMOD_VECTOR diff;

                result = g_eventsystemi->get3DListenerAttributes( 0, &listenerpos, NULL, NULL, NULL );
                if ( result != FMOD_OK ) {
                    return result;
                }

                FMOD_Vector_Subtract( &listenerpos, &m_eventi->m_data_3d.m_pos, &diff );
                dist = FMOD_Vector_GetLength( &diff );
                if ( dist < distance ) {
                    currdiff = diff;
                    distance = dist;
                }
            }
        }

        if ( g_eventsystemi->m_system_initflags & FMOD_INIT_3D_RIGHTHANDED ) {
            currdiff.z = -currdiff.z;
        }

        if ( distance <= 0.0f ) {
            FMOD_Vector_Set( &currdiff, 0.0f, 0.0f, 0.0f );
        } else {
            FMOD_Vector_Scale( &currdiff, 1.0f / distance, &currdiff );
        }

        m_value = FMOD_Vector_DotProduct( &currdiff, &m_eventi->m_data_3d.m_orientation );
        m_value = 180.0f * ( (float)acos( m_value ) / FMOD_PI );
        m_value = m_value > 0.0f ? m_value : 0.0f;
        m_value = m_value < 180.0f ? m_value : 180.0f;

        result = setValueInternal( m_value );
        if ( result != FMOD_OK ) {
            return result;
        }
    } else if ( m_flags & EVENTPARAMETER_FLAG_SEEKING ) {
        float abs_parameter_change = m_def->m_seekspeed * ( (float)delta / 1000.0f );

        if ( m_seektarget > m_value ) {
            m_value += abs_parameter_change;
            if ( m_value > m_seektarget ) {
                m_value = m_seektarget;
            }
        } else {
            m_value -= abs_parameter_change;
            if ( m_value < m_seektarget ) {
                m_value = m_seektarget;
            }
        }

        if ( m_value == m_seektarget ) {
            m_flags &= ~EVENTPARAMETER_FLAG_SEEKING;
        }
    } else if ( m_def->m_velocity != 0.0f ) {
        bool stop_event = false;
        bool found_sustain;

        m_value += m_def->m_velocity * ( (float)delta / 1000.0f );

        if ( m_value > 1.0f ) {
            if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_LOOP ) {
                m_value -= 1.0f;
                m_flags |= EVENTPARAMETER_FLAG_WRAPPED;
            } else if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_HOLD ) {
                m_value = 1.0f;
            } else if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_ONESHOT ) {
                m_value    = 1.0f;
                stop_event = true;
            }
        } else if ( m_value < 0.0f ) {
            if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_LOOP ) {
                m_value += 1.0f;
                m_flags |= EVENTPARAMETER_FLAG_WRAPPED;
            } else if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_HOLD ) {
                m_value = 0.0f;
            } else if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_ONESHOT ) {
                // Quirk: unlike the end of the range, the value is not clamped here.
                stop_event = true;
            }
        }

        found_sustain = false;
        if ( m_def->m_sustainpoint ) {
            result = checkSustainPoints( &found_sustain );
            if ( result != FMOD_OK ) {
                return result;
            }
        }

        if ( stop_event && !found_sustain ) {
            m_eventi->setFlags( m_eventi->getFlags() | EVENTI_FLAG_PARAMETERSTOP );
        }
    }

    if ( m_value != m_oldvalue ) {
        flagEnvelopesForUpdate();
    }

    return FMOD_OK;
} // 0x804C842C

/*
====================
EventParameterI::setValueInternal

Sets the value from one in the parameter's range, as 0 to 1. Inlined into update; its out-of-line
copy is dead-stripped (Gormiti map: UNUSED).
====================
*/
FMOD_RESULT EventParameterI::setValueInternal( float value ) {
    float oldvalue = m_value;

    m_value = ( value - m_rangemin ) / ( m_rangemax - m_rangemin );
    m_value = m_value < 1.0f ? m_value : 1.0f;
    m_value = m_value > 0.0f ? m_value : 0.0f;

    if ( m_value != oldvalue ) {
        m_flags |= EVENTPARAMETER_FLAG_CHANGED;
    }

    return FMOD_OK;
} // no copy in retail (inlined)

/*
====================
EventParameterI::checkSustainPoints

Stops the value at the first sustain point it passed in this update; found tells whether it did.
A value that wrapped round is checked from where it was to the end of the range, then from the
start of the range to where it is.
====================
*/
FMOD_RESULT EventParameterI::checkSustainPoints( bool *found ) {
    FMOD_RESULT result;

    if ( m_flags & EVENTPARAMETER_FLAG_WRAPPED ) {
        bool tmp_found;

        if ( m_def->m_velocity >= 0.0f ) {
            result = checkSustainPoints( m_oldvalue, 1.0f, &tmp_found );
            if ( result != FMOD_OK ) {
                return result;
            }

            if ( tmp_found ) {
                m_flags &= ~EVENTPARAMETER_FLAG_WRAPPED;
            } else {
                result = checkSustainPoints( 0.0f, m_value, &tmp_found );
                if ( result != FMOD_OK ) {
                    return result;
                }
            }
        } else {
            result = checkSustainPoints( m_oldvalue, 0.0f, &tmp_found );
            if ( result != FMOD_OK ) {
                return result;
            }

            if ( tmp_found ) {
                m_flags &= ~EVENTPARAMETER_FLAG_WRAPPED;
            } else {
                result = checkSustainPoints( 1.0f, m_value, &tmp_found );
                if ( result != FMOD_OK ) {
                    return result;
                }
            }
        }

        if ( found ) {
            *found = tmp_found;
        }
    } else {
        if ( m_value == m_oldvalue ) {
            if ( found ) {
                *found = false;
            }
            return FMOD_OK;
        }

        result = checkSustainPoints( m_oldvalue, m_value, found );
        return result;
    }

    return FMOD_OK;
} // 0x804C9160

/*
====================
EventParameterI::checkSustainPoints

Stops the value at the first sustain point between start and end not yet keyed off. Inlined into
checkSustainPoints( bool * ); its out-of-line copy is dead-stripped (Gormiti map: UNUSED).
====================
*/
FMOD_RESULT EventParameterI::checkSustainPoints( float start, float end, bool *found ) {
    int index;

    if ( found ) {
        *found = false;
    }

    index = findSustainPoint( start, end, &m_keyoff );
    if ( index >= 0 ) {
        m_value = m_def->m_sustainpoint[index];
        if ( found ) {
            *found = true;
        }
    }

    return FMOD_OK;
} // no copy in retail (inlined)

/*
====================
EventParameterI::valueOnInterval

Whether value is in [start, start + length); an interval that ends at 1 includes its end.
====================
*/
bool EventParameterI::valueOnInterval( float value, float start, float length ) {
    float max = start + length;

    if ( value == 1.0f ) {
        return value >= start && value <= max;
    }
    return value >= start && value < max;
} // 0x804C9370

/*
====================
EventParameterI::onInterval
====================
*/
FMOD_RESULT EventParameterI::onInterval( float start, float length, bool *result ) {
    if ( !result || length < 0.0f ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *result = valueOnInterval( m_value, start, length );

    return FMOD_OK;
} // 0x804C93C4

/*
====================
EventParameterI::passedInterval

Whether the value reached [start, start + length] in this update.
====================
*/
FMOD_RESULT EventParameterI::passedInterval( float start, float length, bool *result ) {
    if ( !result || length < 0.0f ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *result = false;

    float min, max;
    if ( m_oldvalue < m_value ) {
        min = m_oldvalue;
        max = m_value;
    } else {
        min = m_value;
        max = m_oldvalue;
    }

    if ( m_flags & EVENTPARAMETER_FLAG_WRAPPED ) {
        // The value went from max round to min.
        if ( start <= min || start + length > max ) {
            *result = true;
        }
    } else {
        if ( start + length > min && start <= max ) {
            *result = true;
        }
    }

    return FMOD_OK;
} // 0x804C9440

/*
====================
EventParameterI::findSustainPoint

The index of the first sustain point from start towards end (either way round), skipping keyoff of
them; *keyoff counts down the points skipped. -1 when there is none.
====================
*/
int EventParameterI::findSustainPoint( float start, float end, int *keyoff ) const {
    if ( start < end ) {
        for ( int i = 0; i < m_def->m_numsustainpoints; i++ ) {
            if ( m_def->m_sustainpoint[i] >= start && m_def->m_sustainpoint[i] <= end ) {
                if ( *keyoff == 0 ) {
                    return i;
                }

                ( *keyoff )--;
            }
        }
    } else {
        for ( int i = m_def->m_numsustainpoints - 1; i >= 0; i-- ) {
            if ( m_def->m_sustainpoint[i] <= start && m_def->m_sustainpoint[i] >= end ) {
                if ( *keyoff == 0 ) {
                    return i;
                }

                ( *keyoff )--;
            }
        }
    }

    return -1;
} // 0x804C94DC

/*
====================
EventParameterI::predictMovement

The range the value will cover from now on and where it will stop (-1: it never stops).
====================
*/
void EventParameterI::predictMovement( float *range_start, float *range_end, float *final_value ) const {
    *range_start = m_value;
    *range_end   = m_value;
    *final_value = m_value;

    float seek_end = m_value;
    if ( m_flags & EVENTPARAMETER_FLAG_SEEKING ) {
        seek_end     = m_seektarget;
        *final_value = seek_end;

        *range_start = *range_start < m_seektarget ? *range_start : m_seektarget;
        *range_end   = *range_end > m_seektarget ? *range_end : m_seektarget;
    }

    if ( m_def->m_velocity != 0.0f ) {
        int keyoff = 0;

        if ( m_eventi->getFlags() & EVENTI_FLAG_TIMEUPDATE ) {
            keyoff = m_keyoff;
        }

        if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_LOOP ) {
            float target, wrap_value;

            if ( m_def->m_velocity > 0.0f ) {
                target     = 1.0f;
                wrap_value = 0.0f;
            } else {
                target     = 0.0f;
                wrap_value = 1.0f;
            }

            bool will_loop = false;
            int  index     = findSustainPoint( seek_end, target, &keyoff );
            if ( index < 0 ) {
                *range_start = *range_start < target ? *range_start : target;
                *range_end   = *range_end > target ? *range_end : target;

                will_loop = true;
                index     = findSustainPoint( wrap_value, seek_end, &keyoff );
            }

            if ( index >= 0 ) {
                *final_value = m_def->m_sustainpoint[index];

                if ( will_loop ) {
                    if ( *final_value < *range_start ) {
                        *range_end = *final_value;
                    } else if ( *final_value > *range_end ) {
                        *range_start = *final_value;
                    } else {
                        *range_start = 0.0f;
                        *range_end   = 1.0f;
                    }
                } else {
                    *range_start = *range_start < *final_value ? *range_start : *final_value;
                    *range_end   = *range_end > *final_value ? *range_end : *final_value;
                }
            } else {
                *final_value = -1.0f;
                *range_start = 0.0f;
                *range_end   = 1.0f;
            }
        } else {
            float target;

            if ( m_def->m_velocity > 0.0f ) {
                target = 1.0f;
            } else {
                target = 0.0f;
            }

            int index = findSustainPoint( seek_end, target, &keyoff );
            if ( index >= 0 ) {
                *final_value = m_def->m_sustainpoint[index];
            } else {
                *final_value = target;
            }

            *range_start = *range_start < *final_value ? *range_start : *final_value;
            *range_end   = *range_end > *final_value ? *range_end : *final_value;
        }
    }
} // 0x804C95B8

/*
====================
EventParameterI::getInfo

The list head local is not in Gormiti's DWARF (an address MWCC folds into the lwzu that walks the list).
====================
*/
FMOD_RESULT EventParameterI::getInfo( int *index, char **name ) {
    if ( index ) {
        LinkedListNode *head = &static_cast<EventImplComplex *>( m_eventi->m_impl )->m_parameterhead;

        *index = head->getNodeIndex( this );
    }
    if ( name ) {
        *name = m_def->m_name;
    }

    return FMOD_OK;
} // 0x804C9890

/*
====================
EventParameterI::setValue

Sets the value, in the parameter's range. An instance that is updated with the time seeks towards
it at the definition's seek speed; the automatic parameters ignore it.
The list head local is not in Gormiti's DWARF (an address MWCC folds into the lwzu that walks the list).
====================
*/
FMOD_RESULT EventParameterI::setValue( float value ) {
    if ( m_def->m_flags & EVENTPARAMETERDEF_FLAG_AUTOMATIC ) {
        return FMOD_OK;
    }

    float v = 0.0f;
    if ( m_rangemax != m_rangemin ) {
        v = ( value - m_rangemin ) / ( m_rangemax - m_rangemin );
    }

    if ( v > 1.0f ) {
        v = 1.0f;
    } else if ( v < 0.0f ) {
        v = 0.0f;
    }

    if ( m_value != v ) {
        if ( m_def->m_seekspeed == 0.0f || !m_eventi || !( m_eventi->getFlags() & EVENTI_FLAG_TIMEUPDATE ) ||
             ( m_eventi && !m_eventi->getOriginal() ) ) {
            m_value    = v;
            m_oldvalue = m_value;
        } else {
            m_seektarget = v;
            m_flags |= EVENTPARAMETER_FLAG_SEEKING;
        }

        flagEnvelopesForUpdate();

        if ( m_eventi && m_eventi->getOriginal() ) {
            FMOD_RESULT       result;
            LinkedListNode   *head = &static_cast<EventImplComplex *>( m_eventi->m_impl )->m_parameterhead;

            // The automatic parameters follow the new value.
            for ( LinkedListNode *node = head->getNext(); node != head; node = node->getNext() ) {
                EventParameterI *parameter = (EventParameterI *)node;

                if ( parameter->m_def->m_flags & EVENTPARAMETERDEF_FLAG_AUTOMATIC ) {
                    FMOD_RESULT result = parameter->update( 0 );
                    if ( result != FMOD_OK ) {
                        return result;
                    }
                }
            }

            result = m_eventi->update();
            if ( result != FMOD_OK ) {
                return result;
            }
        }
    }

    if ( m_eventi && !( m_eventi->getFlags() & EVENTI_FLAG_TIMEUPDATE ) && m_eventi->getOriginal() ) {
        m_flags |= EVENTPARAMETER_FLAG_0x02;
    }

    return FMOD_OK;
} // 0x804C98EC

/*
====================
EventParameterI::getValue
====================
*/
FMOD_RESULT EventParameterI::getValue( float *value ) {
    if ( !m_eventi->getOriginal() ) {
        return FMOD_ERR_INVALID_HANDLE;
    }
    if ( !value ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *value = m_rangemin + m_value * ( m_rangemax - m_rangemin );

    return FMOD_OK;
} // 0x804C9B08

/*
====================
EventParameterI::setVelocity
====================
*/
FMOD_RESULT EventParameterI::setVelocity( float velocity ) {
    if ( !m_eventi->getOriginal() ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ( m_def->m_velocity != velocity ) {
        m_def->m_velocity = velocity;
    }

    return FMOD_OK;
} // 0x804C9B68

/*
====================
EventParameterI::getVelocity
====================
*/
FMOD_RESULT EventParameterI::getVelocity( float *velocity ) {
    if ( !velocity ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *velocity = m_def->m_velocity;

    return FMOD_OK;
} // 0x804C9BB0

/*
====================
EventParameterI::setSeekSpeed
====================
*/
FMOD_RESULT EventParameterI::setSeekSpeed( float seekspeed ) {
    if ( !m_eventi->getOriginal() ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ( m_def->m_seekspeed != seekspeed ) {
        m_def->m_seekspeed = seekspeed;
        if ( m_eventi ) {
            return m_eventi->update();
        }
    }

    return FMOD_OK;
} // 0x804C9BD4

/*
====================
EventParameterI::getSeekSpeed
====================
*/
FMOD_RESULT EventParameterI::getSeekSpeed( float *seekspeed ) {
    if ( !seekspeed ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *seekspeed = m_def->m_seekspeed;

    return FMOD_OK;
} // 0x804C9C2C

/*
====================
EventParameterI::setUserData
====================
*/
FMOD_RESULT EventParameterI::setUserData( void *userdata ) {
    m_userdata = userdata;

    return FMOD_OK;
} // 0x804C9C50

/*
====================
EventParameterI::getUserData
====================
*/
FMOD_RESULT EventParameterI::getUserData( void **userdata ) {
    if ( !userdata ) {
        return FMOD_ERR_INVALID_PARAM;
    }

    *userdata = m_userdata;

    return FMOD_OK;
} // 0x804C9C5C

/*
====================
EventParameterI::keyOff

Lets the value run past the next sustain point.
====================
*/
FMOD_RESULT EventParameterI::keyOff() {
    if ( !m_eventi->getOriginal() ) {
        return FMOD_ERR_INVALID_HANDLE;
    }

    m_keyoff++;

    return FMOD_OK;
} // 0x804C9C7C

/*
====================
EventParameterI::getRange
====================
*/
FMOD_RESULT EventParameterI::getRange( float *rangemin, float *rangemax ) {
    if ( rangemin ) {
        *rangemin = m_rangemin;
    }
    if ( rangemax ) {
        *rangemax = m_rangemax;
    }

    return FMOD_OK;
} // 0x804C9CBC

/*
====================
EventParameterI::flagEnvelopesForUpdate

Inlined into update and setValue; its out-of-line copy is dead-stripped (Gormiti map: UNUSED).
====================
*/
FMOD_RESULT EventParameterI::flagEnvelopesForUpdate() {
    for ( int i = 0; i < m_def->m_numenvelopes; i++ ) {
        if ( m_envelope && m_envelope[i] ) {
            m_envelope[i]->m_flags |= ENVELOPE_FLAG_UPDATE;
        }
    }

    return FMOD_OK;
} // no copy in retail (inlined)

/*
====================
EventParameterI::reset

Gives an instance's parameter its starting value: the minimum, or the parent event's value.
====================
*/
FMOD_RESULT EventParameterI::reset() {
    m_userdata = NULL;

    if ( g_eventsystemi->m_initflags & FMOD_EVENT_INIT_RESETPARAMSTOMINIMUM ) {
        m_rangemin = m_def->m_rangemin_original;
        m_rangemax = m_def->m_rangemax_original;
        m_value    = 0.0f;
        m_oldvalue = 0.0f;
    } else {
        EventParameterI *param_original;

        CHECK_RESULT( m_eventi->getOriginal()->m_impl->getParameterWithDef( m_def, &param_original ) );

        m_rangemin = param_original->m_rangemin;
        m_rangemax = param_original->m_rangemax;
        m_value    = param_original->m_value;
        m_oldvalue = param_original->m_oldvalue;
    }

    m_seektarget = 0.0f;
    m_flags &= ~EVENTPARAMETER_FLAG_SEEKING;

    return FMOD_OK;
} // 0x804C9CE4

/*
====================
EventParameterI::getMemoryInfo
====================
*/
FMOD_RESULT EventParameterI::getMemoryInfo( unsigned int memorybits, unsigned int event_memorybits,
                                            unsigned int *memoryused, unsigned int *memoryused_array ) {
    return FMOD_ERR_UNIMPLEMENTED;
} // 0x804C9DCC

/*
====================
EventParameterDef::EventParameterDef
====================
*/
EventParameterDef::EventParameterDef() {
    init( NULL );
} // 0x804C9DD4

/*
====================
EventParameterDef::init

Makes this a copy of that (its own name and sustain points), or empty without one.
Wall (register): retail holds the zero stored to m_refcnt and m_name in r5 and the name in r0.
====================
*/
FMOD_RESULT EventParameterDef::init( EventParameterDef *that ) {
    if ( that ) {
        m_refcnt = 0;
        if ( that->m_name ) {
            m_name = FMOD_strdup( that->m_name );
            if ( !m_name ) {
                return FMOD_ERR_MEMORY;
            }
        } else {
            m_name = NULL;
        }

        m_velocity          = that->m_velocity;
        m_seekspeed         = that->m_seekspeed;
        m_rangemin_original = that->m_rangemin_original;
        m_rangemax_original = that->m_rangemax_original;
        m_flags             = that->m_flags;
        m_numenvelopes      = that->m_numenvelopes;
        m_sustainpoint      = that->m_sustainpoint;
        m_numsustainpoints  = that->m_numsustainpoints;
        if ( m_numsustainpoints ) {
#line 1434
            m_sustainpoint = (float *)FMOD_Memory_Alloc( m_numsustainpoints * sizeof( float ) );
            if ( !m_sustainpoint ) {
                return FMOD_ERR_MEMORY;
            }

            memcpy( m_sustainpoint, that->m_sustainpoint, m_numsustainpoints * sizeof( float ) );
        } else {
            m_sustainpoint = NULL;
        }
    } else {
        m_refcnt            = 0;
        m_name              = NULL;
        m_velocity          = 0.0f;
        m_seekspeed         = 0.0f;
        m_rangemin_original = 0.0f;
        m_rangemax_original = 0.0f;
        m_flags             = 0;
        m_numenvelopes      = 0;
        m_numsustainpoints  = 0;
        m_sustainpoint      = NULL;
    }

    return FMOD_OK;
} // 0x804C9E08

/*
====================
EventParameterDef::release

Inlined into EventParameterI::release; its out-of-line copy is dead-stripped (Gormiti map: UNUSED).
====================
*/
// Body kept (Gormiti map: UNUSED out-of-line copy): its three file-name literals (@8054 to @8056) are in the target.
FMOD_RESULT EventParameterDef::release() {
    if ( m_sustainpoint ) {
#line 1468
        FMOD_Memory_Free( m_sustainpoint );
    }
    if ( m_name ) {
#line 1472
        FMOD_Memory_Free( m_name );
    }

#line 1475
    FMOD_Memory_Free( this );

    return FMOD_OK;
} // no copy in retail (inlined)

/*
====================
EventParameter::getInfo
====================
*/
FMOD_RESULT EventParameter::getInfo( int *index, char **name ) {
    FMOD_RESULT      result;
    EventParameterI *parameteri;

    result = EventParameterI::validate( this, &parameteri );
    if ( result != FMOD_OK ) {
        return result;
    }

    return parameteri->getInfo( index, name );
} // 0x804C9F4C

/*
====================
EventParameter::getRange
====================
*/
FMOD_RESULT EventParameter::getRange( float *rangemin, float *rangemax ) {
    FMOD_RESULT      result;
    EventParameterI *parameteri;

    result = EventParameterI::validate( this, &parameteri );
    if ( result != FMOD_OK ) {
        return result;
    }

    return parameteri->getRange( rangemin, rangemax );
} // 0x804C9FB0

/*
====================
EventParameter::setValue
====================
*/
FMOD_RESULT EventParameter::setValue( float value ) {
    FMOD_RESULT      result;
    EventParameterI *parameteri;

    result = EventParameterI::validate( this, &parameteri );
    if ( result != FMOD_OK ) {
        return result;
    }

    return parameteri->setValue( value );
} // 0x804CA014

/*
====================
EventParameter::getValue
====================
*/
FMOD_RESULT EventParameter::getValue( float *value ) {
    FMOD_RESULT      result;
    EventParameterI *parameteri;

    result = EventParameterI::validate( this, &parameteri );
    if ( result != FMOD_OK ) {
        return result;
    }

    return parameteri->getValue( value );
} // 0x804CA068

// EventParameter::setVelocity, getVelocity, setSeekSpeed, getSeekSpeed, setUserData, getUserData,
// keyOff and getMemoryInfo: declared only (Gormiti map: UNUSED, no data of their own).

} // namespace FMOD
