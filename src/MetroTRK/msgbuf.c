// Reference: SHSM src/MetroTRK/Portable/msgbuf.c

#include "TRK/mem_TRK.h"
#include "TRK/msgbuf.h"
#include "TRK/nubinit.h"
#include "TRK/trk_glue.h"

TRKBuffer gTRKMsgBufs[TRK_MSGBUF_COUNT];

/* Marks every message buffer free. */
// 0x802B2EFC
DSError TRK_InitializeMessageBuffers(void) {
    int i;
    for (i = 0; i < TRK_MSGBUF_COUNT; i++) {
        gTRKMsgBufs[i].inUse = FALSE;
    }

    return DS_NoError;
}

/* Claims the first free message buffer, returning its ID and address. */
// 0x802B2F1C
DSError TRK_GetFreeBuffer(MessageBufferID* msgID, TRKBuffer** outMsg) {
    DSError error = DS_NoMessageBufferAvailable;
    int i;
    TRKBuffer* buf;

    *outMsg = NULL;

    for (i = 0; i < TRK_MSGBUF_COUNT; i++) {
        buf = TRKGetBuffer(i);

        if (!buf->inUse) {
            TRKResetBuffer(buf, TRUE);
            buf->inUse = TRUE;
            error = DS_NoError;
            *outMsg = buf;
            *msgID = i;
            i = TRK_MSGBUF_COUNT;
        }
    }

    if (error == DS_NoMessageBufferAvailable) {
        OSReport("MetroTRK - ERROR : No buffer available\n");
    }

    return error;
}

/* Returns the buffer with the given ID, or NULL when the ID is out of range. */
// 0x802B2FB8
void* TRKGetBuffer(MessageBufferID id) {
    TRKBuffer* buf = NULL;
    if (id >= 0 && id < TRK_MSGBUF_COUNT) {
        buf = &gTRKMsgBufs[id];
    }

    return buf;
}

/* Frees the buffer with the given ID. */
// 0x802B2FDC
void TRK_ReleaseBuffer(MessageBufferID id) {
    TRKBuffer* msg;
    if (id != TRK_NO_BUFFER && id >= 0 && id < TRK_MSGBUF_COUNT) {
        msg = &gTRKMsgBufs[id];
        msg->inUse = FALSE;
    }
}

/* Empties the buffer. The packet bytes are cleared unless keepData is set. */
// 0x802B3004
void TRKResetBuffer(TRKBuffer* msg, BOOL keepData) {
    msg->length = 0;
    msg->position = 0;

    if (!keepData) {
        TRK_memset(msg->data, 0, TRK_MSGBUF_SIZE);
    }
}

/* Moves the write position to pos, growing the valid length to cover it. */
// 0x802B302C
DSError TRK_SetBufferPosition(TRKBuffer* msg, u32 pos) {
    DSError error = DS_NoError;

    if (pos > TRK_MSGBUF_SIZE) {
        error = DS_MessageBufferOverflow;
    } else {
        msg->position = pos;
        if (pos > msg->length) {
            msg->length = pos;
        }
    }

    return error;
}

/* Appends length bytes at the write position, clamping to the space left. */
// 0x802B305C
DSError TRK_AppendBuffer(TRKBuffer* msg, const void* data, size_t length) {
    DSError error = DS_NoError;
    u32 bytesLeft;

    if (length == 0) {
        return DS_NoError;
    }

    bytesLeft = TRK_MSGBUF_SIZE - msg->position;

    if (bytesLeft < length) {
        error = DS_MessageBufferOverflow;
        length = bytesLeft;
    }

    if (length == 1) {
        const u8* bytes = (const u8*)data;
        msg->data[msg->position] = bytes[0];
    } else {
        TRK_memcpy(msg->data + msg->position, data, length);
    }

    msg->position += length;
    msg->length = msg->position;

    return error;
}

/* Reads length bytes from the read position, clamping to the bytes left. */
// 0x802B3100
DSError TRK_ReadBuffer(TRKBuffer* msg, void* data, size_t length) {
    DSError error = DS_NoError;
    unsigned int bytesLeft;

    if (length == 0) {
        return DS_NoError;
    }

    bytesLeft = msg->length - msg->position;

    if (length > bytesLeft) {
        error = DS_MessageBufferReadError;
        length = bytesLeft;
    }

    TRK_memcpy(data, msg->data + msg->position, length);
    msg->position += length;
    return error;
}

/* Appends one byte. No out-of-line copy in retail: inlined into TRKAppendBuffer_ui8. */
DSError TRKAppendBuffer1_ui8(TRKBuffer* buffer, const u8 data) {
    if (buffer->position >= TRK_MSGBUF_SIZE) {
        return DS_MessageBufferOverflow;
    }

    buffer->data[buffer->position++] = data;
    buffer->length++;
    return DS_NoError;
}

