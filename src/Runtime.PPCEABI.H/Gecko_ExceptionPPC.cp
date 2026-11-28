// Reference: zeldaret/tp libs/PowerPC_EABI_Support/Runtime/Src/Gecko_ExceptionPPC.cp
//
// NonMatching: 5/12 exact (__unregister_fragment, ExPPC_FindExceptionFragment, ExPPC_LongJump, __throw,
// __end__catch). Remaining diffs: __register_fragment (2 rows), ExPPC_FindExceptionRecord (binary search
// loop schedule), ExPPC_NextAction (bitfield extract / switch jump table), ExPPC_PopStackFrame (8x unrolled
// register-restore loop schedule), ExPPC_UnwindStack (27 rows), __unexpected (2 rows: catch(...) active
// CatchInfo access), ExPPC_ThrowHandler (switch / CatchInfo setup).

#include <PowerPC_EABI_Support/Runtime/Gecko_ExceptionPPC.h>

#define MAX_FRAGMENTS 32

#define EX_ACTION_MASK 0x7F
#define EX_ACTION_END 0x80

#define EXACTION_ENDOFLIST 0
#define EXACTION_BRANCH 1
#define EXACTION_DESTROYLOCAL 2
#define EXACTION_DESTROYLOCALCOND 3
#define EXACTION_DESTROYLOCALPOINTER 4
#define EXACTION_DESTROYLOCALARRAY 5
#define EXACTION_DESTROYBASE 6
#define EXACTION_DESTROYMEMBER 7
#define EXACTION_DESTROYMEMBERCOND 8
#define EXACTION_DESTROYMEMBERARRAY 9
#define EXACTION_DELETEPOINTER 10
#define EXACTION_DELETEPOINTERCOND 11
#define EXACTION_CATCHBLOCK 12
#define EXACTION_ACTIVECATCHBLOCK 13
#define EXACTION_TERMINATE 14
#define EXACTION_SPECIFICATION 15
#define EXACTION_CATCHBLOCK_32 16

typedef unsigned char exaction_type;

namespace std {
class exception {
public:
    virtual ~exception() {}
    virtual const char* what() const {
        return "exception";
    }
};

class bad_exception : public exception {
public:
    virtual ~bad_exception() {}
    virtual const char* what() const {
        return "bad_exception";
    }
};

extern void unexpected();
extern void terminate();
} // namespace std

typedef struct ProcessInfo {
    __eti_init_info* exception_info;
    char* TOC;
    int active;
} ProcessInfo;

typedef struct ExceptionTableIndex {
    unsigned long functionoffset;
    unsigned long eti_field;
    unsigned long exceptionoffset;
} ExceptionTableIndex;

#define ETI_GetDirectStore(x) (((x) >> 31) & 1)
#define ETI_GetFunctionSize(x) ((x) & 0x7FFFFFFF)

typedef struct ExceptionTable {
    unsigned short et_field;
    unsigned short et_pad;
} ExceptionTable;

typedef struct ExceptionTableSmall {
    unsigned short et_field;
} ExceptionTableSmall;

#define ET_GetSavedGPRs(x) (((x) >> 11) & 0x1F)
#define ET_GetSavedFPRs(x) (((x) >> 6) & 0x1F)
#define ET_GetSavedCR(x) (((x) >> 5) & 1)
#define ET_GetHasFramePointer(x) (((x) >> 4) & 1)
#define ET_GetLargeFrame(x) (((x) >> 3) & 1)
#define ET_GetHasElfVector(x) (((x) >> 1) & 1)

typedef struct ExceptionRangeSmall {
    unsigned short start;
    unsigned short end;
    unsigned short action;
} ExceptionRangeSmall;

typedef struct ExceptionRangeLarge {
    unsigned long start;
    unsigned short size;
    unsigned short action;
} ExceptionRangeLarge;

typedef struct FragmentInfo {
    ExceptionTableIndex* exception_table_start;
    ExceptionTableIndex* exception_table_end;
    char* code_start;
    char* reserved1;
    char* data_start;
    char* reserved2;
    char* TOC;
    int active;
} FragmentInfo;

typedef struct MWExceptionInfo {
    ExceptionTableSmall* current_function;
    char* exception_record;
    char* action_pointer;
    char* code_section;
    char* data_section;
    char* TOC;
} MWExceptionInfo;

typedef struct ActionIterator {
    MWExceptionInfo info;
    char* current_SP;
    char* current_FP;
    long current_R31;
} ActionIterator;

typedef struct CatchInfo {
    void* location;
    void* typeinfo;
    void* dtor;
    void* sublocation;
    long pointercopy;
    void* stacktop;
} CatchInfo;

