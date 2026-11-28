// Reference: SHSM src/MetroTRK/Portable/nubevent.c

#include "TRK/mem_TRK.h"
#include "TRK/msgbuf.h"
#include "TRK/nubevent.h"
#include "TRK/trk_glue.h"

/* Event IDs are handed out from this value upward; the counter restarts here when it wraps. */
#define TRK_FIRST_EVENT_ID 0x100

static TRKEventQueue gTRKEventQueue;

/* Empties the event queue and restarts event numbering. */
// 0x802B20C8
DSError TRKInitializeEventQueue(void) {
    gTRKEventQueue.count = 0;
    gTRKEventQueue.next = 0;
    gTRKEventQueue.eventID = TRK_FIRST_EVENT_ID;
    return DS_NoError;
}

/* Copies the oldest queued event into *event and removes it from the queue. */
// 0x802B20EC
BOOL TRKGetNextEvent(TRKEvent* event) {
    BOOL status = FALSE;

    if (gTRKEventQueue.count > 0) {
        TRK_memcpy(event, &gTRKEventQueue.events[gTRKEventQueue.next], sizeof(TRKEvent));
        gTRKEventQueue.count--;
        if (++gTRKEventQueue.next == TRK_EVENT_QUEUE_LENGTH) {
            gTRKEventQueue.next = 0;
        }
        status = TRUE;
    }
    return status;
}

/* Appends a copy of *event with a fresh event ID. Reports DS_EventQueueFull when the queue is full. */
// 0x802B2178
DSError TRKPostEvent(TRKEvent* event) {
    DSError ret = DS_NoError;
    int nextEventID;

    if (gTRKEventQueue.count == TRK_EVENT_QUEUE_LENGTH) {
        ret = DS_EventQueueFull;
        OSReport("MetroTRK - Event Queue full\n");
    } else {
        nextEventID = (gTRKEventQueue.next + gTRKEventQueue.count) % TRK_EVENT_QUEUE_LENGTH;
        TRK_memcpy(&gTRKEventQueue.events[nextEventID], event, sizeof(TRKEvent));
        gTRKEventQueue.events[nextEventID].eventID = gTRKEventQueue.eventID;

        if (++gTRKEventQueue.eventID < TRK_FIRST_EVENT_ID) {
            gTRKEventQueue.eventID = TRK_FIRST_EVENT_ID;
        }

        gTRKEventQueue.count++;
    }
    return ret;
}

/* Fills in a new event of the given type with no event ID and no message buffer. */
// 0x802B2244
void TRKConstructEvent(TRKEvent* event, NubEventType eventType) {
    event->eventType = eventType;
    event->eventID = 0;
    event->msgBufID = TRK_NO_BUFFER;
}

/* Releases the message buffer the event holds. */
// 0x802B225C
void TRKDestructEvent(TRKEvent* event) {
    TRK_ReleaseBuffer(event->msgBufID);
}
