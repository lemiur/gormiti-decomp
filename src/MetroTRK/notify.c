// Reference: SHSM src/MetroTRK/Portable/notify.c

#include "TRK/notify.h"
#include "TRK/msgbuf.h"
#include "TRK/support.h"
#include "TRK/targimpl.h"

/* Tells the host the target stopped (cmd NotifyStopped) or took an exception (anything else). */
// 0x802B2038
DSError TRKDoNotifyStopped(MessageCommandID cmd) {
    MessageBufferID replyID;
    MessageBufferID bufferID;
    TRKBuffer* buffer;
    DSError result;

    result = TRK_GetFreeBuffer(&bufferID, &buffer);

    if (result == DS_NoError) {
        if (cmd == DSMSG_NotifyStopped) {
            TRKTargetAddStopInfo(buffer);
        } else {
            TRKTargetAddExceptionInfo(buffer);
        }

        result = TRK_RequestSend(buffer, &replyID);

        if (result == DS_NoError) {
            TRK_ReleaseBuffer(replyID);
        }

        TRK_ReleaseBuffer(bufferID);
    }

    return result;
}
