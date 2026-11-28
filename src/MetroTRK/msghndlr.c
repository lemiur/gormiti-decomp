// Reference: SHSM src/MetroTRK/Portable/msghndlr.c

#include <revolution/os/OSError.h>
#include "TRK/dolphin_trk.h"
#include "TRK/dsmsg.h"
#include "TRK/mem_TRK.h"
#include "TRK/msg.h"
#include "TRK/msghndlr.h"
#include "TRK/msgbuf.h"
#include "TRK/nubevent.h"
#include "TRK/target_options.h"
#include "TRK/targimpl.h"
#include "TRK/uart.h"

/* Size of the head every reply starts with. */
#define TRK_REPLY_HEAD_SIZE 0x40

static BOOL IsTRKConnected;
static u32 g_CurrentSequence;

/* Reports whether a debugger host has connected. */
// 0x802B3708
BOOL GetTRKConnected(void) {
    return IsTRKConnected;
}

/* Sends a bare reply carrying only a command byte and an error byte. The reply serial advances twice per
 * reply: the first value is skipped, the second is stamped into the reply. */
static DSError TRKStandardACK(TRKBuffer* buffer, MessageCommandID commandID, DSReplyError replyError) {
    CommandReply reply;

    TRK_memset(&reply, 0, sizeof(CommandReply));
    g_CurrentSequence++;
    reply.commandID = commandID;
    reply.length = TRK_REPLY_HEAD_SIZE;
    reply.replyError.b = replyError;
    reply.arg.serial = g_CurrentSequence++;
    TRK_WriteUARTN(&reply, sizeof(CommandReply));
    return DS_NoError;
}

/* Marks the nub connected and acknowledges the host. */
// 0x802B3710
DSError TRK_DoConnect(TRKBuffer* buffer) {
    IsTRKConnected = TRUE;
    return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NoError);
}

/* Marks the nub disconnected, acknowledges the host and posts a shutdown event. */
// 0x802B3780
DSError TRKDoDisconnect(TRKBuffer* buffer) {
    TRKEvent event;

    IsTRKConnected = FALSE;
    TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NoError);
    TRKConstructEvent(&event, NUBEVENT_Shutdown);
    TRKPostEvent(&event);
    return DS_NoError;
}

/* Acknowledges the host, then resets the system. */
// 0x802B3808
DSError TRKDoReset(TRKBuffer* buffer) {
    TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NoError);
    __TRKreset();
    return DS_NoError;
}

/* Acknowledges the host, then installs the exception vectors. */
// 0x802B3874
DSError TRKDoOverride(TRKBuffer* buffer) {
    TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NoError);
    __TRK_copy_vectors();
    return DS_NoError;
}

/* Reads target memory into a reply. */
// 0x802B38E0
DSError TRKDoReadMemory(TRKBuffer* buffer) {
    CommandRequest* request = (CommandRequest*)buffer->data;
    u8 buf[0x820] __attribute__((aligned(32)));
    size_t tempLength;
    int result;
    int replyErr;
    int options;
    size_t length;
    u32 start;

    result = DS_NoError;
    start = request->range.address;
    length = request->arg.byteCount;
    options = request->option;

    if (options & DSMSGMEMORY_Extended) {
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_UnsupportedOptionError);
    }

    if (result == DS_NoError) {
        tempLength = length;
        result = TRKTargetAccessMemory(buf, start, &tempLength, options & DSMSGMEMORY_Userview ? MEMACCESS_UserMemory : MEMACCESS_DebuggerMemory, TRUE);

        TRKResetBuffer(buffer, 0);

        if (result == DS_NoError) {
            CommandReply reply;
            TRK_memset(&reply, 0, sizeof(CommandReply));
            reply.replyError.b = result;
            reply.length = tempLength + TRK_REPLY_HEAD_SIZE;
            reply.commandID = DSMSG_ReplyACK;
            reply.arg.serial = g_CurrentSequence++;
            TRK_AppendBuffer(buffer, &reply, sizeof(CommandReply));

            if (options & DSMSGMEMORY_Space_data) {
                result = TRK_AppendBuffer(buffer, buf + (start & 0x1F), tempLength);
            } else {
                result = TRK_AppendBuffer(buffer, buf, tempLength);
            }
        }
    }

    if (result != DS_NoError) {
        switch (result) {
        case DS_CWDSException:
            replyErr = DSREPLY_CWDSException;
            break;
        case DS_InvalidMemory:
            replyErr = DSREPLY_InvalidMemoryRange;
            break;
        case DS_InvalidProcessID:
            replyErr = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyErr = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyErr = DSREPLY_OSError;
            break;
        default:
            replyErr = DSREPLY_CWDSError;
            break;
        }
        return TRKStandardACK(buffer, DSMSG_ReplyACK, replyErr);
    }

    return TRK_MessageSend(buffer);
}