/* Appends a 32-bit value in big-endian order, swapping it on a little-endian target. */
// 0x802B3190
DSError TRKAppendBuffer1_ui32(TRKBuffer* buffer, const u32 data) {
    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];

    if (gTRKBigEndian) {
        bigEndianData = (u8*)&data;
    } else {
        byteData = (u8*)&data;
        bigEndianData = swapBuffer;

        bigEndianData[0] = byteData[3];
        bigEndianData[1] = byteData[2];
        bigEndianData[2] = byteData[1];
        bigEndianData[3] = byteData[0];
    }

    return TRK_AppendBuffer(buffer, (const void*)bigEndianData, sizeof(data));
}

/* Appends a 64-bit value in big-endian order, swapping it on a little-endian target. */
// 0x802B3260
DSError TRKAppendBuffer1_ui64(TRKBuffer* buffer, const u64 data) {
    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];
    if (gTRKBigEndian) {
        bigEndianData = (u8*)&data;
    } else {
        byteData = (u8*)&data;
        bigEndianData = swapBuffer;

        bigEndianData[0] = byteData[7];
        bigEndianData[1] = byteData[6];
        bigEndianData[2] = byteData[5];
        bigEndianData[3] = byteData[4];
        bigEndianData[4] = byteData[3];
        bigEndianData[5] = byteData[2];
        bigEndianData[6] = byteData[1];
        bigEndianData[7] = byteData[0];
    }

    return TRK_AppendBuffer(buffer, (const void*)bigEndianData, sizeof(data));
}

/* Appends count bytes, stopping at the first error. */
// 0x802B3354
DSError TRKAppendBuffer_ui8(TRKBuffer* buffer, const u8* data, int count) {
    DSError err;
    int i;

    for (i = 0, err = DS_NoError; err == DS_NoError && i < count; i++) {
        err = TRKAppendBuffer1_ui8(buffer, data[i]);
    }

    return err;
}

/* Appends count 32-bit values, stopping at the first error. */
// 0x802B33B8
DSError TRKAppendBuffer_ui32(TRKBuffer* buffer, const u32* data, int count) {
    DSError err;
    int i;

    for (i = 0, err = DS_NoError; err == DS_NoError && i < count; i++) {
        err = TRKAppendBuffer1_ui32(buffer, data[i]);
    }

    return err;
}

/* Reads one byte. No out-of-line copy in retail: inlined into TRKReadBuffer_ui8. */
DSError TRKReadBuffer1_ui8(TRKBuffer* buffer, u8* data) {
    return TRK_ReadBuffer(buffer, (void*)data, 1);
}

/* Reads a big-endian 32-bit value, swapping it on a little-endian target. No out-of-line copy in
 * retail: inlined into TRKReadBuffer_ui32. */
DSError TRKReadBuffer1_ui32(TRKBuffer* buffer, u32* data) {
    DSError err;

    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];

    if (gTRKBigEndian) {
        bigEndianData = (u8*)data;
    } else {
        bigEndianData = swapBuffer;
    }

    err = TRK_ReadBuffer(buffer, (void*)bigEndianData, sizeof(*data));

    if (!gTRKBigEndian && err == DS_NoError) {
        byteData = (u8*)data;

        byteData[0] = bigEndianData[3];
        byteData[1] = bigEndianData[2];
        byteData[2] = bigEndianData[1];
        byteData[3] = bigEndianData[0];
    }

    return err;
}

/* Reads a big-endian 64-bit value, swapping it on a little-endian target. */
// 0x802B34A8
DSError TRKReadBuffer1_ui64(TRKBuffer* buffer, u64* data) {
    DSError err;

    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];

    if (gTRKBigEndian) {
        bigEndianData = (u8*)data;
    } else {
        bigEndianData = swapBuffer;
    }

    err = TRK_ReadBuffer(buffer, (void*)bigEndianData, sizeof(*data));

    if (!gTRKBigEndian && err == 0) {
        byteData = (u8*)data;

        byteData[0] = bigEndianData[7];
        byteData[1] = bigEndianData[6];
        byteData[2] = bigEndianData[5];
        byteData[3] = bigEndianData[4];
        byteData[4] = bigEndianData[3];
        byteData[5] = bigEndianData[2];
        byteData[6] = bigEndianData[1];
        byteData[7] = bigEndianData[0];
    }

    return err;
}

/* Reads count bytes, stopping at the first error. */
// 0x802B3588
DSError TRKReadBuffer_ui8(TRKBuffer* buffer, u8* data, int count) {
    DSError err;
    int i;

    for (i = 0, err = DS_NoError; err == DS_NoError && i < count; i++) {
        err = TRKReadBuffer1_ui8(buffer, &(data[i]));
    }

    return err;
}

/* Reads count 32-bit values, stopping at the first error. */
// 0x802B3620
DSError TRKReadBuffer_ui32(TRKBuffer* buffer, u32* data, int count) {
    DSError err;
    s32 i;

    for (i = 0, err = DS_NoError; err == DS_NoError && i < count; i++) {
        err = TRKReadBuffer1_ui32(buffer, &(data[i]));
    }

    return err;
}
