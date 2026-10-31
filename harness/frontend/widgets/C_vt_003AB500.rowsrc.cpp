// Data and callees of 0xE4E10 FeFindRowSource that the rest of the unit's harness doesn't define.
#include "core/defs.h"
#include "game/savegame.h"
#include "profile/records.h"

SGameProgress g_progress;               // 0x0044D680
CgsID g_45B9B0;                         // 0x0045B9B0 the track of the race
CgsID g_44D678;                         // 0x0044D678 the car of the race
extern const unsigned short g_3EBDA0[] = { L'-', 0 };   // 0x003EBDA0
void *volatile g_rowSrcEscape[] = { &g_progress, &g_45B9B0, &g_44D678 };

// 0x1EB00 (profile_002): the real body; the game passes table=ECX, player=EDX.
__declspec(noinline) bool HasResultFor(const SResultTable *table, int player)
{
    for (int i = 0; i < 5; i++) {
        if (table->rows[i].player == player)
            return true;
    }
    return false;
}
