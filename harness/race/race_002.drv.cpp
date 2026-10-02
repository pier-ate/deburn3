// Harness driver for src/race/race_002.cpp: call sites shaped like the originals.
#include "race/playerflow.h"
#include "race/placement.h"
#include "game/raceobj.h"
#include "../common/conv.h"

// Stand-ins for globals owned by other TUs.
CRaceObj g_race;                        // 0x004A71A0
bool     g_paused;                      // 0x004A4B90
bool     g_race2E21E;                   // 0x004D53BE (a g_race member in the game)
// Globals whose address is never taken don't alias pointer stores in VC 7.1, so the m_33 store
// would be hoisted above the flag store. In the game it's a member of g_race (address taken).
bool *volatile g_race2E21EPin = &g_race2E21E;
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
