// p245: callee and global stand-ins for CB3OfflineRoadRageLogic::Update (0x25050). The music player methods come from
// the front end's stand-ins (shaped like the originals).
#define OWN_g_slotCars            // (b6x) config/inobject_keep.txt
#include "../frontend/flow/training.music.cpp"
#include "core/conv.h"
#include "common/align.h"
#include "game/input.h"
#include "gamemodes/onlinemodeglobals.h"
#include "game/gameobj.h"
#include "input/options.h"
#include "app/racetask.h"

static void (*volatile g_fpV)();
static volatile int g_sinkV;

// g_eventMusicFadeScale comes from training.music.cpp (m18)
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_eventMusicFadeScale
// esc312: re-escaped g_musicSongFlags, g_entityClockFlag (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_v02Esc[] = { &g_player1Active, &g_musicPlayer, &g_musicSongFlags }; // esc315: g_entityClockFlag is now g_raceClock.m_running, escaped with g_raceClock in crashmode.drv.cpp

// 0x154110: mode=EAX, this=ECX.
void CMusicPlayer::SetModeOol(int mode)
{
    g_sinkV = mode;
    g_sinkV <<= (int)this;
    g_fpV();
}
// 0x23DE0: no arguments.
void UpdateCarDamage() { ALIGN_NEED(); g_fpV(); g_sinkV = 3; }
// 0x1935F0: progress=EAX (an aligned frame in the original).
void ScoreUpdate(CRaceProgress *progress)
{
    ALIGN_NEED();
    g_sinkV = (int)progress;
    g_fpV();
}
// 0x179D0: player=AL, edge=BL, this=ESI.
bool CInput::StartButtonPressed(bool edge, char player)
{
    g_sinkV = player;
    g_fpV();
    g_sinkV = (int)edge + *(int *)this;
    acceptPad = (char)edge;
    return g_sinkV != 0;
}
