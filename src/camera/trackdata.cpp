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

// The file's own constants, in the game's order: how many sections the camera's curve of each crash junction has. The PS2
// prototype has 46 single constants (knNumSectionsCrash..); here they must be at least two objects, because of where they
// begin in memory (one array would stand on a multiple of 8). Silver Lake 1, then Silver Lake 2-4, Waterfront 1-4,
// Downtown 1-3, Winter City 1-6, Alpine 1-4, Vineyard 1-5, Riviera 1-5, Island Paradise 1-4, Golden City 1-6, Dockside 1-5.
extern const int g_numSectionsCrashSilverLake1 = 3;      // 0x003A0A64
extern const int g_numSectionsCrashSplines[45] = { 3, 4, 5, 3, 2, 2, 2, 4, 3, 2, 3, 3, 8, 3, 4, 5, 4, 3, 3, 2, 3, 3, 3, 3, 4, 6, 4, 5, 4, 3, 3, 3, 1, 2, 3, 3, 4, 2, 3, 3, 4, 3, 3, 3, 6 }; // 0x003A0A64: 46 small numbers, no reader found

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