typedef struct ThrowContext {
    struct {
        double d;
        float ps[2];
    } FPR[32];
    unsigned long GPR[32];
    unsigned long CR;
    char* SP;
    char* FP;
    char* targetSP;
    char* throwSP;
    char* throwtype;
    void* location;
    void* dtor;
    CatchInfo* catchinfo;
} ThrowContext;

typedef struct ex_destroylocal {
    exaction_type type;
    unsigned char unused;
    short local;
    void* dtor;
} ex_destroylocal;

typedef struct ex_destroylocalcond {
    exaction_type type;
    unsigned char flags;
    short cond;
    short local;
    short pad;
    void* dtor;
} ex_destroylocalcond;

typedef struct ex_destroylocalpointer {
    exaction_type type;
    unsigned char flags;
    short pointer;
    void* dtor;
} ex_destroylocalpointer;

typedef struct ex_destroylocalarray {
    exaction_type type;
    unsigned char unused;
    short localarray;
    unsigned short elements;
    unsigned short element_size;
    void* dtor;
} ex_destroylocalarray;

typedef struct ex_destroymember {
    exaction_type type;
    unsigned char flags;
    short objectptr;
    long offset;
    void* dtor;
} ex_destroymember;

typedef struct ex_destroymembercond {
    exaction_type type;
    unsigned char flags;
    short cond;
    short objectptr;
    short pad;
    long offset;
    void* dtor;
} ex_destroymembercond;

typedef struct ex_destroymemberarray {
    exaction_type type;
    unsigned char flags;
    short objectptr;
    long offset;
    long elements;
    long element_size;
    void* dtor;
} ex_destroymemberarray;

typedef struct ex_deletepointer {
    exaction_type type;
    unsigned char flags;
    short pointerobject;
    void* deletefunc;
} ex_deletepointer;

typedef struct ex_deletepointercond {
    exaction_type type;
    unsigned char flags;
    short cond;
    short pointerobject;
    short pad;
    void* deletefunc;
} ex_deletepointercond;

typedef struct ex_catchblock {
    exaction_type type;
    unsigned char unused;
    unsigned short cinfo_ref;
    unsigned long catch_pc;
    void* catch_type;
} ex_catchblock;

typedef struct ex_catchblock_32 {
    exaction_type type;
    unsigned char unused;
    unsigned short pad;
    void* catch_type;
    unsigned long catch_pc;
    long cinfo_ref;
} ex_catchblock_32;

typedef struct ex_activecatchblock {
    exaction_type type;
    unsigned char unused;
    short cinfo_ref;
} ex_activecatchblock;

typedef struct ex_specification {
    exaction_type type;
    unsigned char unused;
    unsigned short specs;
    long pcoffset;
    long cinfo_ref;
    char* spec[1];
} ex_specification;

typedef struct ex_branch {
    exaction_type type;
    unsigned char unused;
    unsigned short target;
} ex_branch;

static ProcessInfo fragmentinfo[MAX_FRAGMENTS];

extern "C" {
void __throw(char* throwtype, void* location, void* dtor);
void __end__catch(CatchInfo* catchinfo);
void __unexpected(CatchInfo* catchinfo);
}

/* Registers a code fragment's exception table index and TOC, returning its slot ID or -1 if full. */
// 0x802D2400
int __register_fragment(struct __eti_init_info* info, char* TOC) {
    ProcessInfo* f;
    int i;

    for (i = 0, f = fragmentinfo; i < MAX_FRAGMENTS; i++, f++) {
        if (f->active == 0) {
            f->exception_info = info;
            f->TOC = TOC;
            f->active = 1;
            return i;
        }
    }

    return -1;
}

/* Unregisters the fragment slot at fragmentId. */
// 0x802D244C
void __unregister_fragment(int fragmentId) {
    ProcessInfo* f;

    if (fragmentId >= 0 && fragmentId < MAX_FRAGMENTS) {
        f = &fragmentinfo[fragmentId];
        f->exception_info = 0;
        f->TOC = 0;
        f->active = 0;
    }
}

/* Finds the registered fragment covering returnaddr and fills *frag. */
// 0x802D2474
static int ExPPC_FindExceptionFragment(char* returnaddr, FragmentInfo* frag) {
    ProcessInfo* f;
    int i;
    __eti_init_info* eti;

    for (i = 0, f = fragmentinfo; i < MAX_FRAGMENTS; i++, f++) {
        if (f->active != 0) {
            eti = f->exception_info;
            while (1) {
                if (eti->code_size == 0) {
                    break;
                }
                if (returnaddr >= (char*)eti->code_start && returnaddr < (char*)eti->code_start + eti->code_size) {
                    frag->exception_table_start = (ExceptionTableIndex*)eti->eti_start;
                    frag->exception_table_end = (ExceptionTableIndex*)eti->eti_end;
                    frag->code_start = 0;
                    frag->reserved1 = 0;
                    frag->data_start = 0;
                    frag->reserved2 = 0;
                    frag->TOC = f->TOC;
                    frag->active = f->active;
                    return 1;
                }
                eti++;
            }
        }
    }

    return 0;
}

