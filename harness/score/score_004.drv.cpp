// Harness driver for src/score/score_004.cpp.
#include "score/combo.h"
#include "common/conv.h"
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#include "gamemodes/moderules.standins.h"

static void (*volatile g_fp)();
CB3Game g_game;
const SScoreEventInfo g_scoreEvents[SCOREEVENT_NONE] = { { 1, 25, 0, 0 } };

#include "score/replay.standins.h"

struct CPlayerView { char pad[0x13f4]; CRacer *racer; };

extern "C" __declspec(dllexport) void HarnessEntry(CRacer *racer, int event, int k)
{
    // 0x29E68: push esi; lea esi,[edi+0x11f4]; call
    ((CScoreCombo *)((char *)racer + 0x11F4))->PostAwardC3();
    // 0x17BF8E: tail jump, ecx = racer+0x11f4, eax = event
    if (k)
        ((CScoreCombo *)((char *)racer + 0x11F4))->ScoreEvent(event);
    // 0x27642: esi = [edi+0x13f4]+0x11f4; edi = 0x90
    ((CScoreCombo *)((char *)((CPlayerView *)racer)->racer + 0x11F4))->Post(0x90, 0, -1, false);
}

// ---- the driver of score_005.cpp before the merge (tools/filemerge.py) ----
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry_score_005(char *p, int type)
{
    // 0x25E4B: eax = type; lea esi,[edi+0x78]; xor ecx,ecx; call
    ((CScoreCombo *)(p + 0x78))->PostAward(type, 0);
    g_sink = type;
    // keep Post out of line elsewhere (19 callers in the game)
    ((CScoreCombo *)(p + 0x100))->Post(0x90, type, -1, false);
}

// ---- the driver of score_006.cpp before the merge (tools/filemerge.py) ----
// 0x18f4f9: lea eax,[ebx+0x11f4]; call
extern "C" __declspec(dllexport) void HarnessEntry_score_006(char *racer)
{
    g_sink = ((CScoreCombo *)(racer + 0x11F4))->CurrentEvent();
}
