// The amounts of money over the wrecks at the end of a crash event (src/fx/crashtags.cpp). CB3CrashScore (fx/breakerstate.h)
// remembers the last eight cars that the camera has come to and draws their tags sorted by distance.
#ifndef FX_CRASHTAGS_H
#define FX_CRASHTAGS_H

#include "fx/breakerstate.h"            // CB3CrashScore

// One sort record of the tag draw (0x17E2F0), 20 bytes, sorted by CompareTagDistance.
struct CTagEntry
{
    void *car;                          // 0x00
    float distance;                     // 0x04
    int   value;                        // 0x08
    int   index;                        // 0x0C
    float age;                          // 0x10 seconds since the amount appeared
};

int __cdecl CompareTagDistance(const void *a, const void *b);  // 0x0017E2C0 (qsort callback)

#include "core/inobject.h"
#define g_tagsHidden IN_OBJECT(g_screenMgr, 0xf06, bool *)  // 0x0055A296
void HudEndBatch();                     // 0x001C6F30 (2D library, no arguments)

#endif
