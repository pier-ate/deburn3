// The score tags over the cars hit in a crash (src/fx/crashtags.cpp). The object is world+0x12B260, the Crash Breaker's;
// it remembers the last eight cars that scored (+0x468) and draws their tags sorted by distance.
#ifndef FX_RACERTAGS_H
#define FX_RACERTAGS_H

// One sort record of the tag draw (0x17E2F0), 20 bytes, sorted by CompareTagDistance.
struct CTagEntry
{
    void *car;                          // 0x00
    float distance;                     // 0x04
    int   value;                        // 0x08
    int   index;                        // 0x0C
    float age;                          // 0x10 (seconds since the hit; was int in the first guess)
};

// CB3CrashScore (fx/breakerstate.h) under another name: nothing of it is about racers. The tags are shown only when
// the crash is over and the camera shows the wrecks (IsAftermathPlaying).
class CRacerTags
{
public:
    void Render();                      // 0x0017E100 (this on the stack, ret 4)
    bool Draw();                        // 0x0017E2F0 (this=EAX)
};

int __cdecl CompareTagDistance(const void *a, const void *b);  // 0x0017E2C0 (qsort callback)

#include "core/inobject.h"
#define g_tagsHidden IN_OBJECT(g_screenMgr, 0xf06, bool *)  // 0x0055A296
void HudEndBatch();                     // 0x001C6F30 (2D library, no arguments)

#endif
