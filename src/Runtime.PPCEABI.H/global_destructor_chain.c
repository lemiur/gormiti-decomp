// Reference: SHSM src/Runtime.PPCEABI.H/global_destructor_chain.c

#include <PowerPC_EABI_Support/Runtime/NMWException.h>

#define MAX_ATEXIT_FUNCS 64

static DestructorChain atexit_funcs[MAX_ATEXIT_FUNCS];
static int atexit_curr_func = 0;

DestructorChain* __global_destructor_chain = 0;

/* Links a constructed static object into the chain destroyed at exit; the
 * compiler supplies the chain node storage in regmem. */
// 0x802D1354
void* __register_global_object(void* object, void* destructor, void* regmem) {
    DestructorChain* entry = (DestructorChain*)regmem;

    entry->next = __global_destructor_chain;
    entry->destructor = destructor;
    entry->object = object;
    __global_destructor_chain = entry;

    return object;
}

/* Destroys registered static objects in reverse order of construction. */
// 0x802D136C
void __destroy_global_chain(void) {
    DestructorChain* iter;

    while ((iter = __global_destructor_chain) != 0) {
        __global_destructor_chain = iter->next;
        DTORCALL_COMPLETE(iter->destructor, iter->object);
    }
}

/* Registers an atexit callback in the static destructor chain. */
// 0x802D13B4
int __register_atexit(void (*func)(void)) {
    if (atexit_curr_func == MAX_ATEXIT_FUNCS) {
        return -1;
    }

    __register_global_object(0, (void*)func, &atexit_funcs[atexit_curr_func++]);
    return 0;
}
