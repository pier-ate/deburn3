// Stand-ins and data for C_vt_003ABFBC::Slot0 (0x7AF50) in src/frontend/screens/awarddebug.cpp.
#include "frontend/p17_fe.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "game/savegame.h"
#include "common/conv.h"
#include "common/pin.h"
#include "game/raceobj.h"

static void (*volatile g_s0Clob)();
static volatile int g_s0Sink[8];
COnlinePlayerInput g_onlinePlayers[8];
signed char g_onlineActivePlayer;
int g_fe_557A6C;
int g_fe_557A68;
float g_fe_557838;
bool g_fe_4A1D44;
CSfxPlayer g_sfx;
CB3Game g_game;                 // 0x004A71A0 (Slot0 reads g_game.input.m_b38)
void *volatile g_s0Escape[] = { &g_onlinePlayers, &g_onlineActivePlayer, &g_fe_557A6C, &g_fe_557A68,
                                &g_fe_557838, &g_fe_4A1D44, &g_sfx, &g_game };

// 0x1BFD0: record=EAX (kept), calls out.
void Profile_1BFD0(SProfileRecord *record)
{
    ASM_OPAQUE();
    g_s0Sink[0] = (int)record;
    g_s0Clob();
}
// 0x1C1D0: record=EDX.
static void __fastcall S0Sink(int a, SProfileRecord *rec) { g_s0Sink[2] = a + (int)rec; g_s0Clob(); }
PIN_FUNC(S0Sink);
void Profile_1C1D0(SProfileRecord *record)
{
    S0Sink(0, record);
}
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[4] = channel;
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
