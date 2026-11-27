// Reference: SHSM include/fmod/dlmalloc.h
/*
 * dlmalloc.h: the mspace interface of Doug Lea's malloc as FMOD Ex embeds it (src/fmod/dlmalloc.cpp).
 */
// Reference: Doug Lea's malloc (dlmalloc) 2.8.3, public domain (malloc_params, mspace and the mspace_* routines)
#ifndef _FMOD_DLMALLOC_H
#define _FMOD_DLMALLOC_H

#include <stddef.h>

namespace FMOD {

/*
  malloc_params holds global properties, including those that can be
  dynamically set using mallopt. FMOD keeps the one instance in its global state
  (Global::mDLMallocParams) instead of a static of dlmalloc.cpp.
*/
struct malloc_params {
    size_t       magic;
    size_t       page_size;
    size_t       granularity;
    size_t       mmap_threshold;
    size_t       trim_threshold;
    unsigned int default_mflags;
};

/*
  mspace is an opaque type representing an independent
  region of space that supports mspace_malloc, etc.
*/
typedef void *mspace;

mspace create_mspace_with_base( void *base, size_t capacity, int locked );
void  *mspace_malloc( mspace msp, size_t bytes );
void   mspace_free( mspace msp, void *mem );
void  *mspace_realloc( mspace msp, void *mem, size_t newsize );

// The rest of the mspace interface. FMOD compiles these but calls none of them: the Gormiti map lists each
// UNUSED in dlmalloc.obj, so they are declared only.
struct mallinfo;
void   *mspace_calloc( mspace msp, size_t n_elements, size_t elem_size );
void   *mspace_memalign( mspace msp, size_t alignment, size_t bytes );
void  **mspace_independent_calloc( mspace msp, size_t n_elements, size_t elem_size, void *chunks[] );
void  **mspace_independent_comalloc( mspace msp, size_t n_elements, size_t sizes[], void *chunks[] );
int     mspace_trim( mspace msp, size_t pad );
size_t  mspace_footprint( mspace msp );
size_t  mspace_max_footprint( mspace msp );
struct mallinfo mspace_mallinfo( mspace msp );
int     mspace_mallopt( int param_number, int value );

} // namespace FMOD

#endif /* _FMOD_DLMALLOC_H */
