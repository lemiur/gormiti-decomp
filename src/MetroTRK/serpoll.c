// Reference: SHSM src/MetroTRK/Portable/serpoll.c

#include "TRK/msgbuf.h"
#include "TRK/nubevent.h"
#include "TRK/serpoll.h"
#include "TRK/uart.h"

/* Input-pending pointer. The UART layer fills it in during nub start-up, when the nub passes its address. */
void* gTRKInputPendingPtr;

/* Reads one packet from the UART into a new message buffer. Returns the buffer ID, or -1 when no packet is
 * waiting or the packet cannot be read; the buffer is released in that case. */
// 0x802B23B4
MessageBufferID TRKTestForPacket(void) {
    u8 payloadBuf[0x880];
    u8 packetBuf[0x40];
    int bufID;
    TRKBuffer* msg;
    MessageBufferID result;

    if (TRKPollUART() <= 0) {
        return -1;
    }

    result = TRK_GetFreeBuffer(&bufID, &msg);
    TRK_SetBufferPosition(msg, 0);
    if (TRKReadUARTN(packetBuf, 0x40) == kUARTNoError) {
        int readSize;

        TRKAppendBuffer_ui8(msg, packetBuf, 0x40);
        readSize = ((u32*)packetBuf)[0] - 0x40;
        result = bufID;
        if (readSize > 0) {
            if (TRKReadUARTN(payloadBuf, readSize) == kUARTNoError) {
                TRKAppendBuffer_ui8(msg, payloadBuf, ((u32*)packetBuf)[0]);
            } else {
                TRK_ReleaseBuffer(result);
                result = -1;
            }
        }
    } else {
        /* Original bug: this releases the status TRK_GetFreeBuffer returned, not bufID. */
        TRK_ReleaseBuffer(result);
        result = -1;
    }
    return result;
}

/* Polls for a packet and, when one arrived, queues it as a request event. */
// 0x802B2480
void TRKGetInput(void) {
    MessageBufferID id = TRKTestForPacket();

    if (id != -1) {
        TRKProcessInput(id);
    }
}

/* Queues a request event for the message buffer that holds an incoming packet. */
// 0x802B24AC
void TRKProcessInput(int bufferIdx) {
    TRKEvent event;

    TRKConstructEvent(&event, NUBEVENT_Request);
    event.msgBufID = bufferIdx;
    TRKPostEvent(&event);
}

/* Brings the serial handler up. This build keeps no state for it. */
// 0x802B24EC
DSError TRKInitializeSerialHandler(void) {
    return DS_NoError;
}

/* Shuts the serial handler down. This build keeps no state for it. */
// 0x802B24F4
DSError TRKTerminateSerialHandler(void) {
    return DS_NoError;
}
