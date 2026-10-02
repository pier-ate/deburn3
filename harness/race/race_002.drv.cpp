// Harness driver for src/race/race_002.cpp: call sites shaped like the originals.
#include "race/playerflow.h"
#include "race/placement.h"
#include "game/raceobj.h"
#include "../common/conv.h"

// Stand-ins for globals owned by other TUs.
CRaceObj g_race;                        // 0x004A71A0
bool     g_paused;                      // 0x004A4B90
// g_race's address is taken in the game, so g_race.b2E21E aliases pointer stores (otherwise
// the m_33 store would be hoisted above the flag store).
CRaceObj *volatile g_racePin = &g_race;
volatile int g_sink;
static void (*volatile g_fp)();
volatile float g_fsink;

struct CCamBehaviour
{
    char        pad[8];
    CPlacement *placement;              // +0x08
};

// 0x168091 / 0x1680fa: lea ecx,[esi+0x18]; call  (esi = the flow passed as message context)
// 0x15da5d: mov eax,[esi+8]; lea edx,[esp+0x90]; push edx; call; then m * carMatrix
extern "C" __declspec(dllexport) void HarnessEntry(int msg, CPlayerFlow *flow, CCamBehaviour *b)
{
    if (msg == 13) {
        g_sink = 13;
        flow->m_part.Reset();
    } else if (msg == 14) {
        flow->m_flags = 0;
        flow->m_part.Reset();
        g_sink = flow->m_index;
    } else {
        CMatrix m = b->placement->GetMatrix();
        g_fsink = m.row[3].x + m.row[0].y;
    }
}
