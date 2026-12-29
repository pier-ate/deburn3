/*
 * RenderWare Audio, core: reading files in the background, for streams.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <stdio.h>
#define NOD3D
#define NODSOUND
#include <xtl.h>

#include "renderware/audio/rwacore.h"
#include "renderware/audio/rwafile.h"
#include "renderware/audio/rwathread.h"

#define SECTORMASK (rwaFILESECTORSIZE - 1)
#define SECTOROF(position) ((position) / rwaFILESECTORSIZE * rwaFILESECTORSIZE)

static void FileCallBack(void *handle, RwUInt32 size, RwUInt32 status, RwUInt32 event, void *data);

/* one structure: the code takes a write through a job's pointers for one that can change these, which it could not with single variables */
// GLOBAL: 0x0041B968
static struct FileModule {
    HANDLE      fileFree;               /* taken while a job is active */
    HANDLE      queueLock;              /* for waitingJobs and currentJob */
    RwLinkList  waitingJobs;
    RwaFileJob *currentJob;
    struct {
        RwUInt8     bytes[rwaFILESECTORSIZE];
        RwaFileJob *job;                /* whose data it is; NULL = the content counts no longer */
        void       *handle;
        RwUInt32    position;           /* in the file; -1 = nothing in it yet */
        RwUInt32    size;
    } buffer;
    HANDLE      stepLock;               /* for FileStep */
} module = {0};

// FUNCTION: 0x001FC9A0
void _rwaFileSeek(RwaFileRequest *request, RwUInt32 position, RwaFileCallBack callBack, void *data)
{
    request->callBack = callBack;
    request->data = data;
    request->kind = rwaFILEREQUESTREAD;
    request->job.position = position;
    request->pending = rwaFILEPENDINGSEEK;
    request->pendingSize = RwOsGetFileInterface()->rwfseek(request->file->handle, SECTOROF(position), 0);
}

// FUNCTION: 0x001FC9F0
RwUInt32 _rwaFileGetPosition(const RwaFileRequest *request)
{
    return request->job.position;
}

// FUNCTION: 0x001FCA00
void _rwaFileModuleClose(void)
{
    WaitForSingleObject(module.stepLock, INFINITE);
    CloseHandle(module.stepLock);
    WaitForSingleObject(module.queueLock, INFINITE);
    WaitForSingleObject(module.fileFree, INFINITE);
    CloseHandle(module.queueLock);
    CloseHandle(module.fileFree);
}