/* Looks up the exception table record and matching PC action for returnaddr. */
// 0x802D250C
static void ExPPC_FindExceptionRecord(char* returnaddr, MWExceptionInfo* info) {
    FragmentInfo frag;
    ExceptionTableIndex* etibase;
    ExceptionTableIndex* eti;
    unsigned long functionoffset;
    long left, right, mid;

    info->current_function = 0;
    info->action_pointer = 0;

    if (!ExPPC_FindExceptionFragment(returnaddr, &frag)) {
        return;
    }

    info->code_section = frag.code_start;
    info->data_section = frag.data_start;
    info->TOC = frag.TOC;

    etibase = frag.exception_table_start;
    left = 0;
    right = frag.exception_table_end - etibase;
    functionoffset = returnaddr - frag.code_start;

    for (;;) {
        if (left > right) {
            break;
        }
        mid = (left + right) / 2;
        eti = &etibase[mid];
        if (functionoffset < eti->functionoffset) {
            right = mid - 1;
        } else if (functionoffset > eti->functionoffset + ETI_GetFunctionSize(eti->eti_field)) {
            left = mid + 1;
        } else {
            info->exception_record = frag.code_start + eti->functionoffset;
            if (ETI_GetDirectStore(eti->eti_field)) {
                info->current_function = (ExceptionTableSmall*)&eti->exceptionoffset;
            } else {
                info->current_function = (ExceptionTableSmall*)(frag.data_start + eti->exceptionoffset);
            }
            functionoffset -= eti->functionoffset;

            if (ET_GetLargeFrame(info->current_function->et_field)) {
                ExceptionRangeLarge* erl = (ExceptionRangeLarge*)((char*)info->current_function + 4);
                while (erl->start != 0) {
                    if (erl->start <= functionoffset && erl->start + (erl->size << 2) >= functionoffset) {
                        info->action_pointer = (char*)info->current_function + erl->action;
                        return;
                    }
                    erl++;
                }
            } else {
                ExceptionRangeSmall* ers = (ExceptionRangeSmall*)((char*)info->current_function + 2);
                while (ers->start != 0) {
                    if (ers->start <= functionoffset && ers->end >= functionoffset) {
                        info->action_pointer = (char*)info->current_function + ers->action;
                        return;
                    }
                    ers++;
                }
            }
            return;
        }
    }
}

/* Advances the action iterator to the next exception action, popping inline frames when an action list ends. */
// 0x802D26BC
static exaction_type ExPPC_NextAction(ActionIterator* iter) {
    exaction_type action;

    for (;;) {
        if (iter->info.action_pointer == 0 || (*(exaction_type*)iter->info.action_pointer & EX_ACTION_END)) {
            char* SP = *(char**)iter->current_SP;
            unsigned short et_field = iter->info.current_function->et_field;
            if (ET_GetSavedGPRs(et_field)) {
                iter->current_R31 = *(long*)(SP - (ET_GetSavedFPRs(et_field) * 8) - 4);
            }
            ExPPC_FindExceptionRecord(*(char**)(SP + 4), &iter->info);
            if (iter->info.current_function == 0) {
                std::terminate();
            }
            iter->current_SP = SP;
            if (ET_GetHasFramePointer(iter->info.current_function->et_field)) {
                iter->current_FP = (char*)iter->current_R31;
            } else {
                iter->current_FP = SP;
            }
            if (iter->info.action_pointer == 0) {
                continue;
            }
            break;
        }

        action = *(exaction_type*)iter->info.action_pointer & EX_ACTION_MASK;
        switch (action) {
        case EXACTION_DESTROYLOCAL:
            iter->info.action_pointer += sizeof(ex_destroylocal);
            break;
        case EXACTION_DESTROYLOCALCOND:
            iter->info.action_pointer += sizeof(ex_destroylocalcond);
            break;
        case EXACTION_DESTROYLOCALPOINTER:
            iter->info.action_pointer += sizeof(ex_destroylocalpointer);
            break;
        case EXACTION_DESTROYLOCALARRAY:
            iter->info.action_pointer += sizeof(ex_destroylocalarray);
            break;
        case EXACTION_DESTROYBASE:
            iter->info.action_pointer += sizeof(ex_destroymember);
            break;
        case EXACTION_DESTROYMEMBER:
            iter->info.action_pointer += sizeof(ex_destroymember);
            break;
        case EXACTION_DESTROYMEMBERCOND:
            iter->info.action_pointer += sizeof(ex_destroymembercond);
            break;
        case EXACTION_DESTROYMEMBERARRAY:
            iter->info.action_pointer += sizeof(ex_destroymemberarray);
            break;
        case EXACTION_DELETEPOINTER:
            iter->info.action_pointer += sizeof(ex_deletepointer);
            break;
        case EXACTION_DELETEPOINTERCOND:
            iter->info.action_pointer += sizeof(ex_deletepointercond);
            break;
        case EXACTION_CATCHBLOCK:
            iter->info.action_pointer += sizeof(ex_catchblock);
            break;
        case EXACTION_CATCHBLOCK_32:
            iter->info.action_pointer += sizeof(ex_catchblock_32);
            break;
        case EXACTION_ACTIVECATCHBLOCK:
            iter->info.action_pointer += sizeof(ex_activecatchblock);
            break;
        case EXACTION_BRANCH:
            iter->info.action_pointer += sizeof(ex_branch);
            break;
        case EXACTION_SPECIFICATION:
            iter->info.action_pointer += sizeof(ex_specification) - 4 + (((ex_specification*)iter->info.action_pointer)->specs * 4);
            break;
        default:
            std::terminate();
        }
        break;
    }

    action = *(exaction_type*)iter->info.action_pointer & EX_ACTION_MASK;
    if (action == EXACTION_BRANCH) {
        iter->info.action_pointer = (char*)iter->info.current_function + ((ex_branch*)iter->info.action_pointer)->target;
        action = *(exaction_type*)iter->info.action_pointer & EX_ACTION_MASK;
    }
    return action;
}

