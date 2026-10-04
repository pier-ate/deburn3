// Stand-ins for src/frontend/widgets/C_vt_003AB560.cpp: CInput menu reads (this=EDX), the sound
// player, the buddy library (non-LTCG) and the list helper.
#include <string.h>
#include "frontend/C_vt_003AB560.h"
#include "cg1/buddyclient.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_s560Clob)();
static volatile int g_s560Sink[32];
static void *volatile g_s560Esc[8];

CRaceObj g_race;
CSfxPlayer g_sfx;
CBuddyClient g_buddyClient;
float g_fe_406788 = 536.0f;
void *volatile g_s560Globals[] = { &g_race, &g_sfx, &g_buddyClient, &g_fe_406788 };

static void __fastcall MenuSink560(int a, int b) { g_s560Sink[20] = a + b; g_s560Clob(); }
PIN_FUNC(MenuSink560);
bool CInput::MenuUp(char player) { g_s560Sink[16] = player; MenuSink560(2, (int)this); return g_s560Sink[18] != 0; }
bool CInput::MenuDown(char player) { g_s560Sink[16] = player; MenuSink560(3, (int)this); return g_s560Sink[19] != 0; }

// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_s560Clob(); }
// 0xCBDC0 (this=EAX).
bool CFeListPos::Next() { g_s560Sink[1] = pos; g_s560Clob(); return g_s560Sink[2] != 0; }
bool CFeListPos::Prev() { g_s560Sink[3] = pos; g_s560Clob(); return g_s560Sink[4] != 0; }
// 0xBBB90 (this=EDI, arg on the stack, ret 4).
void C_vt_003AB560::Func_BBB90(int arg)
{
    CONV_STACK(arg);
    int v = g_s560Sink[21];
    g_s560Sink[5] = arg;
    g_s560Clob();
    g_s560Sink[6] = m_layer + v;
    g_s560Sink[7] = m_active + v;
    g_s560Sink[22] = v * v;
}


// 0x1C3380 / 0x1C34A0 text metrics (render2d_005): both hold an 8-aligned frame in the game.
// 0x1C3380: text and out on the stack, index=EDI, ret 8; returns out.
CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    CONV_STACK(out);
    ALIGN_NEED();
    g_s560Sink[10] = index;
    g_s560Clob();
    g_s560Sink[11] = index;
    out->x = (float)g_s560Sink[12];
    out->y = (float)g_s560Sink[13];
    return out;
}
// 0x1C34A0: out=EAX, index=EDX, text on the stack, ret 4; returns out.
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_s560Sink[14] <<= g_s560Sink[15];  // busy ECX: index takes EDX
    g_s560Sink[17] = index;
    out->x = (float)index;
    out->y = (float)g_s560Sink[18];
    return out;
}
