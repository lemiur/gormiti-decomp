// Reference: SHSM include/fmod/fmod_eventparameteri.h
/*
 * FMOD::EventParameterI: a parameter of an event instance (the value an event's envelopes and
 * conditions read). Polymorphic: the 12 slots are the public EventParameter interface.
 * Layout and virtuals: Gormiti DWARF (sibling.exe types EventParameterI), size 0x3C, and
 * __vt__Q24FMOD15EventParameterI. Non-virtual methods are declared as units use them.
 */
#ifndef _FMOD_EVENTPARAMETERI_H
#define _FMOD_EVENTPARAMETERI_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_linkedlist.h>

namespace FMOD {

class EventEnvelope;
class EventI;
class EventParameter;
class EventParameterDef;

// ---- added for fmod_eventparameteri (names invented from use) ----
// EventParameterDef::m_flags bits.
#define EVENTPARAMETERDEF_FLAG_HOLD             0x00000002  // a velocity parameter stops at the end of its range
#define EVENTPARAMETERDEF_FLAG_ONESHOT          0x00000004  // a velocity parameter stops its event at the end of its range
#define EVENTPARAMETERDEF_FLAG_LOOP             0x00000008  // a velocity parameter wraps round at the end of its range
#define EVENTPARAMETERDEF_FLAG_AUTOMATIC        0x00000030  // the automatic parameter types (update sets the value)
#define EVENTPARAMETERDEF_AUTOMATIC_DISTANCE    0x00000010  // the distance from the nearest listener
#define EVENTPARAMETERDEF_AUTOMATIC_LISTENERANGLE 0x00000020  // the event's direction seen from the listener, -180 to 180
#define EVENTPARAMETERDEF_AUTOMATIC_EVENTANGLE  0x00000030  // the listener's direction seen from the event's cone, 0 to 180

// EventParameterI::m_flags bits.
#define EVENTPARAMETER_FLAG_SEEKING             0x00000001  // the value moves towards m_seektarget
#define EVENTPARAMETER_FLAG_0x02                0x00000002  // set by setValue on an instance that is not time-updated
#define EVENTPARAMETER_FLAG_WRAPPED             0x00000004  // the value wrapped round in this update
#define EVENTPARAMETER_FLAG_CHANGED             0x00000008  // setValueInternal changed the value

// The definition of an event parameter, shared by the event's instances. size 0x28
// (Gormiti DWARF: sibling.exe types EventParameterDef)
class EventParameterDef {
public:
    int          m_refcnt;              // 0x00
    char        *m_name;                // 0x04
    float        m_velocity;            // 0x08, range units per second
    float        m_rangemin_original;   // 0x0C
    float        m_rangemax_original;   // 0x10
    float        m_seekspeed;           // 0x14, range units per second
    float       *m_sustainpoint;        // 0x18, m_numsustainpoints values, 0 to 1
    int          m_numsustainpoints;    // 0x1C
    unsigned int m_flags;               // 0x20, EVENTPARAMETERDEF_FLAG_*
    int          m_numenvelopes;        // 0x24

    EventParameterDef();
    FMOD_RESULT init( EventParameterDef *that );
    FMOD_RESULT release();
};
// ---- end fmod_eventparameteri ----

class EventParameterI : public LinkedListNode {
public:
    EventParameterDef *m_def;           // 0x0C
    float              m_value;         // 0x10
    float              m_seektarget;    // 0x14
    float              m_oldvalue;      // 0x18
    int                m_keyoff;        // 0x1C
    unsigned int       m_flags;         // 0x20
    float              m_rangemin;      // 0x24
    float              m_rangemax;      // 0x28
    EventEnvelope    **m_envelope;      // 0x2C
    EventI            *m_eventi;        // 0x30
    void              *m_userdata;      // 0x34

    // vtable pointer at 0x38: the first virtual below
    virtual FMOD_RESULT getInfo( int *index, char **name );                                 // slot 0x08
    virtual FMOD_RESULT getRange( float *rangemin, float *rangemax );                       // slot 0x0C
    virtual FMOD_RESULT setValue( float value );                                            // slot 0x10
    virtual FMOD_RESULT getValue( float *value );                                           // slot 0x14
    virtual FMOD_RESULT setVelocity( float velocity );                                      // slot 0x18
    virtual FMOD_RESULT getVelocity( float *velocity );                                     // slot 0x1C
    virtual FMOD_RESULT setSeekSpeed( float seekspeed );                                    // slot 0x20
    virtual FMOD_RESULT getSeekSpeed( float *seekspeed );                                   // slot 0x24
    virtual FMOD_RESULT setUserData( void *userdata );                                      // slot 0x28
    virtual FMOD_RESULT getUserData( void **userdata );                                     // slot 0x2C
    virtual FMOD_RESULT keyOff();                                                           // slot 0x30
    virtual FMOD_RESULT getMemoryInfo( unsigned int memorybits, unsigned int event_memorybits,
                                       unsigned int *memoryused, unsigned int *memoryused_array ); // slot 0x34

    // ---- added for fmod_eventparameteri (signatures from the retail names) ----
    static FMOD_RESULT validate( EventParameter *parameter, EventParameterI **parameteri );

    EventParameterI();
    FMOD_RESULT init( EventParameterDef *def );
    FMOD_RESULT release();
    FMOD_RESULT update( unsigned int delta );
    FMOD_RESULT setValueInternal( float value );
    FMOD_RESULT checkSustainPoints( bool *found );
    FMOD_RESULT checkSustainPoints( float start, float end, bool *found );
    bool valueOnInterval( float value, float start, float length );
    FMOD_RESULT onInterval( float start, float length, bool *result );
    FMOD_RESULT passedInterval( float start, float length, bool *result );
    int findSustainPoint( float start, float end, int *keyoff ) const;
    void predictMovement( float *range_start, float *range_end, float *final_value ) const;
    FMOD_RESULT flagEnvelopesForUpdate();
    FMOD_RESULT reset();
    // ---- end fmod_eventparameteri ----
};

} // namespace FMOD

#endif /* _FMOD_EVENTPARAMETERI_H */
