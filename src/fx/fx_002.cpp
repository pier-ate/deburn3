// Racer score tags (provisional; config/tu_split.csv tu 481, 0x17E100-0x17E490, .CRT$XCU seg
// 462). AddHit (0x17E150) and Draw (0x17E2F0) are not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4 (+ H6 H7 per seg 462)
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "fx/racertags.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "cg1/twod.h"
#include "core/conv.h"

// FUNCTION: 0x0017e100
void CRacerTags::Render()
{
    CONV_STACK_THIS();
    if (g_race.current->mode->Slot63() && !g_tagsHidden) {
        if (Draw()) {
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
}

// FUNCTION: 0x0017e2c0
int __cdecl CompareTagDistance(const void *a, const void *b)
{
    const CTagEntry *ta = (const CTagEntry *)a;
    const CTagEntry *tb = (const CTagEntry *)b;
    if (ta->distance < tb->distance)
        return -1;
    if (ta->distance > tb->distance)
        return 1;
    return 0;
}