/* takes the current job as far as it goes without waiting; then the next one of the list */
// FUNCTION: 0x001FCA50
static void FileStep(void *handle, RwUInt32 size, RwUInt32 firstStatus, RwUInt32 event, void *data)
{
    RwUInt32        status = firstStatus;
    RwaFileRequest *request = (RwaFileRequest *)data;
    RwaFileJob     *job = &request->job;

    switch (event) {
    case rwaFILEEVENTSTART:
    case rwaFILEEVENTREAD:
start:
        WaitForSingleObject(module.stepLock, INFINITE);
        do {
            RwLLLink   *link;
            RwUInt32    position;
            RwUInt32    sector;

            if (job->state == rwaFILEJOBREADING) {
                job->state = rwaFILEJOBACTIVE;
                if (status == rwaFILESTATUSFAILED || size != job->readSize) {
                    goto finished;
                }
                if (job->readDst == module.buffer.bytes) {
                    module.buffer.size = size;
                    module.buffer.job = job;
                    module.buffer.handle = handle;
                    module.buffer.position = job->readPosition;
                } else {
                    job->dst += size;
                    job->position += size;
                    job->bytesLeft -= size;
                }
            }
            position = job->position;
            sector = SECTOROF(position);
            if (module.buffer.job == job && module.buffer.position == sector) {
                RwUInt32 offset = position - module.buffer.position;
                RwUInt32 num = module.buffer.size - offset;

                if (num >= job->bytesLeft) {
                    num = job->bytesLeft;
                }
                memcpy(job->dst, module.buffer.bytes + offset, num);
                job->dst += num;
                job->bytesLeft -= num;
                job->position += num;
                position += num;
                sector = SECTOROF(position);
                status = rwaFILESTATUSOK;
            }
            if (job->bytesLeft != 0) {
                RwUInt32 readSize;

                if (!((RwUInt32)job->dst & 3) && position == sector && job->bytesLeft >= rwaFILESECTORSIZE) {
                    readSize = SECTOROF(job->bytesLeft);
                    job->readDst = job->dst;
                    if (job == module.buffer.job) {
                        module.buffer.job = NULL;
                        module.buffer.handle = NULL;
                    }
                } else {
                    module.buffer.job = NULL;
                    module.buffer.handle = NULL;
                    module.buffer.position = (RwUInt32)-1;
                    readSize = rwaFILESECTORSIZE;
                    job->readDst = module.buffer.bytes;
                }
                if (RwOsGetFileInterface()->rwftell(job->handle) == (int)sector) {
                    job->readPosition = sector;
                    job->state = rwaFILEJOBREADING;
                    job->readSize = readSize;
                    request->pending = rwaFILEPENDINGREAD;
                    request->pendingSize = RwOsGetFileInterface()->rwfread(job->readDst, job->readSize, 1, job->handle) * job->readSize;
                    /* so a read that failed is not noticed */
                    request->pendingSize = job->readSize;
                } else {
                    job->state = rwaFILEJOBSEEKING;
                    request->pending = rwaFILEPENDINGSEEK;
                    request->pendingSize = RwOsGetFileInterface()->rwfseek(job->handle, sector, 0);
                }
                break;
            }
finished:
            job->state = rwaFILEJOBIDLE;
            job->callBack(job->handle, job->size, status, event, job->data);
            job = NULL;
            WaitForSingleObject(module.queueLock, INFINITE);
            link = rwLinkListGetFirstLLLink(&module.waitingJobs);
            if (link != rwLinkListGetTerminator(&module.waitingJobs)) {
                /* the one for which the buffer has data goes first */
                job = module.buffer.job;
                if (job && rwLLLinkAttached(&job->link)) {
                    link = &job->link;
                } else {
                    job = rwLLLinkGetData(link, RwaFileJob, link);
                }
                rwLinkListRemoveLLLink(link);
                link->next = NULL;
                job->state = rwaFILEJOBACTIVE;
                request = job->request;
            } else {
                ReleaseSemaphore(module.fileFree, 1, NULL);
            }
            ReleaseSemaphore(module.queueLock, 1, NULL);
            module.currentJob = job;
        } while (job);
        ReleaseSemaphore(module.stepLock, 1, NULL);
        break;

    case rwaFILEEVENTOPENED:
        job->bytesRead = size;
        /* fall through */

    default:
        if (job->state == rwaFILEJOBSEEKING) {
            job->state = rwaFILEJOBACTIVE;
            goto start;
        }
        job->callBack(handle, size, status, event, job->data);
        break;
    }
}

// FUNCTION: 0x001FCD40
RwBool _rwaFileRequestPoll(RwaFileRequest *request)
{
    RwaFileJob *job = &request->job;
    RwUInt32    pending = request->pending;

    if (pending != rwaFILEPENDINGNONE) {
        if (!request->job.handle || _rwaFileIsReady(request->job.handle, 0) != TRUE) {
            return FALSE;
        }
        request->pending = rwaFILEPENDINGNONE;
        FileStep(job->handle, request->pendingSize, rwaFILESTATUSOK, pending, request);
    }
    return TRUE;
}

// FUNCTION: 0x001FCD90
RwBool _rwaFileModuleOpen(void)
{
    module.buffer.job = NULL;
    module.buffer.handle = NULL;
    module.buffer.position = (RwUInt32)-1;
    module.buffer.size = 0;
    _rwaSemaphoreCreate(&module.stepLock, 1, 1);
    module.currentJob = NULL;
    rwLinkListInitialize(&module.waitingJobs);
    _rwaSemaphoreCreate(&module.queueLock, 1, 1);
    _rwaSemaphoreCreate(&module.fileFree, 1, 1);
    return TRUE;
}

