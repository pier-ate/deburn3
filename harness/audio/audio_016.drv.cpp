// Harness driver for src/audio/audio_016.cpp.
#include "soundcore.standins.h"
#include "audio/trackaudio.h"
#include "game/raceobj.h"

CTrackAudio g_trackAudio;
CRaceObj g_race;
void *volatile harness_escape_ta[] = {&g_trackAudio, &g_race};

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL), as in harness/hud/hud_standins.h.
int (*volatile g_replayModeSlot)(void *mode);
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    if (g_replayModeSlot(m) == 4)
        return true;
    if (g_replayModeSlot(m) == 5)
        return true;
    return false;
}

struct CTrackAudioOwnerView { CTrackAudio *audio; };
int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CCarEntity *car, CTrackAudio *ta)
{
    g_trackAudio.AddCarAlarm(car);      // 0x1235E8: push edi; push 0x40F270
    ta->UpdateCarAlarms();              // 0x14CC70: mov esi,ebx
    g_sink++;
}
