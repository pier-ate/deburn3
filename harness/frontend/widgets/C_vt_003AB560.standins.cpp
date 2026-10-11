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
// Callees of the real 0xBBB90 (src/frontend/widgets/C_vt_003AB560.cpp).
#include "core/textbank.h"
#include "cg1/unicode.h"
#include "frontend/screenmgr.h"
CTextBank *g_textBank;
CVec4 g_feColourHighlight;              // 0x5578A0
CVec4 g_feColourSelected;               // 0x557890
CFeFade g_feFade;                       // 0x557880
void *volatile g_s560Esc2[] = { &g_textBank };
// 0x1BDCD0 (this=ECX, name=EAX, out=ESI).
int CBuddyClient::GetBuddyState(const char *name, int *out)
{
    g_s560Sink[22] = *name + (int)this;
    g_s560Clob();
    *out = g_s560Sink[23];
    *out += g_s560Sink[25];
    return g_s560Sink[24];
}
// 0x141010 (channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18).
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s560Sink[26] = channel;
    g_s560Clob();
    g_s560Sink[27] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x1B2C60 (dst=EAX, src=EDX, size on the stack).
static void __fastcall Utf8Sink560(int a, const char *src) { g_s560Sink[28] = *src + a; }
PIN_FUNC(Utf8Sink560);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_s560Esc[0] = dst;
    Utf8Sink560(1, src);
    g_s560Clob();
    g_s560Sink[29] = size;
}
// 0x1C4A60 (sprite=ESI, 8-aligned frame).
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr) { ALIGN_NEED(); g_s560Clob(); spr->m_28 = 0; g_s560Clob(); spr->m_2C = 0; }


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
