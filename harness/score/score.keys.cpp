// Callees of CB3Score::Prepare 0x192EA0 (src/score/score.cpp): the key-frame functions and CBoostBar::Reset.
// i7a: the real aiplanner.cpp (FindClosestAILaneSegment, WalkLanesToFindPosition 0x175570, CRoadSegView::GetFwdFrac) instead of stand-ins. WalkLanesToFindPosition's body never reads
// its ECX hint, and with a pinned stand-in Prepare put WalkLanesToFindPosition's node copy into another slot than in the whole-program link.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/ai/aiplanner.cpp"
#include "score/boostbar.h"

static volatile int g_sinkKeys2;
static void (*volatile g_fpKeys)();

// 0x17A3C0: this=ESI.
bool CBoostBar::Reset()
{
    g_sinkKeys2 = (int)this;
    g_fpKeys();
    g_sinkKeys2 += *(int *)this;
    g_fpKeys();
    return ((int *)this)[1] != 0;
}