/* Pops one stack frame in context, restoring saved FPRs/PS and GPRs from the frame's save area. */
// 0x802D286C
static char* ExPPC_PopStackFrame(ThrowContext* context, MWExceptionInfo* info) {
    char* SP = context->SP;
    char* callerSP = *(char**)SP;
    unsigned short et_field = info->current_function->et_field;
    int saved_fprs = ET_GetSavedFPRs(et_field);
    int saved_gprs = ET_GetSavedGPRs(et_field);
    int has_vec = ET_GetHasElfVector(et_field);
    char* saveptr;
    int i, j;

    if (has_vec) {
        saveptr = callerSP - (saved_fprs * 16);
    } else {
        saveptr = callerSP - (saved_fprs * 8);
    }

    if (has_vec) {
        int start = 32 - saved_fprs;
        for (i = start, j = 0; i < 32; i++, j++) {
            context->FPR[i].d = *(double*)(saveptr + j * 16);
            context->FPR[i].ps[0] = *(float*)(saveptr + j * 16 + 8);
            context->FPR[i].ps[1] = *(float*)(saveptr + j * 16 + 12);
        }
    } else {
        int start = 32 - saved_fprs;
        for (i = start, j = 0; i < 32; i++, j++) {
            context->FPR[i].d = *(double*)(saveptr + j * 8);
        }
    }

    saveptr -= saved_gprs * 4;
    {
        int start = 32 - saved_gprs;
        for (i = start, j = 0; i < 32; i++, j++) {
            context->GPR[i] = *(unsigned long*)(saveptr + j * 4);
        }
    }

    context->SP = callerSP;
    return *(char**)(callerSP + 4);
}

