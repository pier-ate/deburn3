// Stand-ins for the callees of 0x9C360 COnlineScreen3ABE7C::Func_9C360 and 0x9E160 (p415_fron).
#include "core/inobject.h"
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "frontend/online/onlinefe.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/feheap.h"
#include "frontend/felist.h"
#include "frontend/menuflow.h"
#include "net/fesprites.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "render/graphicsmgr.h"

static void (*volatile g_e7Clob)();
static void (*volatile g_e7Clob2)();
static volatile int g_e7Sink[32];
static volatile float g_e7F[4];
static void *volatile g_e7Esc[8];
static CVec4 *volatile g_e7V16;

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[4])  // 0x00559F8C
CFeTextBoxParams g_feTextBoxParams;
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern const char g_lobbyRequestData[]; const char g_lobbyRequestData[4] = "";
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
CVec2 g_fe_4A30F8;
// esc312: re-escaped g_feFade.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_e7Escape[] = { g_fe_559F8C, &g_feFade.m_texDict.m_textureId, &g_graphicsManager.m_font, &g_feTextBoxParams,
                                &g_fe_46889C, g_menuFlowStorage, &g_feFade.m_strings.m_next };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4 (EBP frame, 8-aligned).
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_e7Sink[3] = style;
    g_e7Sink[4] = (int)this;
    g_e7Clob();
    g_e7Sink[5] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8 (`and esp,-16` frame).
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    CVec4 v16;
    v16.v = _mm_setzero_ps();
    g_e7V16 = &v16;
    g_e7Clob();
    m_style = (char)mode;
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall E7SinkFast(int a, int b) { g_e7Sink[9] = a + b; g_e7Clob2(); }
PIN_FUNC(E7SinkFast);
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    E7SinkFast(0, c);
    g_e7Sink[10] = a + b + (int)this;
    return true;
}
// 0xD3AF0: this=EDI (EBP frame, 8-aligned).
bool C_vt_003AB4A0::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_e7Sink[g_e7Sink[6]];
    g_e7Clob();
    p[0] = (int)m_0c;
    g_e7Clob();
    p[1] = (int)m_10;
    return true;
}
// 0xCD7F0: this=ECX (kept), calls out (EBP frame, 8-aligned).
struct CE7Pinned { __declspec(noinline) void Touch() { g_e7Sink[11] = (int)this; g_e7Clob(); } };
typedef void (CE7Pinned::*PFN_E7Touch)();
PIN_METHOD(CE7Pinned, Touch, PFN_E7Touch);
bool CB3OnScreenKeyboardComponent::Func_CD7F0() { ALIGN_NEED(); ((CE7Pinned *)this)->Touch(); g_e7Sink[12] = 1; return true; }
// 0xCA090 SetHelp: this=EAX, help=EBX, width=XMM0, list and b on the stack (EBP frame, 8-aligned).
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_e7F[0] = width;
    g_e7Sink[13] = (int)this + m_layer;
    int x = g_e7Sink[14] + 1;
    int y = g_e7Sink[14] + 2;
    g_e7Clob();
    g_e7Sink[15] = x + (int)list + b;
    g_e7Sink[16] = y + (int)help->text;
    g_e7Clob();
    g_e7Sink[17] = x + y + (int)help;
    return true;
}
// 0x1C6850 CFeTexDict::Alloc: the real body, a leaf.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (list->used) {
            block->next = list->used;
            list->used->prev = block;
        } else {
            block->next = 0;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}
// 0x1C2790 SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C (`and esp,-16` frame).
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_e7F[1] = height;
    XmmBusy6();
    g_e7F[2] = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    CVec4 v16;
    v16.v = _mm_setzero_ps();
    g_e7V16 = &v16;
    // esc121: every argument stored on its own (the sum form gave this=EAX; the game's is ESI).
    char *p = (char *)this;
    g_e7Clob();
    g_e7Sink[18] = p[8];
    g_e7Sink[19] = p[9];
    g_e7Sink[20] = p[10];
    g_e7Sink[21] = (int)pos;
    g_e7Sink[22] = (int)pivot;
    g_e7Sink[23] = (int)fade;
    g_e7Sink[24] = (int)text;
    g_e7Sink[25] = (int)params;
    g_e7Sink[26] = a;
    g_e7Sink[27] = b;
}
// 0xFAD30 SetupPanelEx: the real body.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_e7Sink[21] = (int)spr; }
#include "../../../src/net/net_004.cpp"
// esc153 (as sv36_05 in C_vt_003ABE54.help.cpp): another of SetupPanelEx's game callers writes a CVec2 in its
// own body (R11), so the game's SetupPanelEx takes `this` on the stack (`push eax` in 0x98E80/0x9C360).
static void *volatile g_e7AlignedPtr;
extern "C" __declspec(dllexport) void HarnessPanelAligned(CFeSpriteSetup *s, int n)
{
    CVec2 v((float)n, 2.0f);
    g_e7AlignedPtr = &v;
    s->SetupPanelEx(&v, &v, &v, n, 0);
}
// 0x1BC150 SelectRoom: this=ECX, id on the stack, ret 4.
int CLobbyClient::SelectRoom(int id)
{
    CONV_STACK(id);
    g_e7Sink[22] = id;
    g_e7Sink[24] = (int)this;           // esc177: the game passes this in ECX (0x9C65A, 0xA4BB2)
    g_e7Clob();
    return g_e7Sink[23];
}
// 0x1BB040 ListGamesRange: this=ECX, five stack arguments, ret 0x14 (a direct call in the game).
int CLobbyClient::ListGamesRange(int first, int count, int unused, LobbyGameListCb cb, void *ctx)
{
    CONV_STACK(first); CONV_STACK(count); CONV_STACK(unused); CONV_STACK(cb); CONV_STACK(ctx);
    g_e7Esc[0] = (void *)cb;
    g_e7Esc[1] = ctx;
    g_e7Sink[24] = first + count + unused;
    g_e7Clob();
    return g_e7Sink[25];
}
// esc357 tried: using this (it is virtual: ECX then) + PIN_METHOD: neutral (0x9C360 10, 0x9CB60 unchanged).
