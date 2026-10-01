// Front-end screens TU (config/tu_split.csv tu 242, 0x8D630-0x8D6C0, .CRT$XCU segment 231;
// header blocks H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/randomunlock.h"

// FUNCTION: 0x0008d630  (NONMATCHING: RNG adds reassociated (hi loaded after a/b), pick kept in EDX and id high half in EDI instead of EDI/EDX)
// Callers 0x6B4E6, 0x6D7E4, 0x7464E, 0x78E48, 0x8C984, 0x99904, 0x9AA5B, 0x9BBC7.
// The loops are do-while: VC 7.1 unrolls the equivalent for loops x5.
CgsID PickRandomUnlocked()
{
    int count = 0;
    int i = 0;
    do {
        if (!IsLocked(i))
            count++;
        i++;
    } while (i < kNumUnlockables);

    if (count > 0) {
        // The generator step of CRandom::Float, with the high half taken as a signed short.
        g_feRandom.a = (g_feRandom.a << 16) + (short)(g_feRandom.a >> 16) + g_feRandom.b;
        g_feRandom.b += g_feRandom.a;
        int pick = (unsigned)g_feRandom.a % count;

        int n = 0;
        CgsID id;
        i = 0;
        do {
            id = g_unlockableIds[i];
            if (!IsLocked(i)) {
                if (pick == n)
                    break;
                n++;
            }
            i++;
        } while (i < kNumUnlockables);
        return id;
    }
    return 0;
}
