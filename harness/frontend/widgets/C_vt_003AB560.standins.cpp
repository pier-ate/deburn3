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
// 0x1BDCD0 (this=ECX, name=EAX, out=ESI): the real body (src/cg1/online/online_007.cpp). esc162: the
// earlier opaque stand-in took `this` on the stack (the caller pushed &g_buddyClient).
int CBuddyClient::GetBuddyState(const char *name, int *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry != 0) {
        switch (BuddyRosterState(entry)) {
        case 0: *out = 0; return 0;
        case 1: *out = 1; return 0;
        case 2: *out = 2; return 0;
        case 3: *out = 3; return 0;
        case 4: *out = 4; return 0;
        case 5: *out = 5; return 0;
        }
    }
    return 5;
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


// Callees and globals of Func_BAB00 (0xBAB00) and Slot0 (0xBB320).
#include "frontend/fedraw.h"
#include "cg1/fenode.h"
#include "net/fesprites.h"
#include "frontend/C_vt_003AB5D8.h"
#include "game/eventrequest.h"
float g_fe_406780 = 544.0f, g_fe_406784 = 272.0f, g_fe_40678C = 272.0f, g_fe_406790 = 48.0f, g_fe_406794 = 112.0f;
__declspec(align(16)) char g_feCameraTarget[16];            // 0x557990
CVec4 g_feListColour;                                       // 0x557980
CFeUVRect g_feIconUVs[8];                                   // 0x5576B0
int g_46469C;                                               // 0x46469C
CFont *g_fontSmall;                                         // 0x4D6188
CCarSlots g_carSlots;                                       // 0x464018
void *volatile g_s560Esc3[] = { g_feCameraTarget, &g_feListColour, g_feIconUVs, &g_46469C, &g_fontSmall, &g_carSlots,
                                &g_fe_406780, &g_fe_406784, &g_fe_40678C, &g_fe_406790, &g_fe_406794 };
// 0x1C32C0: this on the stack, size=EAX, pivot=ECX, then data, anchor, colour on the stack (ret 0x10).
void CFeSpriteDef::SetupAnchoredRect(const CVec2 *pivot, const CVec2 *size, const void *data, const CVec2 *anchor, const CVec4 *colour)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_s560Sink[3] = (int)size;
    g_s560Sink[4] = (int)pivot;
    CVec2 al(1.0f, 2.0f);
    g_s560Sink[5] = (int)&al;
    g_s560Sink[6] = (int)data;
    g_s560Sink[7] = (int)anchor;
    g_s560Sink[8] = (int)colour;
    g_s560Sink[9] = (int)this;
    g_s560Clob();
}
// Draw callbacks stored in the cell table (their addresses only).
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { ASM_OPAQUE(); g_s560Sink[27] = a + b; }
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data) { ASM_OPAQUE(); g_s560Sink[1] = (int)out + (int)data; }
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *, const CVec2 *, unsigned short *, const CFeIconXform *, CFeStyledCell *) { ASM_OPAQUE(); g_s560Sink[2] = 1; }
void FeDrawCellText(CVec2 *out, int, CFeStyledCell *) { ASM_OPAQUE(); g_s560Sink[3] = (int)out; }
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_s560Sink[10] = (int)spr + (int)ctx; }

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