/* Runs destructors and cleans up stack frames from context->SP down to the terminator action. */
// 0x802D2DC0
static void ExPPC_UnwindStack(ThrowContext* context, MWExceptionInfo* info, void* terminator) {
    exaction_type action;
    char* returnaddr;

    for (;;) {
        if (info->action_pointer == 0) {
            returnaddr = ExPPC_PopStackFrame(context, info);
            ExPPC_FindExceptionRecord(returnaddr, info);
            if (info->current_function == 0) {
                std::terminate();
            }
            context->FP = ET_GetHasFramePointer(info->current_function->et_field) ? (char*)context->GPR[31] : context->SP;
            continue;
        }

        action = *(exaction_type*)info->action_pointer;
        switch (action & EX_ACTION_MASK) {
        case EXACTION_BRANCH:
            info->action_pointer = (char*)info->current_function + ((ex_branch*)info->action_pointer)->target;
            break;
        case EXACTION_DESTROYLOCAL:
            {
                ex_destroylocal* p = (ex_destroylocal*)info->action_pointer;
                DTORCALL_COMPLETE(p->dtor, context->FP + p->local);
                info->action_pointer += sizeof(ex_destroylocal);
            }
            break;
        case EXACTION_DESTROYLOCALCOND:
            {
                ex_destroylocalcond* p = (ex_destroylocalcond*)info->action_pointer;
                char cond = (p->flags >> 7) ? (char)context->GPR[p->cond] : *(char*)(context->FP + p->cond);
                if (cond) {
                    DTORCALL_COMPLETE(p->dtor, context->FP + p->local);
                }
                info->action_pointer += sizeof(ex_destroylocalcond);
            }
            break;
        case EXACTION_DESTROYLOCALPOINTER:
            {
                ex_destroylocalpointer* p = (ex_destroylocalpointer*)info->action_pointer;
                void* ptr = (p->flags >> 7) ? (void*)context->GPR[p->pointer] : *(void**)(context->FP + p->pointer);
                DTORCALL_COMPLETE(p->dtor, ptr);
                info->action_pointer += sizeof(ex_destroylocalpointer);
            }
            break;
        case EXACTION_DESTROYLOCALARRAY:
            {
                ex_destroylocalarray* p = (ex_destroylocalarray*)info->action_pointer;
                char* ptr = context->FP + p->localarray + p->elements * p->element_size;
                int i;
                for (i = p->elements; i > 0; i--) {
                    ptr -= p->element_size;
                    DTORCALL_COMPLETE(p->dtor, ptr);
                }
                info->action_pointer += sizeof(ex_destroylocalarray);
            }
            break;
        case EXACTION_DESTROYBASE:
            {
                ex_destroymember* p = (ex_destroymember*)info->action_pointer;
                char* ptr = (p->flags >> 7) ? (char*)context->GPR[p->objectptr] : *(char**)(context->FP + p->objectptr);
                (((void (*)(void*, CTORARG_TYPE))p->dtor)(ptr + p->offset, CTORARG_PARTIAL));
                info->action_pointer += sizeof(ex_destroymember);
            }
            break;
        case EXACTION_DESTROYMEMBER:
            {
                ex_destroymember* p = (ex_destroymember*)info->action_pointer;
                char* ptr = (p->flags >> 7) ? (char*)context->GPR[p->objectptr] : *(char**)(context->FP + p->objectptr);
                DTORCALL_COMPLETE(p->dtor, ptr + p->offset);
                info->action_pointer += sizeof(ex_destroymember);
            }
            break;
        case EXACTION_DESTROYMEMBERCOND:
            {
                ex_destroymembercond* p = (ex_destroymembercond*)info->action_pointer;
                char* ptr = ((p->flags >> 6) & 1) ? (char*)context->GPR[p->objectptr] : *(char**)(context->FP + p->objectptr);
                short cond = (p->flags >> 7) ? (short)context->GPR[p->cond] : *(short*)(context->FP + p->cond);
                if (cond) {
                    (((void (*)(void*, CTORARG_TYPE))p->dtor)(ptr + p->offset, CTORARG_PARTIAL));
                }
                info->action_pointer += sizeof(ex_destroymembercond);
            }
            break;
        case EXACTION_DESTROYMEMBERARRAY:
            {
                ex_destroymemberarray* p = (ex_destroymemberarray*)info->action_pointer;
                char* ptr = ((p->flags >> 7) ? (char*)context->GPR[p->objectptr] : *(char**)(context->FP + p->objectptr)) + p->offset + p->elements * p->element_size;
                long i;
                for (i = p->elements; i > 0; i--) {
                    ptr -= p->element_size;
                    DTORCALL_COMPLETE(p->dtor, ptr);
                }
                info->action_pointer += sizeof(ex_destroymemberarray);
            }
            break;
        case EXACTION_DELETEPOINTER:
            {
                ex_deletepointer* p = (ex_deletepointer*)info->action_pointer;
                char* ptr = (p->flags >> 7) ? (char*)context->GPR[p->pointerobject] : *(char**)(context->FP + p->pointerobject);
                ((void (*)(void*))p->deletefunc)(ptr);
                info->action_pointer += sizeof(ex_deletepointer);
            }
            break;
        case EXACTION_DELETEPOINTERCOND:
            {
                ex_deletepointercond* p = (ex_deletepointercond*)info->action_pointer;
                char* ptr = ((p->flags >> 6) & 1) ? (char*)context->GPR[p->pointerobject] : *(char**)(context->FP + p->pointerobject);
                char cond = (p->flags >> 7) ? (char)context->GPR[p->cond] : *(char*)(context->FP + p->cond);
                if (cond) {
                    ((void (*)(void*))p->deletefunc)(ptr);
                }
                info->action_pointer += sizeof(ex_deletepointercond);
            }
            break;
        case EXACTION_CATCHBLOCK:
            if (terminator == info->action_pointer) {
                return;
            }
            info->action_pointer += sizeof(ex_catchblock);
            break;
        case EXACTION_CATCHBLOCK_32:
            if (terminator == info->action_pointer) {
                return;
            }
            info->action_pointer += sizeof(ex_catchblock_32);
            break;
        case EXACTION_ACTIVECATCHBLOCK:
            {
                ex_activecatchblock* p = (ex_activecatchblock*)info->action_pointer;
                CatchInfo* cinfo = (CatchInfo*)(context->FP + p->cinfo_ref);
                if (cinfo->dtor != 0) {
                    if (context->location == cinfo->location) {
                        context->dtor = cinfo->dtor;
                    } else {
                        DTORCALL_COMPLETE(cinfo->dtor, cinfo->location);
                    }
                }
                info->action_pointer += sizeof(ex_activecatchblock);
            }
            break;
        case EXACTION_SPECIFICATION:
            if (terminator == info->action_pointer) {
                return;
            }
            info->action_pointer += sizeof(ex_specification) - 4 + (((ex_specification*)info->action_pointer)->specs * 4);
            break;
        default:
            std::terminate();
        }
        if (action & EX_ACTION_END) {
            info->action_pointer = 0;
        }
    }
}

