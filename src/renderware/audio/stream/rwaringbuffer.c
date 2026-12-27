/*
 * RenderWare Audio, streams: a ring of read requests between two threads.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <xtl.h>

#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwathread.h"

// FUNCTION: 0x00209A40
RwaRing *_rwaRingInitialize(RwaRing *ring, RwaRingEntry *entries, RwUInt16 size)
{
    ring->entries = entries;
    ring->size = size;
    ring->write = 0;
    ring->read = 0;
    ring->full = FALSE;
    return _rwaSemaphoreCreate(&ring->lock, 1, 1) ? ring : NULL;
}

// FUNCTION: 0x00209A80
void _rwaRingDeinitialize(RwaRing *ring)
{
    CloseHandle(ring->lock);
}

// FUNCTION: 0x00209A90
RwBool _rwaRingPut(RwaRing *ring, RwUInt32 word1, RwUInt32 word2, RwUInt32 word3, RwUInt32 word0, RwUInt32 word4)
{
    RwaRingEntry *entry;
    RwUInt32      next;

    WaitForSingleObject(ring->lock, INFINITE);
    if (ring->write == ring->read && ring->full) {
        ReleaseSemaphore(ring->lock, 1, NULL);
        return FALSE;
    }
    entry = &ring->entries[ring->write];
    entry->pad00[1] = word1;
    entry->pad00[2] = word2;
    entry->pad00[4] = word4;
    entry->pad00[3] = word3;
    entry->pad00[0] = word0;
    next = ring->write + 1;
    if (next == ring->size) {
        next = 0;
    }
    if (next == ring->read) {
        ring->full = TRUE;
    }
    ring->write = (RwUInt16)next;
    ReleaseSemaphore(ring->lock, 1, NULL);
    return TRUE;
}

// FUNCTION: 0x00209B30
RwBool _rwaRingGet(RwaRing *ring, RwaRingEntry *entry)
{
    RwaRingEntry *source;
    RwUInt32      next;

    WaitForSingleObject(ring->lock, INFINITE);
    if (ring->write == ring->read && !ring->full) {
        ReleaseSemaphore(ring->lock, 1, NULL);
        return FALSE;
    }
    source = &ring->entries[ring->read];
    entry->pad00[1] = source->pad00[1];
    entry->pad00[0] = source->pad00[0];
    entry->pad00[4] = source->pad00[4];
    entry->pad00[3] = source->pad00[3];
    entry->pad00[2] = source->pad00[2];
    ring->full = FALSE;
    next = ring->read + 1;
    if (next == ring->size) {
        next = 0;
    }
    ring->read = (RwUInt16)next;
    ReleaseSemaphore(ring->lock, 1, NULL);
    return TRUE;
}

// FUNCTION: 0x00209BC0
void _rwaRingFlush(RwaRing *ring)
{
    WaitForSingleObject(ring->lock, INFINITE);
    ring->read = ring->write;
    ring->full = FALSE;
    ReleaseSemaphore(ring->lock, 1, NULL);
}
