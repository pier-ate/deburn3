// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB538.cpp.
#include "frontend/widgetmgr.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "cg1/unicode.h"
#include "render/eatrax.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "game/raceobj.h"
#include "gamemodes/savestate.h"
#include "score/scoremessage.h"
#include "cg1/fenode.h"

static void (*volatile g_clob)();
static volatile int g_sink[16];
static volatile float g_fsink[16];
static void *volatile g_crtEsc[8];

CTextBank *g_textBank;
CFont     *g_font;
CFeFade    g_feFade;
char       g_feCameraTarget[16];
CSaveGame  g_saveGame;
void *volatile g_esc538[] = { &g_feFade, g_feCameraTarget, &g_saveGame, &g_textBank, &g_font };
// esc588: &g_font escaped (the game reloads g_font after every inline Alloc in 0xD0890's item loop: 106 -> 29;
// 0xD2020 1318 -> 1323)

// 0xD0890: the real body now lives in src (p560); its callees are unresolved (/FORCE).
// 0x1C68C0 CFeTexDict::Free: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body.
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    ALIGN_NEED();   // esc676: the game's 0x1C68C0 shows no aligned frame, but Release 0xD1440 needs a W callee (0 -> 19 without)
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &(*(CFeHeapLayer **)((char *)this + 0x2C))[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    list->heap->freeList = block;
}
CFeTexDict g_feTexDict;
float g_fe_407C58 = 513.0f;
float g_fe_571074;
int   g_fe_5710B0;
float g_fe_5710B8;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5710B8, g_fe_5710B0, g_fe_571074
void *volatile g_esc538c[] = { &g_feTexDict.m_layers, &g_widgetMgr.m_w49D0.m_active };
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
struct CPinnedD { void Touch(); };
void CPinnedD::Touch() { g_sink[12] = (int)this; g_clob(); }
// 0xED140 CB3TableComponent::Func_ED140: this=ECX, calls out.
void CB3TableComponent::Func_ED140() { g_sink[12] <<= (int)this; g_clob(); }
// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_fsink[0] = height;
    XmmBusy6();
    g_fsink[1] = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_crtEsc[4] = (void *)pos;
    g_crtEsc[5] = (void *)pivot;
    char *p = (char *)this;
    g_sink[10] = p[8];
    // esc588: the game's write set xmm0-5/eax/ecx/edx (was g_clob(): 0xD0890 keeps 0.5 in XMM7 across this call,
    // 59 -> 35). The `xor eax,eax` is needed: without it this stand-in takes `this` in EAX, not ESI, and
    // 0xD1660 (MATCH -> 27), 0xD1E10 (13 -> 66) and 0xD0890 (-> 324) fall apart.
    XmmBusy6(); __asm { xor eax, eax } __asm { xor ecx, ecx } __asm { xor edx, edx }
    g_sink[14] = p[10];
    g_sink[11] = p[9];
    g_crtEsc[0] = (void *)fade;
    g_crtEsc[1] = (void *)text;
    g_crtEsc[2] = (void *)params;
    g_sink[9] = a + b;
}

// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
// esc588: 0x1C0F50 HudFontTextWidth (font=EDI, text=EDX, ret XMM0): called from Func_D0890's inline
// SetupFontText copy; the real body (render2d_005).
float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
    __asm xorps xmm3, xmm3
}

// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention (width=XMM1, pivot=ECX, anchor=EDX).
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink[4] = (int)spr; }
void *volatile g_pinDraw = (void *)&DrawFeMenuText;

// CRT / string library stand-ins (non-LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_crtEsc[1] = buf;
    g_crtEsc[2] = (void *)fmt;
    g_clob();
    buf[0] = 0;
    return g_sink[5];
}
PIN_FUNC(sprintf);
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_sink[6] += *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_crtEsc[3] = dst;
    Utf8Sink(1, src);
    g_clob();
    g_sink[6] += size;
}

CB3Game g_game;
void *volatile g_esc538b[] = { &g_game };
// 0xD2020: the real body is built from src since esc489 (its callees: C_vt_003AB538.callees.cpp).


