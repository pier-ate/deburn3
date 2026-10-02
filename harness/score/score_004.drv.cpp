// Harness driver for src/score/score_004.cpp.
#include "score/combo.h"
#include "common/conv.h"
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#include "gamemodes/moderules.standins.h"

static void (*volatile g_fp)();
CRaceObj g_race;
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