/* Writes the request's data to target memory. */
// 0x802B3B14
DSError TRKDoWriteMemory(TRKBuffer* buffer) {
    CommandRequest* request = (CommandRequest*)buffer->data;
    u8 buf[0x820] __attribute__((aligned(32)));
    size_t tempLength;
    int result;
    int replyErr;
    int options;
    size_t length;
    u32 start;

    result = DS_NoError;
    start = request->range.address;
    length = request->arg.byteCount;
    options = request->option;

    if (options & DSMSGMEMORY_Extended) {
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_UnsupportedOptionError);
    }

    if (result == DS_NoError) {
        tempLength = length;

        TRK_SetBufferPosition(buffer, TRK_REPLY_HEAD_SIZE);
        TRK_ReadBuffer(buffer, buf, tempLength);
        result = TRKTargetAccessMemory(buf, start, &tempLength, options & DSMSGMEMORY_Userview ? MEMACCESS_UserMemory : MEMACCESS_DebuggerMemory, FALSE);

        TRKResetBuffer(buffer, 0);

        if (result == DS_NoError) {
            CommandReply reply;
            TRK_memset(&reply, 0, sizeof(CommandReply));
            reply.length = TRK_REPLY_HEAD_SIZE;
            reply.commandID = DSMSG_ReplyACK;
            reply.replyError.b = result;
            reply.arg.serial = g_CurrentSequence++;
            result = TRK_AppendBuffer(buffer, &reply, sizeof(CommandReply));
        }
    }

    if (result != DS_NoError) {
        switch (result) {
        case DS_CWDSException:
            replyErr = DSREPLY_CWDSException;
            break;
        case DS_InvalidMemory:
            replyErr = DSREPLY_InvalidMemoryRange;
            break;
        case DS_InvalidProcessID:
            replyErr = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyErr = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyErr = DSREPLY_OSError;
            break;
        default:
            replyErr = DSREPLY_CWDSError;
            break;
        }
        return TRKStandardACK(buffer, DSMSG_ReplyACK, replyErr);
    }

    return TRK_MessageSend(buffer);
}

/* Reads the register blocks (default, FP, extended 1, extended 2) into a reply. */
// 0x802B3D24
DSError TRKDoReadRegisters(TRKBuffer* buffer) {
    CommandRequest* request = (CommandRequest*)buffer->data;
    int error;
    u16 firstRegister;
    u16 lastRegister;
    size_t registersLength;
    CommandReply reply;

    firstRegister = request->arg.firstRegister;
    lastRegister = request->range.lastRegister;

    if (firstRegister > lastRegister) {
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_InvalidRegisterRange);
    }

    /* The original leaves the rest of the head uninitialised (stack contents). */
    reply.commandID = DSMSG_ReplyACK;
    reply.length = 0x468;
    reply.arg.serial = g_CurrentSequence++;

    TRKResetBuffer(buffer, 0);

    TRKAppendBuffer_ui8(buffer, (u8*)&reply, sizeof(CommandReply));

    error = TRKTargetAccessDefault(0, 36, buffer, &registersLength, TRUE);
    if (error == DS_NoError) {
        error = TRKTargetAccessFP(0, 33, buffer, &registersLength, TRUE);
    }
    if (error == DS_NoError) {
        error = TRKTargetAccessExtended1(0, 0x60, buffer, &registersLength, TRUE);
    }
    if (error == DS_NoError) {
        error = TRKTargetAccessExtended2(0, 31, buffer, &registersLength, TRUE);
    }

    if (error != DS_NoError) {
        int replyError;
        switch (error) {
        case DS_UnsupportedError:
            replyError = DSREPLY_UnsupportedOptionError;
            break;
        case DS_InvalidRegister:
            replyError = DSREPLY_InvalidRegisterRange;
            break;
        case DS_CWDSException:
            replyError = DSREPLY_CWDSException;
            break;
        case DS_InvalidProcessID:
            replyError = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyError = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyError = DSREPLY_OSError;
            break;
        default:
            replyError = DSREPLY_CWDSError;
        }

        return TRKStandardACK(buffer, DSMSG_ReplyACK, replyError);
    } else {
        return TRK_MessageSend(buffer);
    }
}

