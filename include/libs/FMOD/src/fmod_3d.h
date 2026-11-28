/*
 * fmod_3d.h: FMOD's vector helpers (the Final ELF's line tables name the header, included by
 * fmod_eventparameteri.cpp after fmod_settings.h). Macro names invented after FMOD's
 * FMOD_<Module>_<Verb> convention; the bodies are the operations retail inlines. The dot product
 * is an inline function: retail evaluates its result into a temporary before comparing it with a
 * constant (EventParameterI::update), as an inlined call does.
 */
#ifndef _FMOD_3D_H
#define _FMOD_3D_H

#include <math.h>
#include <libs/FMOD/src/fmod.h>

#define FMOD_PI 3.14159265358979323846f

#define FMOD_Vector_Set( _v, _x, _y, _z ) \
    {                                     \
        ( _v )->x = ( _x );               \
        ( _v )->y = ( _y );               \
        ( _v )->z = ( _z );               \
    }

// _r = _a - _b
#define FMOD_Vector_Subtract( _a, _b, _r ) \
    {                                      \
        ( _r )->x = ( _a )->x - ( _b )->x; \
        ( _r )->y = ( _a )->y - ( _b )->y; \
        ( _r )->z = ( _a )->z - ( _b )->z; \
    }

// _r = _a * _s
#define FMOD_Vector_Scale( _a, _s, _r ) \
    {                                   \
        ( _r )->x = ( _a )->x * ( _s ); \
        ( _r )->y = ( _a )->y * ( _s ); \
        ( _r )->z = ( _a )->z * ( _s ); \
    }

// a . b
static inline float FMOD_Vector_DotProduct( const FMOD_VECTOR *a, const FMOD_VECTOR *b ) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// _r = _a x _b
#define FMOD_Vector_CrossProduct( _a, _b, _r )                      \
    {                                                               \
        ( _r )->x = ( _a )->y * ( _b )->z - ( _a )->z * ( _b )->y; \
        ( _r )->y = ( _a )->z * ( _b )->x - ( _a )->x * ( _b )->z; \
        ( _r )->z = ( _a )->x * ( _b )->y - ( _a )->y * ( _b )->x; \
    }

#define FMOD_Vector_GetLength( _a ) ( (float)sqrt( FMOD_Vector_DotProduct( _a, _a ) ) )

#endif /* _FMOD_3D_H */