// FUNCTION: 0x001FCE00
static void FileStart(RwaFileRequest *request, void *dst, RwUInt32 size, RwaFileCallBack callBack, void *data)
{
    RwaFileJob *job = &request->job;

    job->state = rwaFILEJOBACTIVE;
    job->handle = request->file->handle;
    job->size = size;
    job->bytesLeft = size;
    job->dst = (RwUInt8 *)dst;
    job->callBack = callBack;
    job->data = data;
    WaitForSingleObject(module.queueLock, INFINITE);
    if (_rwaSemaphoreTryWait(&module.fileFree)) {
        module.currentJob = job;
        ReleaseSemaphore(module.queueLock, 1, NULL);
        FileStep(job->handle, job->size, 0, rwaFILEEVENTSTART, request);
    } else {
        rwLinkListAddLLLink(&module.waitingJobs, &job->link);
        job->state = rwaFILEJOBWAITING;
        ReleaseSemaphore(module.queueLock, 1, NULL);
    }
}

// FUNCTION: 0x001FCEB0
void _rwaFileJobCancel(RwaFileRequest *request)
{
    RwBool      wasActive = FALSE;
    RwaFileJob *job = &request->job;

    WaitForSingleObject(module.stepLock, INFINITE);
    WaitForSingleObject(module.queueLock, INFINITE);
    if (!_rwaSemaphoreTryWait(&module.fileFree)) {
        if (module.currentJob == job) {
            _rwaFileCancel(job->handle);
            wasActive = TRUE;
            job->state = rwaFILEJOBACTIVE;
            job->bytesLeft = 0;
        }
        if (module.buffer.job == job) {
            module.buffer.job = NULL;
            module.buffer.handle = NULL;
        }
    } else {
        ReleaseSemaphore(module.fileFree, 1, NULL);
    }
    if (rwLLLinkAttached(&job->link)) {
        rwLinkListRemoveLLLink(&job->link);
        job->link.next = NULL;
        job->state = rwaFILEJOBIDLE;
    }
    ReleaseSemaphore(module.queueLock, 1, NULL);
    ReleaseSemaphore(module.stepLock, 1, NULL);
    if (wasActive) {
        FileStep(job->handle, 0, rwaFILESTATUSOK, rwaFILEEVENTSTART, request);
    }
}

// FUNCTION: 0x001FCFA0
void _rwaFileRequestCancel(RwaFileRequest *request)
{
    _rwaFileJobCancel(request);
}

// FUNCTION: 0x001FCFB0
void _rwaFileRead(RwaFileRequest *request, void *dst, RwUInt32 size, RwaFileCallBack callBack, void *data)
{
    request->callBack = callBack;
    request->data = data;
    request->kind = rwaFILEREQUESTREAD;
    FileStart(request, dst, size, callBack, data);
}

/* a header has come, or the end of a chunk of another type has been reached. The game's bug: to pass over a chunk it moves the file, but the next
   header is read from the request's own position, which still is directly behind the last header, inside the chunk. The game does not
   notice: it always wants the first stream of a file, and there the chunks follow each other in the order asked for */