// Stand-ins for 0xD19F0: the save device / save game / FormatInt callees and their globals.
CSaveDevice g_saveDevice;
SGameOptions g_options;
void *g_feCurrentScreen;
int g_saveSpaceNeeded;          // 0x44CB14
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
// esc312: re-escaped g_feCurrentScreen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc567 (tools/escprune.py): &g_saveSpaceNeeded no longer escaped: 0xD19F0 382 -> 380, no MATCH lost.
void *volatile g_esc538d[] = { &g_saveDevice, &g_options, &g_feCurrentScreen };
// 0x1B4520: this in ECX, root in EAX.
int CSaveDevice::CountSaves(const char *root)
{
    g_sink[3] = (int)root << (int)this;
    g_clob();
    return g_sink[3];
}
// 0x18510 CSaveGame::Validate: this=ECX, slot=EAX, returns int.
int CSaveGame::Validate(int slot)
{
    g_sink[5] = slot << (int)this;
    g_clob();
    return g_sink[5];
}
// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    g_sink[6] = *value;
    g_clob();
    g_sink[7] = (int)dst + (int)fmt;
}

CB3MessageBoxComponent g_w538;

int  NewestSaveSlot();
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b, const unsigned *c);
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b);

__declspec(noinline) void CallD1830(CB3MessageBoxComponent *w, int index)
{
    w->Func_D1830(false, index, 320.0f);
    w->Func_D1830(true, index, 320.0f);
}

// The formatters must not sit below an aligned frame: called from a function holding the aligned
// CVec2 (even through a noinline helper), the alignment mode re-homes WStrFormat's EBX argument on
// the stack (R7a; esc4). The widget calls keep their aligned caller.
__declspec(noinline) void CallFormatters(UTF16 *dst, const UTF16 *fmt, unsigned *x, unsigned *y, unsigned *z)
{
    FormatThreeNumbers(x, dst, fmt, y, z);
    FormatTwoNumbers(x, dst, fmt, y);
}

__declspec(noinline) int CallWidget(int index, float t)
{
    CVec2 aligned(1.0f, 2.0f);
    g_crtEsc[6] = &aligned;
    CB3MessageBoxComponent *w = &g_w538;
    CallD1830(w, index);
    g_sink[15] = w->Func_D1660(0, 1);
    w->Func_D1930(t);
    ((CFeWidget *)w)->Slot0((int)*(int *)&t);    // p564: the real Slot0 (dt bits on the stack)
    g_sink[14] = w->Func_D19F0(index);
    CVec2 r = w->Func_D1E10(g_textBank->strings[1], index);
    g_fsink[0] = r.x + r.y;
    w->Release();
    return NewestSaveSlot();
}

// esc158: the game calls Release directly on global widgets (`mov ecx, <global>; call 0xD1440`, 60 sites,
// e.g. 0x6463E, 0x686FF); two distinct direct callers like those.
CB3MessageBoxComponent g_w538b;
// esc160: the callers are aligned and pad for Release (alignscan --callers: pad=yes), so ReleaseIfShown is
// NEED (a W leaf) and called from a provider.
__declspec(noinline) void ReleaseIfShown()
{
    if (g_sink[13])
        g_w538.CB3MessageBoxComponent::Release();
    AlignNeedLeaf0();
}
__declspec(noinline) void ReleaseProvider()
{
    ALIGN_PROVIDER();
    ReleaseIfShown();
}

// esc588: the game calls Func_D0890 from 58 unaligned sites with a constant `this` in EBX and the flag in CL
// (`mov ebx, 0x556820; xor cl, cl`, e.g. 0x68A88, 0x70040) and through the wrapper Func_D0860. Called from the
// aligned CallWidget (a CVec2 local), D0890 took `this` on the stack (R7d); these unaligned sites give EBX.
__declspec(noinline) void CallMsgBox(int textId, int index)
{
    g_w538.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    g_w538b.Func_D0890(false, 1, g_textBank->strings[textId], 1, 0);
}
// esc590: the game's only D0860 caller (0x7F6EE in 0x7F1E0) is aligned and D0860 pads (`push ecx`) for
// Func_D0890 (a W): call it from a NEED helper under a provider, like ReleaseIfShown, with the game's
// constant arguments (`mov edx,0x8bd; push 1; push 1; push ebx; push ebx`). textId/index are unused here.
__declspec(noinline) void CallD0860(int textId, int index)
{
    g_w538.Func_D0860(0x8BD, 1, 1, false, 0);
    AlignNeedLeaf0();
}
__declspec(noinline) void CallD0860Provider(int textId, int index)
{
    ALIGN_PROVIDER();
    CallD0860(textId, index);
}

extern "C" __declspec(dllexport) int HarnessEntry(int index, float t, UTF16 *dst, const UTF16 *fmt,
                                                  unsigned *x, unsigned *y, unsigned *z)
{
    CallMsgBox(0x8bd, index);
    CallD0860Provider(0x8bd, index);
    ReleaseProvider();
    int slot = CallWidget(index, t);
    CallFormatters(dst, fmt, x, y, z);
    return slot;
}
