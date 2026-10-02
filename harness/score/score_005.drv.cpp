// Harness driver for src/score/score_005.cpp.
#include "score/combo.h"
#include "common/conv.h"
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#include "gamemodes/moderules.standins.h"
#include "score/replay.standins.h"

CRaceObj g_race;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(char *p, int type)
{
    // 0x25E4B: eax = type; lea esi,[edi+0x78]; xor ecx,ecx; call
    ((CScoreCombo *)(p + 0x78))->PostAward(type, 0);
    g_sink = type;
    // keep Post out of line elsewhere (19 callers in the game)
    ((CScoreCombo *)(p + 0x100))->Post(0x90, type, -1, false);
}
