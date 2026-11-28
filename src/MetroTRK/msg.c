// Reference: SHSM src/MetroTRK/Portable/msg.c

#include "TRK/msg.h"
#include "TRK/support.h"
#include "TRK/trk_glue.h"
#include "TRK/uart.h"

/* Sequence number stamped into each outgoing message; 0 is skipped. */
static u16 gPacketSeq;

/* Stamps the message with the next sequence number and writes it to the UART. */
// 0x802B2E98
DSError TRK_MessageSend(TRKBuffer* msg) {
    UARTError err;

    if (gPacketSeq == 0) {
        gPacketSeq = 1;
    }
    ((CommandReply*)msg->data)->sequence = gPacketSeq++;

    err = TRK_WriteUARTN(msg->data, msg->length);
    if (err != kUARTNoError) {
        OSReport("MetroTRK - TRK_WriteUARTN returned %ld\n", err);
    }
    return DS_NoError;
}