static inline bool ExPPC_IsInSpecification(const char* extype, ex_specification* spec) {
    long offset;
    int i;

    for (i = 0; i < spec->specs; i++) {
        if (__throw_catch_compare(extype, spec->spec[i], &offset)) {
            return true;
        }
    }
    return false;
}

/* Handles an exception specification violation by calling std::unexpected and rethrowing if permitted. */
// 0x802D32CC
void __unexpected(CatchInfo* catchinfo) {
    ex_specification* unexp = (ex_specification*)catchinfo->stacktop;

    try {
        std::unexpected();
    } catch (...) {
        if (ExPPC_IsInSpecification((const char*)catchinfo->typeinfo, unexp)) {
            throw;
        }
        if (ExPPC_IsInSpecification("!bad_exception!!", unexp)) {
            throw std::bad_exception();
        }
        if (ExPPC_IsInSpecification("!std::bad_exception!!", unexp)) {
            throw std::bad_exception();
        }
    }
    std::terminate();
}

/* Restores callee-saved registers from context and jumps to the catch/unexpected handler PC with TOC in r2. */
// 0x802D3484
static asm void ExPPC_LongJump(ThrowContext* context, void* TOC, void* pc) {
    nofralloc
    mr r8, r5
    mr r2, r4
    lwz r0, ThrowContext.CR(r3)
    mtcrf 0xff, r0
    lmw r13, ThrowContext.GPR[13](r3)

    addi r7, r3, 0xE8
    psq_lx f14, 0, r7, 0, 0
    lfd f14, 0xE0(r3)
    addi r7, r3, 0xF8
    psq_lx f15, 0, r7, 0, 0
    lfd f15, 0xF0(r3)
    addi r7, r3, 0x108
    psq_lx f16, 0, r7, 0, 0
    lfd f16, 0x100(r3)
    addi r7, r3, 0x118
    psq_lx f17, 0, r7, 0, 0
    lfd f17, 0x110(r3)
    addi r7, r3, 0x128
    psq_lx f18, 0, r7, 0, 0
    lfd f18, 0x120(r3)
    addi r7, r3, 0x138
    psq_lx f19, 0, r7, 0, 0
    lfd f19, 0x130(r3)
    addi r7, r3, 0x148
    psq_lx f20, 0, r7, 0, 0
    lfd f20, 0x140(r3)
    addi r7, r3, 0x158
    psq_lx f21, 0, r7, 0, 0
    lfd f21, 0x150(r3)
    addi r7, r3, 0x168
    psq_lx f22, 0, r7, 0, 0
    lfd f22, 0x160(r3)
    addi r7, r3, 0x178
    psq_lx f23, 0, r7, 0, 0
    lfd f23, 0x170(r3)
    addi r7, r3, 0x188
    psq_lx f24, 0, r7, 0, 0
    lfd f24, 0x180(r3)
    addi r7, r3, 0x198
    psq_lx f25, 0, r7, 0, 0
    lfd f25, 0x190(r3)
    addi r7, r3, 0x1A8
    psq_lx f26, 0, r7, 0, 0
    lfd f26, 0x1A0(r3)
    addi r7, r3, 0x1B8
    psq_lx f27, 0, r7, 0, 0
    lfd f27, 0x1B0(r3)
    addi r7, r3, 0x1C8
    psq_lx f28, 0, r7, 0, 0
    lfd f28, 0x1C0(r3)
    addi r7, r3, 0x1D8
    psq_lx f29, 0, r7, 0, 0
    lfd f29, 0x1D0(r3)
    addi r7, r3, 0x1E8
    psq_lx f30, 0, r7, 0, 0
    lfd f30, 0x1E0(r3)
    addi r7, r3, 0x1F8
    psq_lx f31, 0, r7, 0, 0
    lfd f31, 0x1F0(r3)

    mtlr r8
    lwz r1, ThrowContext.targetSP(r3)
    lwz r3, ThrowContext.SP(r3)
    lwz r3, 0(r3)
    stw r3, 0(r1)
    blr
}

