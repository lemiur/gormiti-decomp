// Reference: SHSM include/fmod/fmod_memory.h
/*
 * FMOD's memory pool and global state. Class names invented (FMOD convention); members are named
 * from their use in retail where it is clear and by offset where it is not.
 */
#ifndef _FMOD_MEMORY_H
#define _FMOD_MEMORY_H

#include <libs/FMOD/src/fmod.h>
#include <libs/FMOD/src/fmod_linkedlist.h>
#include <libs/FMOD/src/fmod_os_misc.h>
#include <libs/FMOD/src/fmod_channeli.h>
#include <libs/FMOD/src/fmod_types.h>
#include <libs/FMOD/lib/dlmalloc/dlmalloc.h>
#include <libs/FMOD/src/fmod_globals.h>

namespace FMOD {

/*
 * A memory pool: either a fixed block of user memory carved into blocks, or a front for
 * allocation callbacks. Its size is not known yet.
 */
class MemPool {
public:
    enum { MAX_THREADS = 32 };   // slots of the thread table (name invented; the arrays are 32 long)

    // Sets the pool up over a block of user memory.
    FMOD_RESULT init( void *poolmem, int poollen, int blocksize );
    // A zero-filled allocation, tagged with the source file and line.
    void *calloc( int len, const char *file, int line, FMOD_MEMORY_TYPE type );
    // An allocation, zero-filled when clear is set.
    void *alloc( int len, const char *file, int line, FMOD_MEMORY_TYPE type, bool clear );
    // Resizes an allocation of this pool, keeping its contents; a NULL ptr allocates.
    void *realloc( void *ptr, int len, const char *file, int line, FMOD_MEMORY_TYPE type );
    // Frees an allocation of this pool.
    void free( void *ptr, const char *file, int line, FMOD_MEMORY_TYPE type );
    // Releases the pool's memory and goes back to the default allocation callbacks.
    void close();
    // Marks numblocks blocks from blockoffset as used (value set) or free (value clear) in the bitmap.
    void set( int blockoffset, int value, int numblocks );

    // Name invented: installs the allocation callbacks (all NULL for a pool of user memory).
    void setCallbacks( FMOD_MEMORY_ALLOCCALLBACK useralloc, FMOD_MEMORY_REALLOCCALLBACK userrealloc,
                       FMOD_MEMORY_FREECALLBACK userfree ) {
        mAlloc   = useralloc;
        mRealloc = userrealloc;
        mFree    = userfree;
    }

    // Members up to 0x138: Gormiti DWARF (sibling.exe types FMOD::MemPool).
    unsigned char              *mBitmap;                        // 0x00
    unsigned char              *mData;                          // 0x04
    bool                        mCustomPool;                    // 0x08
    int                         mSizeBytes;                     // 0x0C
    int                         mSizeBlocks;                    // 0x10
    int                         mNumBlocks;                     // 0x14
    int                         mMaxBlocks;                     // 0x18
    unsigned int                mCurrentAllocated[MAX_THREADS + 1]; // 0x1C, a counter per slot of the thread table
    unsigned int                mCurrentAllocatedThreadID[MAX_THREADS]; // 0xA0, the thread that owns each slot (0 = free)
    unsigned int                mMaxAllocated;                  // 0x120
    unsigned int                mMaxAllocatedSecondary;         // 0x124
    unsigned int                mCurrentAllocatedSecondary;     // 0x128
    int                         mActualMaxBytes;                // 0x12C
    int                         mWastage;                       // 0x130
    int                         mFirstFreeBlock;                // 0x134
    FMOD_MEMORY_ALLOCCALLBACK   mAlloc;     // 0x138, NULL when the pool owns user memory
    FMOD_MEMORY_REALLOCCALLBACK mRealloc;   // 0x13C
    FMOD_MEMORY_FREECALLBACK    mFree;      // 0x140

    // ---- fmod_globals: the pool's full size and its lifetime (Gormiti DWARF: size 0x150) ----
    void                       *mDLMallocSpace; // 0x144
    FMOD_OS_CRITICALSECTION    *mCrit;          // 0x148
    int                         mBlockSize;     // 0x14C

    MemPool();
    ~MemPool();
};

/*
 * The header in front of each allocation of a MemPool (Gormiti DWARF: size 0x10). A pool that keeps its
 * blocks in a bitmap holds the offset of the first block in mBlockOffset.
 */
class MemBlockHeader {
public:
    int          mSize;         // 0x00, bytes asked for
    int          mNumBlocks;    // 0x04, blocks taken (0 unless the pool is a bitmap)
    int          mBlockOffset;  // 0x08
    unsigned int mThreadID;     // 0x0C, the slot of the thread table of the allocating thread
};

/*
 * A block of memory shared by its users and freed with the last of them (Gormiti DWARF: size 8).
 */
class MemSingleton {
public:
    void *mBuffer;      // 0x0
    int   mRefCount;    // 0x4

    ~MemSingleton() {
        free( "", 0 );
    }

    void       *alloc( int size, const char *file, int line );
    void        free( const char *file, int line );
};

// The default allocation callbacks, on the operating system's heap (names invented).
void *Memory_DefaultMalloc( unsigned int size, FMOD_MEMORY_TYPE type );
void *Memory_DefaultRealloc( void *ptr, unsigned int size, FMOD_MEMORY_TYPE type );
void  Memory_DefaultFree( void *ptr, FMOD_MEMORY_TYPE type );

} // namespace FMOD

// Allocation through the global pool, tagged with the caller's file and line.
#define FMOD_Memory_Alloc( _len )   FMOD::gGlobal->mMemPool->alloc( _len, __FILE__, __LINE__, 0, false )
#define FMOD_Memory_Calloc( _len )  FMOD::gGlobal->mMemPool->calloc( _len, __FILE__, __LINE__, 0 )
#define FMOD_Memory_CallocType( _len, _type ) FMOD::gGlobal->mMemPool->calloc( _len, __FILE__, __LINE__, _type )
#define FMOD_Memory_Free( _ptr )    FMOD::gGlobal->mMemPool->free( _ptr, __FILE__, __LINE__, 0 )
#define FMOD_Memory_ReallocType( _ptr, _len, _type ) FMOD::gGlobal->mMemPool->realloc( _ptr, _len, __FILE__, __LINE__, _type )

// Owns an allocation of the global pool and frees it when it goes out of scope, unless release has
// handed it on. Name from the target (the string of ~AutoFreePtr, "fmod_memory.h"); its free carries
// line 245 (the #line below). Member names invented.
class AutoFreePtr {
public:
    AutoFreePtr( void *ptr ) { mPtr = ptr; }
    ~AutoFreePtr() {
        if ( mPtr ) {
#line 245
            FMOD_Memory_Free( mPtr );
        }
    }

    // Gives up ownership and returns the allocation: it is no longer freed here.
    void *release() {
        void *ptr = mPtr;
        mPtr      = NULL;
        return ptr;
    }

private:
    void *mPtr;
};

// Owns an object with a release method and releases it when it goes out of scope. Name from the
// target (the map's ~AutoPtr<FMOD::Bundle> in fmod_eventprojecti.obj); header unconfirmed, member names
// invented.
template <class T> class AutoPtr {
public:
    AutoPtr( T *ptr ) { mPtr = ptr; }
    ~AutoPtr() {
        if ( mPtr ) {
            mPtr->release();
        }
    }

private:
    T *mPtr;
};

#endif /* _FMOD_MEMORY_H */
