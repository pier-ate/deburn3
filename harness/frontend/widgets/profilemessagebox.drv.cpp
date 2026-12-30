// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/profilemessagebox.cpp.
#include "frontend/widgetmgr.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"
extern const float g_k3A7964 = 30.0f;
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "cg1/unicode.h"
#include "render/eatrax.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "game/b3game.h"
#include "gamemodes/savestate.h"
#include "score/crashmessage.h"
#include "cg1/fenode.h"

static void (*volatile g_clob)();
static volatile int g_sink[16];
static volatile float g_fsink[16];
static void *volatile g_crtEsc[8];

CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
CSaveGame  g_saveGame;
void *volatile g_esc538[] = { &g_frontEndShared, &g_frontEndShared.m_white, &g_saveGame, &g_textBank, &g_graphicsManager.m_font };
// esc588: &g_graphicsManager.m_font escaped (the game reloads g_graphicsManager.m_font after every inline Alloc in 0xD0890's item loop: 106 -> 29;
// 0xD2020 1318 -> 1323)

// 0xD0890: the real body now lives in src (p560); its callees are unresolved (/FORCE).
// 0x1C68C0 CFeSpritePool::Free: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    // f41e: no ALIGN_NEED here (the game's 0x1C68C0 is not W); Release 0xD1440 carries CONV_ALIGN_NEED itself.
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


extern int g_fe_5710B0;

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5710B8, g_fe_5710B0, g_fe_571074
void *volatile g_esc538c[] = { &g_frontEndShared.m_spritePool.m_layers, &g_widgetMgr.m_table.m_active };
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
struct CPinnedD { void Touch(); };
void CPinnedD::Touch() { g_sink[12] = (int)this; g_clob(); }
// 0xED140 CB3TableComponent::DoRelease: this=ECX, calls out.
void CB3TableComponent::DoRelease() { g_sink[12] <<= (int)this; g_clob(); }
// 0x1C2790 CFeSpriteDef::SetupTextBox: the real sprites.cpp body, from profilemessagebox.r2d5.cpp (esc678; was
// the esc588 clobber-set stand-in).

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
// esc588: 0x1C0F50 HudFontTextWidth (font=EDI, text=EDX, ret XMM0): called from Open's inline
// SetupFontText copy; the real body (render2d/sprites).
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
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&drawData = 1.0f / w;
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
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/frontend/render/barsprite.cpp"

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
// 0xD2020: the real body is built from src since esc489 (its callees: profilemessagebox.callees.cpp).


// Stand-ins for 0xD19F0: the save device / save game / FormatInt callees and their globals.
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// i8x: &g_saveJob.m_clustersNeeded escaped again (esc567 had dropped it on an older draft): the link exports it, and 0xD19F0 then
// scores the link's 10 here as well (30 without; found with grow.py on the link's own objects).
void *volatile g_esc538d[] = { &g_saveDevice, &g_options, &g_frontEndShared.m_screen, &g_saveJob.m_clustersNeeded };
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

CB3ProfileMessageBoxComponent g_w538;

int  NewestSaveSlot();
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b, const unsigned *c);
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b);

__declspec(noinline) void CallD1830(CB3ProfileMessageBoxComponent *w, int index)
{
    w->LayoutLabel(false, index, 320.0f);
    w->LayoutLabel(true, index, 320.0f);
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
    CB3ProfileMessageBoxComponent *w = &g_w538;
    CallD1830(w, index);
    g_sink[15] = w->GetAnswer(0, 1);
    w->MoveBar(t);
    ((CFeWidget *)w)->UpdateFrame((int)*(int *)&t);    // p564: the real UpdateFrame (dt bits on the stack)
    g_sink[14] = w->FillItems(index);
    CVec2 r = w->PanelSize(g_textBank->strings[1], index);
    g_fsink[0] = r.x + r.y;
    w->Release();
    return NewestSaveSlot();
}

// esc158: the game calls Release directly on global widgets (`mov ecx, <global>; call 0xD1440`, 60 sites,
// e.g. 0x6463E, 0x686FF); two distinct direct callers like those.
CB3ProfileMessageBoxComponent g_w538b;
// esc160: the callers are aligned and pad for Release (alignscan --callers: pad=yes), so ReleaseIfShown is
// NEED (a W leaf) and called from a provider.
__declspec(noinline) void ReleaseIfShown()
{
    if (g_sink[13])
        g_w538.CB3ProfileMessageBoxComponent::Release();
    AlignNeedLeaf0();
}
__declspec(noinline) void ReleaseProvider()
{
    ALIGN_PROVIDER();
    ReleaseIfShown();
}

// esc588: the game calls Open from 58 unaligned sites with a constant `this` in EBX and the flag in CL
// (`mov ebx, 0x556820; xor cl, cl`, e.g. 0x68A88, 0x70040) and through the wrapper OpenTextId. Called from the
// aligned CallWidget (a CVec2 local), D0890 took `this` on the stack (R7d); these unaligned sites give EBX.
__declspec(noinline) void CallMsgBox(int textId, int index)
{
    g_w538.Open(false, 0, g_textBank->strings[0x8C1], 0, 0);
    g_w538b.Open(false, 1, g_textBank->strings[textId], 1, 0);
}
// esc590: the game's only D0860 caller (0x7F6EE in 0x7F1E0) is aligned and D0860 pads (`push ecx`) for
// Open (a W): call it from a NEED helper under a provider, like ReleaseIfShown, with the game's
// constant arguments (`mov edx,0x8bd; push 1; push 1; push ebx; push ebx`). textId/index are unused here.
__declspec(noinline) void CallD0860(int textId, int index)
{
    g_w538.OpenTextId(0x8BD, 1, 1, false, 0);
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
