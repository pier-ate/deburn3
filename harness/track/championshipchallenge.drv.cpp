// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/track/championshipchallenge.cpp. The series task's slots are virtual; the vtable
// (0x3A962C) references them, so a CB3ChampionshipChallenge object is enough to keep them.
#include "track/series.h"
#include "game/racers.h"


CB3ChampionshipChallenge g_series;
volatile int g_sink;
// CB3ChampionshipChallenge::Abort is CRaceTaskBase::OnChallengeRestart, a virtual (thiscall without a pin; esc227).

extern "C" __declspec(dllexport) void HarnessEntry(CB3ChampionshipChallenge *s, int stage, bool undo)
{
    s->OnChallengeFinishDriving();
    s->Restart(undo);                   // 0x6b9bb: mov al,..; mov edx,..
    s->LoadStage(stage);                // 0x6b634
    s->OnEndOfChallenge();
}