/* Writes one register block from the request's data. */
// 0x802B3F20
DSError TRKDoWriteRegisters(TRKBuffer* buffer) {
    CommandRequest* request = (CommandRequest*)buffer->data;
    int error;
    int replyError;
    u8 options;
    u16 firstRegister;
    u16 lastRegister;
    size_t registersLength;

    options = request->option;
    firstRegister = request->arg.firstRegister;
    lastRegister = request->range.lastRegister;

    TRK_SetBufferPosition(buffer, 0);

    if (firstRegister > lastRegister) {
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_InvalidRegisterRange);
    }

    TRK_SetBufferPosition(buffer, TRK_REPLY_HEAD_SIZE);

    switch (options) {
    case DSREG_Default:
        error = TRKTargetAccessDefault(firstRegister, lastRegister, buffer, &registersLength, FALSE);
        break;
    case DSREG_FP:
        error = TRKTargetAccessFP(firstRegister, lastRegister, buffer, &registersLength, FALSE);
        break;
    case DSREG_Extended1:
        error = TRKTargetAccessExtended1(firstRegister, lastRegister, buffer, &registersLength, FALSE);
        break;
    case DSREG_Extended2:
        error = TRKTargetAccessExtended2(firstRegister, lastRegister, buffer, &registersLength, FALSE);
        break;
    default:
        error = DS_UnsupportedError;
        break;
    }

    TRKResetBuffer(buffer, 0);

    if (error == DS_NoError) {
        CommandReply reply;
        TRK_memset(&reply, 0, sizeof(CommandReply));
        reply.length = TRK_REPLY_HEAD_SIZE;
        reply.commandID = DSMSG_ReplyACK;
        reply.replyError.b = error;
        reply.arg.serial = g_CurrentSequence++;
        error = TRK_AppendBuffer(buffer, &reply, sizeof(CommandReply));
    }

    if (error != DS_NoError) {
        switch (error) {
        case DS_UnsupportedError:
            replyError = DSREPLY_UnsupportedOptionError;
            break;
        case DS_InvalidRegister:
            replyError = DSREPLY_InvalidRegisterRange;
            break;
        case DS_MessageBufferReadError:
            replyError = DSREPLY_PacketSizeError;
            break;
        case DS_CWDSException:
            replyError = DSREPLY_CWDSException;
            break;
        case DS_InvalidProcessID:
            replyError = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyError = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyError = DSREPLY_OSError;
            break;
        default:
            replyError = DSREPLY_CWDSError;
        }

        return TRKStandardACK(buffer, DSMSG_ReplyACK, replyError);
    } else {
        return TRK_MessageSend(buffer);
    }
}

/* Resumes the stopped target. */
// 0x802B41C0
DSError TRKDoContinue(TRKBuffer* buffer) {
    if (!TRKTargetStopped()) {
        TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NotStopped);
        return DS_NoError;
    } else {
        TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NoError);
        return TRKTargetContinue();
    }
}

/* Single-steps the stopped target, by count or until it leaves a range. */
// 0x802B4284
DSError TRKDoStep(TRKBuffer* buffer) {
    CommandRequest* request = (CommandRequest*)buffer->data;
    DSError result;
    u8 options;
    u8 count;
    u32 rangeStart;
    u32 rangeEnd;
    u32 pc;

    TRK_SetBufferPosition(buffer, 0);

    options = request->option;
    rangeStart = request->range.rangeStart;
    rangeEnd = request->rangeEnd;

    switch (options) {
    case DSSTEP_IntoCount:
    case DSSTEP_OverCount:
        count = request->arg.stepCount;
        if (count >= 1) {
            break;
        }
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_ParameterError);
    case DSSTEP_IntoRange:
    case DSSTEP_OverRange:
        pc = TRKTargetGetPC();
        if (pc >= rangeStart && pc <= rangeEnd) {
            break;
        }
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_ParameterError);
    default:
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_UnsupportedOptionError);
    }

    if (!TRKTargetStopped()) {
        return TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NotStopped);
    } else {
        result = TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NoError);
        switch (options) {
        case DSSTEP_IntoCount:
        case DSSTEP_OverCount:
            result = TRKTargetSingleStep(count, (options == DSSTEP_OverCount));
            break;
        case DSSTEP_IntoRange:
        case DSSTEP_OverRange:
            result = TRKTargetStepOutOfRange(rangeStart, rangeEnd, (options == DSSTEP_OverRange));
            break;
        }

        return result;
    }
}

/* Stops the target and acknowledges with the matching error. */
// 0x802B4508
DSError TRKDoStop(TRKBuffer* buffer) {
    DSReplyError replyError;

    switch (TRKTargetStop()) {
    case DS_NoError:
        replyError = DSREPLY_NoError;
        break;
    case DS_InvalidProcessID:
        replyError = DSREPLY_InvalidProcessID;
        break;
    case DS_InvalidThreadID:
        replyError = DSREPLY_InvalidThreadID;
        break;
    case DS_OSError:
        replyError = DSREPLY_OSError;
        break;
    default:
        replyError = DSREPLY_Error;
        break;
    }

    TRKStandardACK(buffer, DSMSG_ReplyACK, replyError);

    return DS_NoError;
}

/* Handles an option request; option 1 switches serial IO on or off. */
// 0x802B45C0
DSError TRKDoSetOption(TRKBuffer* buffer) {
    CommandRequest* request = (CommandRequest*)buffer->data;
    u8 enable = request->arg.enable;

    if (request->option == 1) {
        OSReport("\nMetroTRK Option : SerialIO - ");
        if (enable) {
            OSReport("Enable\n");
        } else {
            OSReport("Disable\n");
        }
        SetUseSerialIO(enable);
    }

    TRKStandardACK(buffer, DSMSG_ReplyACK, DSREPLY_NoError);

    return DS_NoError;
}
