// camera_r425. Part of camera_006.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "camera/trackdata.h"
#include "audio/enginesoundcfg.h"

// The file's own constants, in the game's order (row 425 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
// (q37x) At least two objects: the numbers begin at 4 mod 8, and an array of 64 bytes or more stands on 8 bytes. Where they are divided is not known.
extern const int g_trackNumber3A0A64 = 3;                // 0x003A0A64
extern const int g_trackNumbers3A0A68[45] = { 3, 4, 5, 3, 2, 2, 2, 4, 3, 2, 3, 3, 8, 3, 4, 5, 4, 3, 3, 2, 3, 3, 3, 3, 4, 6, 4, 5, 4, 3, 3, 3, 1, 2, 3, 3, 4, 2, 3, 3, 4, 3, 3, 3, 6 }; // 0x003A0A64: 46 small numbers, no reader found

// FUNCTION: 0x00158de0
// this in ECX. Every offset is relative to the structure that holds it.
void CTrackData::Relocate()
{
    entries = (CTrackEntry *)((char *)this + (int)entries);
    table18 += (int)this;
    table1C += (int)this;
    table20 += (int)this;
    for (int i = 0; i < numEntries; i++) {
        CTrackEntry *e = &entries[i];
        e->a = (char *)e + (int)e->a;
        e->b += (int)e;
        e->c += (int)e;
    }
}