// FUNCTION: 0x001FCFE0
static void FileFindChunkStep(RwaFileRequest *request, RwUInt32 status, RwUInt32 event)
{
    int position;

    if (status == rwaFILESTATUSFAILED) {
        request->kind = rwaFILEREQUESTNONE;
        request->chunkHeader->type = 0;
        request->chunkHeader->size = 0;
        request->chunkHeader->version = 0;
        request->callBack(request->file->handle, 0, rwaFILESTATUSFAILED, event, request->data);
        return;
    }
    if (request->skipping) {
        request->skipping = FALSE;
        FileStart(request, request->chunkHeader, sizeof(RwaFileChunkHeader), FileCallBack, request);
        return;
    }
    if (request->chunkHeader->type == request->chunkType) {
        request->kind = rwaFILEREQUESTNONE;
        request->callBack(request->file->handle, sizeof(RwaFileChunkHeader), status, event, request->data);
        return;
    }
    request->skipping = TRUE;
    position = RwOsGetFileInterface()->rwftell(request->file->handle);
    if (position < 0) {
        request->chunkHeader->type = 0;
        request->chunkHeader->size = 0;
        request->chunkHeader->version = 0;
        request->callBack(request->file->handle, 0, rwaFILESTATUSFAILED, event, request->data);
        return;
    }
    request->pending = rwaFILEPENDINGSEEK;
    request->pendingSize = RwOsGetFileInterface()->rwfseek(request->file->handle, position + request->chunkHeader->size, 0);
}

// FUNCTION: 0x001FD0E0
static void FileCallBack(void *handle, RwUInt32 size, RwUInt32 status, RwUInt32 event, void *data)
{
    RwaFileRequest *request = (RwaFileRequest *)data;

    switch (request->kind) {
    case rwaFILEREQUESTOPEN:
        request->file->handle = handle;
        request->callBack(handle, size, status, event, request->data);
        break;

    case rwaFILEREQUESTCHUNK:
        FileFindChunkStep(request, status, event);
        break;

    case rwaFILEREQUESTREAD:
        request->callBack(handle, size, status, event, request->data);
        break;
    }
}

// FUNCTION: 0x001FD130
RwaFile *_rwaFileOpen(RwaFile *file, RwaFileRequest *request, RwUInt32 type, RwUInt32 access, const RwChar *name, RwaFileCallBack callBack,
                      void *data)
{
    file->type = type;
    file->pad08 = 0;
    file->access = access;
    switch (type) {
    case rwaFILETYPENAME:
        request->job.link.prev = NULL;
        request->job.link.next = NULL;
        request->job.state = rwaFILEJOBIDLE;
        request->job.callBack = FileCallBack;
        request->job.data = request;
        request->job.request = request;
        request->job.position = 0;
        request->job.pad20 = 0;
        request->file = file;
        request->callBack = callBack;
        request->data = data;
        request->kind = rwaFILEREQUESTOPEN;
        request->job.handle = RwOsGetFileInterface()->rwfopen(name, "rbs");
        if (!request->job.handle) {
            RwChar message[64];

            sprintf(message, "failed to open stream file [%s]\n", name);
        }
        request->pending = rwaFILEPENDINGOPEN;
        request->pendingSize = 0;
        break;
    }
    return file;
}

// FUNCTION: 0x001FD1D0
void _rwaFileClose(RwaFileRequest *request)
{
    _rwaFileJobCancel(request);
    if (module.buffer.job == &request->job) {
        module.buffer.job = NULL;
        module.buffer.handle = NULL;
        module.buffer.position = (RwUInt32)-1;
        module.buffer.size = 0;
    }
    if (request->file->type == 2) {
        RwOsGetFileInterface()->rwfclose(request->file->handle);
    }
}

// FUNCTION: 0x001FD230
void _rwaFileFindChunk(RwaFile *file, RwaFileRequest *request, RwUInt32 type, RwaFileChunkHeader *header, RwaFileCallBack callBack,
                       void *data)
{
    request->file = file;
    request->chunkType = type;
    request->chunkHeader = header;
    request->skipping = FALSE;
    request->callBack = callBack;
    request->data = data;
    request->kind = rwaFILEREQUESTCHUNK;
    FileStart(request, header, sizeof(RwaFileChunkHeader), FileCallBack, request);
}

// FUNCTION: 0x001FD280
void _rwaFileReadChunkHeader(RwaFileRequest *request, RwaFileChunkHeader *header, RwaFileCallBack callBack, void *data)
{
    request->callBack = callBack;
    request->data = data;
    request->kind = rwaFILEREQUESTREAD;
    FileStart(request, header, sizeof(RwaFileChunkHeader), FileCallBack, request);
}
