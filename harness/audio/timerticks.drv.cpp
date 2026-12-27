// Harness driver for src/audio/timerticks.cpp.
#include "core/inobject.h"
#include "sfxplayer.standins.h"
#include "game/raceobj.h"
#include "game/racers.h"

// Only the address of the rules object is used; a plain stand-in type keeps the 67-slot vtable
// out of the case.
class CB3StageLogic { public: int pad[4]; };
#define g_lapEliminatorLogic IN_OBJECT(g_game, 0x2da38, CB3StageLogic *)  // 0x004D4BD8
CB3Game g_game;
void *volatile harness_escape_race[] = {&g_game, &g_raceState, &g_lapEliminatorLogic};

// 0x17310 CB3Game::IsCrashMode (this=EAX, ret AL): the mode is kept in ESI across its
// virtual calls (as in harness/hud/hud_standins.h).
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsCrashMode()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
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

float g_left;
int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CSfxPlayer *p)
{
    g_sfx.PlayTimerTick(0.9f);          // 0x543EA: push 0x3F666666; mov esi,0x411560
    g_sfx.PlayCountdownTick5(g_left);   // 0x52286: mov edi,0x411560
    p->PlayCountdownTick10(g_left);     // 0x14024F: mov edi,ebp
    g_sink++;
}
