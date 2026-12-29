// CTrackData::Relocate: turns the offsets in a loaded track data block into pointers.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "camera/trackdata.h"
#include "audio/enginesoundcfg.h"

// The file's own constants, in the game's order. The numbers must be at least two objects, because of where they begin in
// memory (one array would stand on a multiple of 8); where they are divided is not known.
extern const int g_trackNumber3A0A64 = 3;                // 0x003A0A64
extern const int g_trackNumbers3A0A68[45] = { 3, 4, 5, 3, 2, 2, 2, 4, 3, 2, 3, 3, 8, 3, 4, 5, 4, 3, 3, 2, 3, 3, 3, 3, 4, 6, 4, 5, 4, 3, 3, 3, 1, 2, 3, 3, 4, 2, 3, 3, 4, 3, 3, 3, 6 }; // 0x003A0A64: 46 small numbers, no reader found

// FUNCTION: 0x00158de0
// Every offset is relative to the structure that holds it.
void CTrackData::Relocate()
{
    entries = (CTrackEntry *)((char *)this + (int)entries);
    splits += (int)this;
    corners += (int)this;
    roadPoints += (int)this;
    for (int i = 0; i < numEntries; i++) {
        CTrackEntry *e = &entries[i];
        e->points = (char *)e + (int)e->points;
        e->distances += (int)e;
        e->nodes += (int)e;
    }
}