/* Dispatches a thrown C++ exception: handles rethrows, finds a matching catch block or specification,
 * unwinds the stack, and longjumps to the handler. */
// 0x802D3588
static void ExPPC_ThrowHandler(ThrowContext* context) {
    ActionIterator iter;
    MWExceptionInfo info;
    long offset;
    exaction_type action;
    CatchInfo* catchinfo;

    ExPPC_FindExceptionRecord(context->throwSP, &info);
    if (info.current_function == 0) {
        std::terminate();
    }
    context->FP = ET_GetHasFramePointer(info.current_function->et_field) ? (char*)context->GPR[31] : context->SP;

    if (context->throwtype == 0) {
        iter.info = info;
        iter.current_SP = context->SP;
        iter.current_FP = context->FP;
        iter.current_R31 = context->GPR[31];
        for (action = iter.info.action_pointer ? (*(exaction_type*)iter.info.action_pointer & EX_ACTION_MASK) : 0;;
             action = ExPPC_NextAction(&iter)) {
            switch (action) {
            case EXACTION_ENDOFLIST:
            case EXACTION_DESTROYLOCAL:
            case EXACTION_DESTROYLOCALCOND:
            case EXACTION_DESTROYLOCALPOINTER:
            case EXACTION_DESTROYLOCALARRAY:
            case EXACTION_DESTROYBASE:
            case EXACTION_DESTROYMEMBER:
            case EXACTION_DESTROYMEMBERCOND:
            case EXACTION_DESTROYMEMBERARRAY:
            case EXACTION_DELETEPOINTER:
            case EXACTION_DELETEPOINTERCOND:
            case EXACTION_CATCHBLOCK:
            case EXACTION_SPECIFICATION:
            case EXACTION_CATCHBLOCK_32:
                continue;
            case EXACTION_ACTIVECATCHBLOCK:
                break;
            default:
                std::terminate();
                continue;
            }
            break;
        }
        {
            ex_activecatchblock* acb = (ex_activecatchblock*)iter.info.action_pointer;
            catchinfo = (CatchInfo*)(iter.current_FP + acb->cinfo_ref);
            context->throwtype = (char*)catchinfo->typeinfo;
            context->location = catchinfo->location;
            context->dtor = 0;
            context->catchinfo = catchinfo;
        }
    } else {
        context->catchinfo = 0;
    }

    iter.info = info;
    iter.current_SP = context->SP;
    iter.current_FP = context->FP;
    iter.current_R31 = context->GPR[31];

    for (action = iter.info.action_pointer ? (*(exaction_type*)iter.info.action_pointer & EX_ACTION_MASK) : 0;;
         action = ExPPC_NextAction(&iter)) {
        switch (action) {
        case EXACTION_CATCHBLOCK_32:
            if (__throw_catch_compare(context->throwtype, (const char*)((ex_catchblock_32*)iter.info.action_pointer)->catch_type, &offset)) {
                break;
            }
            continue;
        case EXACTION_CATCHBLOCK:
            if (__throw_catch_compare(context->throwtype, (const char*)((ex_catchblock*)iter.info.action_pointer)->catch_type, &offset)) {
                break;
            }
            continue;
        case EXACTION_SPECIFICATION:
            if (!ExPPC_IsInSpecification(context->throwtype, (ex_specification*)iter.info.action_pointer)) {
                ex_specification* sp = (ex_specification*)iter.info.action_pointer;
                ExPPC_UnwindStack(context, &info, sp);
                catchinfo = (CatchInfo*)(context->FP + sp->cinfo_ref);
                catchinfo->location = context->location;
                catchinfo->typeinfo = context->throwtype;
                catchinfo->dtor = context->dtor;
                catchinfo->stacktop = sp;
                ExPPC_LongJump(context, info.TOC, info.exception_record + sp->pcoffset);
                break;
            }
            continue;
        case EXACTION_ENDOFLIST:
        case EXACTION_DESTROYLOCAL:
        case EXACTION_DESTROYLOCALCOND:
        case EXACTION_DESTROYLOCALPOINTER:
        case EXACTION_DESTROYLOCALARRAY:
        case EXACTION_DESTROYBASE:
        case EXACTION_DESTROYMEMBER:
        case EXACTION_DESTROYMEMBERCOND:
        case EXACTION_DESTROYMEMBERARRAY:
        case EXACTION_DELETEPOINTER:
        case EXACTION_DELETEPOINTERCOND:
        case EXACTION_ACTIVECATCHBLOCK:
            continue;
        default:
            std::terminate();
            break;
        }
        break;
    }

    if (action == EXACTION_CATCHBLOCK_32) {
        ex_catchblock_32* cb = (ex_catchblock_32*)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, cb);
        catchinfo = (CatchInfo*)(context->FP + cb->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(long*)context->location + offset;
        } else {
            catchinfo->sublocation = (char*)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.exception_record + cb->catch_pc);
    } else if (action == EXACTION_CATCHBLOCK) {
        ex_catchblock* cb = (ex_catchblock*)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, cb);
        catchinfo = (CatchInfo*)(context->FP + cb->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(long*)context->location + offset;
        } else {
            catchinfo->sublocation = (char*)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.exception_record + cb->catch_pc);
    }
}

