// Reference: SHSM src/revolution/ipc/ipcProfile.c
// Reference: zeldaret/tp libs/revolution/src/ipc/ipcProfile.c (the SDK_AUG2010 request-table bookkeeping; this
// build keeps a copy of every queued request and the paths of the open handles)
#include <revolution/ipc.h>
#include <revolution/os.h>

#include <string.h>

#define IPC_REQ_MAX 0x60
#define IPC_HANDLE_MAX 0x80
#define IPC_PATH_MAX 0x30

#define IOS_CMD_OPEN 1
#define IOS_CMD_CLOSE 2

static IOSResourceRequest IpcReqArray[IPC_REQ_MAX] = {0};
static IOSResourceRequest* IpcReqPtrArray[IPC_REQ_MAX] = {0};
static OSTime IpcStartTimeArray[IPC_REQ_MAX];
static char IpcHandlePathBuf[IPC_HANDLE_MAX][IPC_PATH_MAX];
static char IpcOpenPathBuf[IPC_REQ_MAX][IPC_PATH_MAX];

static u32 IpcNumPendingReqs = 0;
static u32 IpcNumUnIssuedReqs = 0;

static void AddReqInfo(IOSResourceRequest* req);
static void DelReqInfo(IOSResourceRequest* req);

/*
 * IPCiProfInit
 *
 * Clears the request-profiling tables.
 */
void IPCiProfInit(void) {
    u32 i;

    IpcNumPendingReqs = 0;
    IpcNumUnIssuedReqs = 0;

    for (i = 0; i < IPC_REQ_MAX; ++i) {
        IpcReqPtrArray[i] = 0;
        IpcStartTimeArray[i] = 0;
    }

    memset(IpcHandlePathBuf, 0, sizeof(IpcHandlePathBuf));
    memset(IpcOpenPathBuf, 0, sizeof(IpcOpenPathBuf));
    memset(IpcReqArray, 0, sizeof(IpcReqArray));
} // 0x803C20F0

/*
 * IPCiProfQueueReq
 *
 * Records a request queued to IOS.
 */
void IPCiProfQueueReq(void* req, s32 handle) {
    ++IpcNumPendingReqs;
    ++IpcNumUnIssuedReqs;
    AddReqInfo((IOSResourceRequest*)req);
} // 0x803C2240

/*
 * IPCiProfAck
 *
 * Counts a queued request as issued once IOS acknowledges it.
 */
void IPCiProfAck(void) {
    --IpcNumUnIssuedReqs;
} // 0x803C2260

/*
 * IPCiProfReply
 *
 * Removes a replied request from the profiling tables.
 */
void IPCiProfReply(void* req, s32 handle) {
    --IpcNumPendingReqs;
    DelReqInfo((IOSResourceRequest*)req);
} // 0x803C2270

/*
 * AddReqInfo
 *
 * Copies a request into the first free profiling slot with its start time; an open request also gets its path
 * copied out of the caller's buffer.
 */
static void AddReqInfo(IOSResourceRequest* req) {
    u32 i;

    for (i = 0; i < IPC_REQ_MAX; i++) {
        if (!IpcReqPtrArray[i]) {
            BOOL irqEnabled = OSDisableInterrupts();

            IpcReqPtrArray[i] = req;
            IpcReqArray[i] = *req;
            IpcStartTimeArray[i] = OSGetTime();

            if (IpcReqArray[i].cmd == IOS_CMD_OPEN) {
                const char* path = (const char*)OSPhysicalToCached((u32)IpcReqArray[i].args.open.path);

                strncpy(IpcOpenPathBuf[i], path, IPC_PATH_MAX - 1);
                IpcOpenPathBuf[i][IPC_PATH_MAX - 1] = '\0';
                IpcReqArray[i].args.open.path = (u8*)IpcOpenPathBuf[i];
            }

            OSRestoreInterrupts(irqEnabled);
            break;
        }
    }
} // 0x803C2280

/*
 * DelReqInfo
 *
 * Clears the profiling slot of a replied request; an open reply files the path under the new handle and a close
 * request forgets the handle's path.
 */
static void DelReqInfo(IOSResourceRequest* req) {
    u32 i;

    for (i = 0; i < IPC_REQ_MAX; i++) {
        if (req == IpcReqPtrArray[i] && req->handle == IpcReqArray[i].cmd) {
            BOOL irqEnabled = OSDisableInterrupts();

            if (IpcReqArray[i].cmd == IOS_CMD_OPEN) {
                if (req->status >= 0) {
                    strncpy(IpcHandlePathBuf[req->status], (const char*)IpcReqArray[i].args.open.path,
                            IPC_PATH_MAX - 1);
                    IpcHandlePathBuf[req->status][IPC_PATH_MAX - 1] = '\0';
                    memset(&IpcOpenPathBuf[i], 0, IPC_PATH_MAX);
                }
            }

            if (IpcReqArray[i].cmd == IOS_CMD_CLOSE) {
                memset(&IpcHandlePathBuf[IpcReqArray[i].handle], 0, IPC_PATH_MAX);
            }

            IpcReqPtrArray[i] = NULL;
            memset(&IpcReqArray[i], 0, sizeof(IOSResourceRequest));
            IpcStartTimeArray[i] = 0;

            OSRestoreInterrupts(irqEnabled);
            break;
        }
    }
} // 0x803C23A0
