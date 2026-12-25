// Stand-ins for the callees of COnlineScreen3AC094::Slot0 (0xAE320), p472_fe.
#include "frontend/online/screens_C_vt_003AC094.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/widgetmgr.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_LIST_NEXT
#define ONL_LIST_PREV
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_REL_AB558
#include "online_standins.h"

COnlinePlayerInput g_onlinePlayers[2];      // 0x4AE724
signed char g_onlineActivePlayer;           // 0x4AED45
extern float g_fe_56F20C;                          // 0x56F20C

// 0x17810/0x17850/0x17890: this=EDX, player=AL, returns AL.
static void __fastcall S0MenuSink(int a, int b) { g_onlSink[21] = a + b; g_onlClob(); }
PIN_FUNC(S0MenuSink);
bool CInput::MenuBack(char player) { g_onlSink[22] = player; S0MenuSink(1, (int)this); return g_onlSink[23] != 0; }
bool CInput::MenuUp(char player) { g_onlSink[22] = player; S0MenuSink(2, (int)this); return g_onlSink[24] != 0; }
bool CInput::MenuDown(char player) { g_onlSink[22] = player; S0MenuSink(3, (int)this); return g_onlSink[25] != 0; }
// 0x141400 CSfxPlayer::Func_141400: this=EAX; calls out (Play).
void CSfxPlayer::Func_141400() { g_onlSink[26] = (int)this; g_onlClob(); }

// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_onlSink[27] = a + b + c;
    g_onlClob();
    g_onlSink[28] = ((volatile int *)this)[1];
    g_onlSink[29] = ((volatile int *)this)[2];
}
// 0xF0E70 CB3VSelectComponent::SetupDefault: this=ESI, items=ECX, list=EDX, width on the stack, ret 4.
void CB3VSelectComponent::SetupDefault(CFeListPos *list, CMenuItem *items, float width)
{
    CONV_STACK(width);
    OnlFast((int)items, (int)list);
    g_onlClob();
    g_onlSink[2] = (int)width;
    g_onlSink[0] = ((volatile int *)this)[1];
    g_onlSink[1] = ((volatile int *)this)[2];
}
// Callees of COnlineScreen3AC094::Func_AE800 (0xAE800, p491_fe).
#include "../../../src/cg1/valuedb/valuedb_001.cpp"      // CgsIDToString 0x1AECC0 (buf=EDI)
#include "frontend/C_vt_003ABEE4.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "frontend/fedraw.h"
#include "frontend/fesprite.h"
#include "track/texdict.h"
#include "common/align.h"
static volatile int g_aeSink[16];
static void (*volatile g_aeClob)();
#include "camera/cartables.h"
extern const CgsID g_carIds[67] = { 1 };    // 0x39FC90
extern float g_fe_56F208;  extern float g_fe_56F1F4;        // 0x56F208, 0x56F1F4
char g_feCameraTarget[16];              // 0x557990
CFont *g_font;                          // 0x4D6180
CTexDict *g_feTextures;                 // 0x4D41D0
// i4o: escaped: Func_AE800 (0xAE800) loads it only after the icon's stores (42 -> MATCH).
void *volatile g_s0TexEscape[] = { &g_feTextures };
// Address-only draw callbacks (0x1C4030, 0x1C4950, 0x1C4320, 0x1C4A00).
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell) { g_aeSink[0] = 1; g_aeClob(); }
void FeTextCellSize(CVec2 *out, int unused, CFeTextCell *cell) { g_aeSink[1] = (int)out + unused + (int)cell; g_aeClob(); }
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { g_aeSink[2] = (int)pos + (int)size + a + b + (int)row; g_aeClob(); }
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data) { g_aeSink[3] = (int)out + unused + (int)data; g_aeClob(); }
// 0x7CC90 FormatTextArgs: args=EAX, out/format/rest on the stack, caller-pop.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest)
{
    CONV_STACK(out);
    CONV_STACK(format);
    CONV_STACK(rest);
    g_aeSink[4] = *args + *rest;
    g_aeClob();
    g_aeSink[5] = (int)out + (int)format;
}
// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack (ret 4).
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_aeSink[6] = (int)name;
    g_aeClob();
    g_aeSink[7] = count;
    return entries[g_aeSink[7]].tex;
}
// 0xECE60: this on the stack, list=EAX, four more on the stack, ret 0x18 (an 8-aligned frame).
bool CB3TableComponent::Func_ECE60(const void *list, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int rows, CFeSpriteDef **sprites)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(rows);
    CONV_STACK(sprites);
    ALIGN_NEED();
    g_aeSink[8] = (int)list;
    g_aeClob();
    g_aeSink[9] = (int)anchor + (int)pivot + (int)size + rows + (int)sprites;
    return true;
}
