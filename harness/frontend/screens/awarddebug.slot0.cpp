// Stand-ins and data for CB3MyBurnoutDevelopmentPage::Update (0x7AF50) in src/frontend/screens/awarddebug.cpp.
#include "frontend/flowviews.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/online/lobbypage.h"
#include "audio/sfxplayer.h"
#include "game/savegame.h"
#include "common/conv.h"
#include "common/pin.h"
#include "game/b3game.h"

static void (*volatile g_s0Clob)();
static volatile int g_s0Sink[8];
float g_feFadeDuration;
bool g_showAllAwards;
CB3Game g_game;                 // 0x004A71A0 (Slot0 reads g_game.input.m_b38)
void *volatile g_s0Escape[] = { &g_pads, &g_padOfPlayer1, &g_frontEndShared.m_pad, &g_frontEndShared.m_result,
                                &g_feFadeDuration, &g_showAllAwards, &g_sfx, &g_game };

// 0x1BFD0: record=EAX (kept), calls out.
void UnlockEverything(SProfileRecord *record)
{
    ASM_OPAQUE();
    g_s0Sink[0] = (int)record;
    g_s0Clob();
}
// 0x1C1D0: record=EDX.
static void __fastcall S0Sink(int a, SProfileRecord *rec) { g_s0Sink[2] = a + (int)rec; g_s0Clob(); }
PIN_FUNC(S0Sink);
void LockEverything(SProfileRecord *record)
{
    S0Sink(0, record);
}
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[4] = (int)bank;
    g_s0Clob();
    g_s0Sink[5] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0xCBDC0 CFeListPos::Next (this=EAX): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
