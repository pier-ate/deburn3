/*
 * RenderWare Audio, streams: the default parameters of a stream file, with the memory for its header.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 *
 * A header is read into one of two fixed buffers, so only two streams can be open at a time unless the caller gives other functions. The
 * size is not looked at.
 */
#include "renderware/audio/rwastream.h"

typedef struct RwaStreamHeaderBuffer {
    RwUInt8 bytes[0x3000];              /* +0x0000 */
    RwBool  used;                       /* +0x3000 */
} RwaStreamHeaderBuffer;                /* 0x3004 */

#define NUMHEADERBUFFERS 2

/* without an initialiser and not static: it stands among the common variables */
// GLOBAL: 0x0075E0C0
RwaStreamHeaderBuffer _rwaStreamHeaderBuffers[NUMHEADERBUFFERS];

// FUNCTION: 0x002023D0
void *_rwaStreamHeaderMalloc(size_t size, void *data)
{
    RwInt32 i;

    for (i = 0; i < NUMHEADERBUFFERS; i++) {
        if (!_rwaStreamHeaderBuffers[i].used) {
            _rwaStreamHeaderBuffers[i].used = TRUE;
            return &_rwaStreamHeaderBuffers[i];
        }
    }
    return NULL;
}

// FUNCTION: 0x00202410
void _rwaStreamHeaderFree(void *mem, void *data)
{
    RwInt32 i;

    for (i = 0; i < NUMHEADERBUFFERS; i++) {
        if (mem == &_rwaStreamHeaderBuffers[i]) {
            _rwaStreamHeaderBuffers[i].used = FALSE;
            return;
        }
    }
}

/* everything but memoryKind, which stays as it is */
// FUNCTION: 0x00202450
void RwaFileStreamDefaultParams(RwaFileStreamParams *params)
{
    params->mallocFn = _rwaStreamHeaderMalloc;
    params->freeFn = _rwaStreamHeaderFree;
    params->memoryData = NULL;
    params->openCallBack = NULL;
    params->openCallBackData = NULL;
    params->fileName = NULL;
    params->uuid = NULL;
    params->name = NULL;
    params->kind = 0;
    params->memorySize = 0;
    params->memory = NULL;
    params->entries = NULL;
    params->memorySize2 = 0;
    params->memory2 = NULL;
    params->refillLevel = 0;
    params->maxRead = 0;
    params->numBuffers2 = 0;
    params->format = NULL;
}