/* Throws a C++ exception by capturing the machine context on the stack and entering ExPPC_ThrowHandler. */
// 0x802D3990
asm void __throw(char* throwtype, void* location, void* dtor) {
    nofralloc
    stwu r1, -0x2C0(r1)
    mflr r0
    stw r0, 0x2C4(r1)
    stw r3, 0x8(r1)
    stw r4, 0xC(r1)
    stw r5, 0x10(r1)
    stmw r13, 0x24C(r1)

    stfd f14, 0xF8(r1)
    addi r3, r1, 0x100
    psq_stx f14, 0, r3, 0, 0
    stfd f15, 0x108(r1)
    addi r3, r1, 0x110
    psq_stx f15, 0, r3, 0, 0
    stfd f16, 0x118(r1)
    addi r3, r1, 0x120
    psq_stx f16, 0, r3, 0, 0
    stfd f17, 0x128(r1)
    addi r3, r1, 0x130
    psq_stx f17, 0, r3, 0, 0
    stfd f18, 0x138(r1)
    addi r3, r1, 0x140
    psq_stx f18, 0, r3, 0, 0
    stfd f19, 0x148(r1)
    addi r3, r1, 0x150
    psq_stx f19, 0, r3, 0, 0
    stfd f20, 0x158(r1)
    addi r3, r1, 0x160
    psq_stx f20, 0, r3, 0, 0
    stfd f21, 0x168(r1)
    addi r3, r1, 0x170
    psq_stx f21, 0, r3, 0, 0
    stfd f22, 0x178(r1)
    addi r3, r1, 0x180
    psq_stx f22, 0, r3, 0, 0
    stfd f23, 0x188(r1)
    addi r3, r1, 0x190
    psq_stx f23, 0, r3, 0, 0
    stfd f24, 0x198(r1)
    addi r3, r1, 0x1A0
    psq_stx f24, 0, r3, 0, 0
    stfd f25, 0x1A8(r1)
    addi r3, r1, 0x1B0
    psq_stx f25, 0, r3, 0, 0
    stfd f26, 0x1B8(r1)
    addi r3, r1, 0x1C0
    psq_stx f26, 0, r3, 0, 0
    stfd f27, 0x1C8(r1)
    addi r3, r1, 0x1D0
    psq_stx f27, 0, r3, 0, 0
    stfd f28, 0x1D8(r1)
    addi r3, r1, 0x1E0
    psq_stx f28, 0, r3, 0, 0
    stfd f29, 0x1E8(r1)
    addi r3, r1, 0x1F0
    psq_stx f29, 0, r3, 0, 0
    stfd f30, 0x1F8(r1)
    addi r3, r1, 0x200
    psq_stx f30, 0, r3, 0, 0
    stfd f31, 0x208(r1)
    addi r3, r1, 0x210
    psq_stx f31, 0, r3, 0, 0

    mfcr r3
    stw r3, 0x298(r1)
    lwz r3, 0x0(r1)
    lwz r4, 0x4(r3)
    stw r3, 0x29C(r1)
    stw r3, 0x2A4(r1)
    stw r4, 0x2A8(r1)
    lwz r3, 0x8(r1)
    stw r3, 0x2AC(r1)
    lwz r3, 0xC(r1)
    stw r3, 0x2B0(r1)
    lwz r3, 0x10(r1)
    stw r3, 0x2B4(r1)
    addi r3, r1, 0x18
    bl ExPPC_ThrowHandler
    nop
    lwz r0, 0x2C4(r1)
    mtlr r0
    addi r1, r1, 0x2C0
    blr
}

/* Destroys the active caught exception object at the end of a catch block. */
// 0x802D3AD4
void __end__catch(CatchInfo* catchinfo) {
    if (catchinfo->location != 0 && catchinfo->dtor != 0) {
        DTORCALL_COMPLETE(catchinfo->dtor, catchinfo->location);
    }
}
