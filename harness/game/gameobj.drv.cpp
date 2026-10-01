// Harness driver for src/game/gameobj.cpp: call sites shaped like the originals.
#include "game/raceobj.h"

// Stand-ins for globals owned by other (not yet decompiled) TUs.
bool   g_paused;
CLink  g_special;
CFeLoader g_feLoader;
// CLink's virtuals (g_special needs its vtable).
void CLink::V00() {}
void CLink::V01() { pad004[1] = 1; }
void CLink::V02() { pad004[2] = 2; }
void CLink::V03() { pad004[3] = 3; }
void CLink::V04() { pad004[4] = 4; }
void CLink::V05() { pad004[5] = 5; }
int  CLink::GetLapCount() { return pad004[6]; }

extern "C" __declspec(dllexport) int HarnessEntry()
{
    int r = g_race.Check2d0();          // e.g. 0x16aaf: mov eax,0x4a71a0; call; result used as int
    g_race.Set2f0(&g_feLoader);            // push 0x4d4008; mov eax,0x4a71a0; call
    if (g_race.Is370())                 // result tested with test al,al
        r++;
    if (g_race.Is390())                 // 0x261f6: call; test al,al; je
        r++;
    return r;
}
