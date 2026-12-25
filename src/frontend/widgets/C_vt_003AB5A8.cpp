// Front-end widget CB3OnScreenKeyboardComponent (config/tu_split.csv tu 307, 0xCD780-0xD0150, .CRT$XCU segment
// 292: headers H1 H2 H3 H5 H4 H6 H7). 28 functions; only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/C_vt_003AB5A8.h"
#include "frontend/femisc.h"
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fedraw.h"
#include "cg1/wstring.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "net/fesprites.h"
#include "frontend/fecommon.h"          // g_feTextureId
#include "frontend/feheap.h"
#include "core/textbank.h"             // g_textBank
#include "net/netsession_min.h"          // g_menuFlow.m_current
#include "audio/musicplayerdata.h"       // g_language
#include "frontend/online/screens_C_vt_003ABF04.h" // g_feTextHeap

// 0x1C4A60 (sprite=ESI, caller-pop, an 8-aligned frame): render2d_005, not declared yet.
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);

// esc692: the calls to the three this=EBX members (Func_CDAD0 0xCDAD0, Func_CFDE0 0xCFDE0, Func_CFCC0 0xCFCC0)
// go through inline candidates in their plain callers (Func_CDDD0, SetText, Func_CFA90, Func_CF2E0), which are
// reached from aligned screen functions in other objects: esc568 cuts below every caller.
static __forceinline bool KbOpenPanel(CB3OnScreenKeyboardComponent *k, char arg)
{
    return k->Func_CDAD0(arg);
}
static __forceinline void KbCursorRight(CB3OnScreenKeyboardComponent *k)
{
    k->Func_CFDE0();
}
static __forceinline void KbCursorLeft(CB3OnScreenKeyboardComponent *k)
{
    k->Func_CFCC0();
}

// FUNCTION: 0x000cdcb0
// Per-frame update while the screen is idle: blinks the cursor flag every half second, then
// rebuilds the shown text (masked with '*' when the widget hides its input) and redraws it.
// arg is a float on the stack (virtual slot 0 keeps the int declaration).
void CB3OnScreenKeyboardComponent::Slot0(int arg)
{
    if (g_feScreenPhase == 5) {
        float dt = *(float *)&arg;
        float t = Raw<float>(0x20) + dt;
        Raw<float>(0x20) = t;
        if (t > 0.5f) {
            Raw<bool>(0x1E) = !Raw<bool>(0x1E);
            t -= 0.5f;
            Raw<float>(0x20) = t;
        }
        int n = (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1;
        if (n > 0) {
            WStrNCpy(Raw<UTF16 *>(0x30D8), Raw<UTF16 *>(0x30CC), n);
            if (Raw<bool>(0x1C)) {
                int i = 0;
                while (i < (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC))) {
                    Raw<UTF16 *>(0x30D8)[i] = '*';
                    i++;
                }
                Raw<UTF16 *>(0x30D8)[i] = 0;
            }
        } else {
            *Raw<UTF16 *>(0x30D8) = 0;
        }
        Func_CFF40();
    }
}

// FUNCTION: 0x000cdd80
// Slot 1: free the two sprites and flag the music player (0x411C18).
void CB3OnScreenKeyboardComponent::Release()
{
    m_active = false;
    if (m_48)
        g_feTexDict.Free(m_layer, m_48);
    if (m_4C)
        g_feTexDict.Free(m_layer + 1, m_4C);
    m_48 = 0;
    m_4C = 0;
    g_fe_411C18 = true;
}

// FUNCTION: 0x000cddd0 ?Func_CDDD0@CB3OnScreenKeyboardComponent@@QAEX_NH@Z
// Shows (show) or hides the music-player panel; hiding re-selects the page and, on screen phase 5,
// puts the prompt widget (g_widgetMgr+0xD80) back to the hint saved at +0x3210.
void CB3OnScreenKeyboardComponent::Func_CDDD0(bool show, int pageArg)
{
    g_fe_411C18 = !show;
    if (show) {
        if (m_active)
            Release();
        KbOpenPanel(this, pageArg);
        if (g_feCurrentScreen == &g_screenMgr.m_s3810) {
            Raw<void *>(0x35C) = 0;
            Raw<bool>(0x1FA1) = false;
        } else {
            Raw<void *>(0x35C) = (void *)DrawFeIcon;
            Raw<bool>(0x1FA1) = true;
        }
        FeSpriteFunc_1C4A60(m_4C);
        CFeIdPair pageId = g_fePageIds[6];
        m_page = pageId;
        Func_CF0D0(true, pageId);
        if (g_widgetMgr.m_w0D80.m_active) {
            Raw<int>(0x3210) = g_widgetMgr.m_w0D80.Raw<int>(0x10);
            Raw<int>(0x3214) = g_widgetMgr.m_w0D80.Raw<int>(0x14);
            Raw<int>(0x3218) = g_widgetMgr.m_w0D80.Raw<int>(0x18);
            if (g_widgetMgr.m_w0D80.m_active) {
                CFeWidget *prompt = &g_widgetMgr.m_w0D80;
                prompt->Release();
            }
            g_widgetMgr.m_w0D80.Func_D4700(0x40000104, 0xF);
        } else {
            Raw<int>(0x3210) = 0;
            Raw<int>(0x3214) = 0;
            Raw<int>(0x3218) = 0;
            g_widgetMgr.m_w0D80.Func_D4700(0x40000104, 0xF);
        }
    } else {
        Func_CF0D0(false, m_page);
        if (m_active)
            Release();
        if (g_feScreenPhase == 5) {
            if (Raw<unsigned __int64>(0x3210) != 0 || Raw<int>(0x3218) != 0) {
                unsigned __int64 savedFlags = Raw<unsigned __int64>(0x3210);
                int savedStyle = Raw<int>(0x3218);
                if (g_widgetMgr.m_w0D80.m_active) {
                    CFeWidget *prompt = &g_widgetMgr.m_w0D80;
                    prompt->Release();
                }
                g_widgetMgr.m_w0D80.Func_D4700(savedFlags, savedStyle);
            } else if (g_widgetMgr.m_w0D80.m_active) {
                g_widgetMgr.m_w0D80.Release();
            }
        }
    }
}

// FUNCTION: 0x000cd780
// HAND-ASM: 0xCD7B6 `cmp eax,0` (the compiler emits test), `cmovne eax,[esp+8]` (VC 7.1 never
// emits cmov) and the byte store/reload of the flag at [esp+7].
extern inline __declspec(noinline) bool FeVec4Equal(const CVec4 &b, const CVec4 &a)
{
#if defined(_M_IX86)
    CVec4 d;
    d.v = _mm_sub_ps(b.v, a.v);
    const CVec4 *pd = &d;
    int one = 1;
    bool differs;
    __asm {
        mov     esi, pd
        xorps   xmm0, xmm0
        cmpneqps xmm0, [esi]
        movmskps eax, xmm0
        cmp     eax, 0
        cmovne  eax, one
        mov     differs, al
    }
    if (!differs)
        return true;
    return false;
#else
    __m128 d = _mm_sub_ps(b.v, a.v);
    return _mm_movemask_ps(_mm_cmpneq_ps(_mm_setzero_ps(), d)) == 0;
#endif
}

// FUNCTION: 0x000cd7d0
bool CFeIdPair::Is(int t, int i) const
{
    CONV_STACK(t);
    CONV_STACK(i);
    return type == t && index == i;     // h13w: `return a && b` of a bool gives the game's `mov eax,1` (an if form `mov al,1`)
}

// Keyboard glyph atlas: per language an 8-float table (4 glyph origins), the glyph sizes and the
// atlas sizes (all .data at 0x407960-0x407A3C, never written). The UV rects land at 0x570E80.
struct SFeGlyphUv { CVec2 min, max; };
// 5 rows (0x407960..0x4079FF): g_feGlyphSize follows at 0x407A00 (mvploop42; a 6th zero row overlapped it).
float g_feGlyphOrigins[5][8] = {
    { 0, 0, 0, 16, 31, 33, 1, 33 },
    { 15, 0, 15, 16, 31, 33, 1, 33 },
    { 30, 0, 30, 16, 31, 33, 1, 33 },
    { 45, 0, 45, 16, 31, 33, 1, 33 },
    { 60, 0, 60, 16, 31, 33, 1, 33 },
};
float g_feGlyphSize[8] = { 13, 15, 13, 15, 28, 28, 28, 28 };
float g_feAtlasSize[8] = { 128, 32, 128, 32, 128, 64, 128, 64 };
SFeGlyphUv g_feGlyphUv[4];

// One glyph's UV rect: its pixel rect (x, y) + (w, h) over the atlas size. The corners are copied as two pairs.
static __forceinline void GlyphUv(SFeGlyphUv &dst, float x, float y, float w, float h, float atlasW, float atlasH)
{
    SFeGlyphUv uv;
    float iw = 1.0f / atlasW;
    uv.min.x = iw * x;
    float ih = 1.0f / atlasH;
    uv.min.y = ih * y;
    uv.max.x = (w + x) * iw;
    uv.max.y = (h + y) * ih;
    dst.min = uv.min;
    dst.max = uv.max;
}

// FUNCTION: 0x000cd7f0 ?Func_CD7F0@CB3OnScreenKeyboardComponent@@QAE_NXZ (MATCH i8x 69 -> 0: a helper per glyph that copies the two corners as pairs, called in a loop of three and once more for the last glyph (a loop of four: 69; one struct copy: 69). History: h11w 69 unchanged:the language cases are in the order of the game's jump-table arms now, 58 further forms neutral; older: prologue/switch/heap carve match; glyph UV blocks now unrolled per entry, y declared before x (x gets XMM4 as in the game); remaining diff: game keeps mn.x in a stack temp at [ebp-0x10] and interleaves the g_feGlyphUv stores with the computations, ours puts mn.x at -8; tried: loop with x/y locals, x*iw vs iw*x, y-first (kept, 208->184), ih-first, fully direct stores into g_feGlyphUv, CVec2 temporaries assigned directly, scalar mnx/mny/mxx/mxy locals, max-before-min, mx-before-mn, SFeGlyphUv local + struct copy; best score 184. Now a 4-pass loop (score 69): the first three unrolled passes agree; only the last differs, where the game reads x (o[6]) into XMM1, adds the glyph size to x (`addss xmm1,[g]`, the earlier passes do g + x), computes both reciprocals first and copies each uv field to g_feGlyphUv[3] right after it is computed (min.x, max.x, min.y, max.y); esc345 tried (x + g) in the loop (69, canonicalised) and a 3-pass loop plus an explicit 4th block in the game's order (72))
// f11b (69, no change): the statement order of the loop body is right for passes 1-3 (min.x and max.x adjacent, in
// either reciprocal order: 209 / 218). No change (69): the size read into locals, `x += g; max.x = x * iw`, named
// x1/y1 sums, min/max copied as two CVec2s; worse: pointer walk over o/size/atlas/uv (92), CVec2 mn/mx locals (94).
// The 4th pass differs only in the scheduler's order and the commuted `x + g`, which follow from nothing coming after it.
// Builds the keyboard glyph UV rects for the current language and carves the widget's text
// buffers (two 64-char strings and 5 x 15 short key labels) out of the front-end text heap.
bool CB3OnScreenKeyboardComponent::Func_CD7F0()
{
    const float *o;
    switch (g_language) {
    case 5 :
        o = g_feGlyphOrigins[2];
        break;
    case 11 :
        o = g_feGlyphOrigins[1];
        break;
    case 4 :
        o = g_feGlyphOrigins[3];
        break;
    case 6 :
        o = g_feGlyphOrigins[4];
        break;
    default :
        o = g_feGlyphOrigins[0];
        break;
    }
    for (int i = 0; i < 3; i++)
        GlyphUv(g_feGlyphUv[i], o[2 * i], o[2 * i + 1], g_feGlyphSize[2 * i], g_feGlyphSize[2 * i + 1], g_feAtlasSize[2 * i], g_feAtlasSize[2 * i + 1]);
    GlyphUv(g_feGlyphUv[3], o[6], o[7], g_feGlyphSize[6], g_feGlyphSize[7], g_feAtlasSize[6], g_feAtlasSize[7]);
    UTF16 *p = g_feTextHeap;
    g_feTextHeap += 0x40;
    Raw < UTF16 * > (0x30D4) = p;
    p = g_feTextHeap;
    g_feTextHeap += 0x40;
    Raw < UTF16 * > (0x30D8) = p;
    {
        UTF16 **label = &Raw < UTF16 * > (0x30DC);
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 15; col++) {
                p = g_feTextHeap;
                g_feTextHeap += 2;
                *label++ = p;
            }
        }
    }
    return true;
}

// FUNCTION: 0x000cdf80
void CB3OnScreenKeyboardComponent::Func_CDF80()
{
    Func_CF2E0(g_fePageIds[0]);
    if (m_page.type != 1 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[0]);
}

// FUNCTION: 0x000cdfc0
void CB3OnScreenKeyboardComponent::SelectPage2()
{
    Func_CF2E0(g_fePageIds[1]);
    if (m_page.type != 2 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[1]);
}

// FUNCTION: 0x000ce000
void CB3OnScreenKeyboardComponent::SelectPage3()
{
    Func_CF2E0(g_fePageIds[2]);
    if (m_page.type != 3 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[2]);
}

// FUNCTION: 0x000ce040
void CB3OnScreenKeyboardComponent::SelectPage4()
{
    Func_CF2E0(g_fePageIds[3]);
    if (m_page.type != 4 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[3]);
}

// Shows (or hides) the key at (type, index): Func_CF0D0 with the id put together from its two words.
static __forceinline void ShowAt(CB3OnScreenKeyboardComponent *k, bool on, int type, int index)
{
    CFeIdPair key;
    key.type = type;
    key.index = index;
    k->Func_CF0D0(on, key);
}

// FUNCTION: 0x000ce080 ?Func_CE080@CB3OnScreenKeyboardComponent@@QAEXXZ
// j1x MATCH (53 -> 0): the arms only set the index and share ONE call at the end; VC copies that short tail into every
// arm (so each arm of the game has its own call) and shares the constants 1 / 12 over all of them. A call written in
// each arm never gives this. History: (i2x 73 -> 53: Func_CF0D0 takes the page id as ONE by-value CFeIdPair (the game copies m_page after the index store: `mov edx,[esi+0x14]` / `mov edx,eax`, push, push), the 8 through a pair pointer, `> 1`. Left: the game has the constant 1 in EAX from the first test on, ours from the third arm. `> 1` only stands for one more use of that 1 (the game compares with 2); ~200 climbed forms; h1i 76 -> 73: the else arm's last call plain; ~90 forms (assignments as arguments, a struct copy, forced-inline GoTo / Set / SetIndex helpers, a pair pointer) never keep the constant 1 in EAX as the game does. f42d 83 -> 76: the else arm's skip test through a pointer local, as Func_CE200 (the type is re-read after the index store); `Func_CF0D0(true, m_page.type, m_page.index = 1)` in the third arm on top 77, without the pointer 84; esc537 96 -> 83: the per-arm calls take m_page BY VALUE through the forceinline ShowPage (the game stores the constant index, then reloads index AND type from memory for the pushes: a struct copy after the store); left: the game keeps the constant 1 in EAX from the top (mov eax,1 after cmp ecx,3) and uses it for AL, the arm-3 store and `cmp [esi+0x14],eax`, ours emits immediates and `mov al,1` per call; ShowPage in Func_CE140's single call: 80, same; older: same family as Func_CE200: orig caches the type in ECX, keeps the constant 1 in EAX from the top and reloads index from memory after each constant store (no fold); mine folds the stores into the pushes; tried: volatile store, int* store, struct copy of m_page; esc376: the game's third arm forwards the 1 from EAX (`mov edx,eax`, the store sunk after the pushes) while arms 1/2 store the immediate and reload it, i.e. the forwarded value must be in a register; assignment-expression arguments `Func_CF0D0(yes, m_page.type, m_page.index = 8)` build identically (96); best score 96)
// Step the page back one: type 3 / 4 sub-pages jump to their group starts, otherwise the index
// decrements (skipping 0xB on type 2) and wraps to 0xE.
void CB3OnScreenKeyboardComponent::Func_CE080()
{
    Func_CF0D0(false, m_page);
    if (m_page.type == 3 && m_page.index >= 9 && m_page.index < 12) {
        m_page.index = 8;
    } else if (m_page.type == 4 && m_page.index >= 8 && m_page.index < 12) {
        m_page.index = 7;
    } else if (m_page.type == 4 && m_page.index >= 2 && m_page.index < 8) {
        m_page.index = 1;
    } else {
        CFeIdPair *p = &m_page;         // the skip test through a pointer local, as Func_CE200
        --m_page.index;
        if (p->type == 2 && p->index == 0xB)
            --m_page.index;
        if (m_page.index < 1)
            m_page.index = 0xE;
    }
    Func_CF0D0(true, m_page);
}

// FUNCTION: 0x000ce140 ?Func_CE140@CB3OnScreenKeyboardComponent@@QAEXXZ
// j1x MATCH (34 -> 0): one shared call at the end, as Func_CE080. History: (i4x/i5x 48 -> 34: the 12 arms pass a pair built by MakePage, the first two type tests share a local, the 8 arm and the last arm go through the page pointer. Left: the game keeps the 12 in EDX for both `< 12` tests and re-reads the type in the merged 12 body; ours has two half-shared copies. `<= 11` in the first test is a stand-in: `< 12` there scores 68, `>= 2` for `> 1` in the 8 arm 46 (the game has both). 30 forms of one `||` test 78 and up; i2x 50 -> 48: Func_CF0D0 takes a by-value CFeIdPair, see Func_CE080; ~190 climbed forms; h1i 50, ~130 forms, no change: with a by-value pair copy in both 12 arms VC keeps the 12 in EDX and merges the arms, but into the second copy (70), the game into the first. Same as Func_CE080: orig reloads index after each constant store and caches the type; not retried beyond the CE080 variants; esc369: the game keeps type in EAX (re-read from memory at every later use: +2b, +5f, `cmp [esi+0x10],2`, +ad), index in ECX, the constant 12 in EDX (`cmp ecx,edx` twice, stored from EDX, pushed as edx), a call in each arm with the two "= 12" arms cross-jumped into one body (+4b jl +0x2b), and `mov ecx,0xF; idiv ecx` (ours EBX, because ours keeps type live in ECX); tried: calls per arm with `bool yes` (CE080 form), the two 12 arms as one || condition, CFeIdPair *p for the tests / for everything, type/index locals, call-per-arm only for the 8 arm: none better than 80; suspect: why ours caches type in ECX (the game rematerialises it from memory); best score 80)
// f42d 80 -> 50: (1) a call in each arm; the 8 arm and the else arm pass m_page by value (ShowPage: both fields
// re-read after the store), the two 12 arms pass the assignment's value (`Func_CF0D0(true, m_page.type,
// m_page.index = 12)`): the 12 becomes a register value shared with the two `< 12` compares (the game's
// `mov edx,0xc` at the top, `cmp ecx,edx`, `push edx`, `mov [esi+0x14],edx`); (2) the skip test through a pointer
// local as Func_CE200 / Func_CE250 (`p->type == 2 && p->index == 0xB`): the type is re-read after the index store
// and the second `(index + 1) % 15` is no longer folded to 12 (the game computes it: lea / cdq / idiv). With (1)
// and (2) the type sits in EAX, index in ECX, 15 in ECX for idiv, as the game. Left (50): the game re-reads the
// type (`mov eax,[esi+0x10]`) before the pushes of the 12 body and cross-jumps the second 12 arm into the first;
// ours pushes the cached EAX and keeps two copies of the body (the arms know type == 3 / == 4, so the two bodies
// differ before allocation). Tried on top: `int v = m_page.index = 12` + (type, v) 50, store then (type, 12) 50,
// the two arms as one `||` 68, goto into one body 68 / 76, type through a pointer local 79, the store through a
// pointer local 70, a by-value copy with its index set 86, ShowPage in the 12 arms 70 (the index is reloaded).
// Step the page forward one: the counterpart of Func_CE080 (wraps modulo 15 to 1).
void CB3OnScreenKeyboardComponent::Func_CE140()
{
    Func_CF0D0(false, m_page);
    if (m_page.type == 3 && m_page.index >= 9 && m_page.index < 12) {
        m_page.index = 12;
    } else if (m_page.type == 4 && m_page.index >= 8 && m_page.index < 12) {
        m_page.index = 12;
    } else if (m_page.type == 4 && m_page.index >= 2 && m_page.index < 8) {
        m_page.index = 8;
    } else {
        CFeIdPair *p = &m_page;         // the skip test through a pointer local, as Func_CE200
        m_page.index = (m_page.index + 1) % 15;
        if (p->type == 2 && p->index == 0xB)
            m_page.index = (m_page.index + 1) % 15;
        if (m_page.index == 0)
            m_page.index = 1;
    }
    Func_CF0D0(true, m_page);
}

// FUNCTION: 0x000ce200 ?Func_CE200@CB3OnScreenKeyboardComponent@@QAEXXZ
// Step the page back one (skipping page 2 of type 0xB), wrapping to 4.
// The skip test reads the pair through a pointer local: that keeps the compare on a copy.
void CB3OnScreenKeyboardComponent::Func_CE200()
{
    Func_CF0D0(false, m_page);
    m_page.type--;
    CFeIdPair *p = &m_page;
    if (p->type == 2 && p->index == 0xb)
        m_page.type--;
    if (m_page.type < 1)
        m_page.type = 4;
    Func_CF0D0(true, m_page);
}

// FUNCTION: 0x000ce250 ?Func_CE250@CB3OnScreenKeyboardComponent@@QAEXXZ
// Step the page forward one (skipping page 2 of type 0xB), wrapping to 1.
// The skip test reads the pair through a pointer local (as in Func_CE200).
void CB3OnScreenKeyboardComponent::Func_CE250()
{
    Func_CF0D0(false, m_page);
    m_page.type = (m_page.type + 1) % 5;
    CFeIdPair *p = &m_page;
    if (p->type == 2 && p->index == 0xb)
        m_page.type = (m_page.type + 1) % 5;
    if (m_page.type == 0)
        m_page.type = 1;
    Func_CF0D0(true, m_page);
}

// FUNCTION: 0x000d0020
// Convert a UTF-8 string to UTF-16 (64 characters at most) and set it as the text.
void CB3OnScreenKeyboardComponent::SetTextUtf8(const char *text, bool flag)
{
    UTF16 buf[64];
    Utf8ToUnicode(text, buf, 64);
    SetText(buf, flag);
}

// The body of WStrNCpy (0x1B2E20) as inlined into SetText.
static __forceinline UTF16 *CopyText(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

// FUNCTION: 0x000d0060 ?SetText@CB3OnScreenKeyboardComponent@@QAEXPBG_N@Z
// Copies the text into the widget's buffer (63 characters at most), records its end and lays
// it out line by line (Func_CFDE0 adds a line) until it fits or the line limit is reached;
// flag is stored when done.
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CopyText(Raw<UTF16 *>(0x30D4), text, 64);
    Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4) + WStrLen(Raw<UTF16 *>(0x30D4));
    for (;;) {
        if (Raw<int>(0x0C) == WStrLen(Raw<UTF16 *>(0x30D4)))
            break;
        if (Raw<int>(0x0C) < Raw<int>(0x320C)) {
            if (flag) {
                Raw<bool>(0x1D) = flag;
                return;
            }
            KbCursorRight(this);
            continue;
        }
        Raw<bool>(0x1D) = flag;
        return;
    }
    Raw<bool>(0x1D) = flag;
}

// FUNCTION: 0x000d0120
void CB3OnScreenKeyboardComponent::Func_D0120(int value)
{
    m_3208 = value;
    Func_CED80B(m_19 ^ m_18, m_1A, m_1B);
}

// The font the widget's text is measured with (g_graphicsManager+0x18) and the right edge the
// text must stay inside (.data float at 0x570E18). Placeholder names.
extern CFont *g_fontSmall;              // 0x004D6188
extern float g_feTextRightEdge;         // 0x00570E18 (NOT g_feTextLimit 0x571BC8: same name before dataaudit1 linked both to 0x571BC8)

// FUNCTION: 0x000cf640 ?FeDrawScaledText@@ (esc224 declaration: (pos, style, scale, text), register params after the stack ones with the EAX one last; ddc's rect schedule)
// Lays the text out at pos + scale * pivot (SetupText), then calls the sprite's draw callback with a rectangle
// whose position, size and colour have the style's offset/scale/colour applied (colour clamped to 1).
void FeDrawScaledText(const CVec2 *pos, const SFeTextStyle *style, const CVec2 *scale, const SFeScaledText *text)
{
    CVec4 maxColour;
    maxColour.x = 1.0f;
    maxColour.y = 1.0f;
    maxColour.z = 1.0f;
    maxColour.w = 1.0f;
    CFeSpriteDef sprite;
    const CVec2 *pivot = &text->pivot;
    CVec2 anchor = *pos + *scale * *pivot;
    sprite.SetupText(&anchor, pivot, &text->size, 1, 0.0f);
    SFeIconRect rect;
    rect.pos = sprite.pos;
    rect.size = sprite.size;
    rect.colour = sprite.colour;
    rect.pos = style->offset + style->scale * rect.pos;
    rect.size = rect.size * style->scale;
    CVec4 tinted = rect.colour * style->colour;
    rect.colour = Vec4Min(tinted, maxColour);
    ((void (*)(SFeIconRect *, void *))sprite.draw)(&rect, (char *)&sprite + 0x20);
}

extern CVec4 g_fe_4A33A0;               // 0x004A33A0 (the "text cell" marker colour)
extern CVec4 g_fe_4A33A0;  // 0x004A33A0
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);  // 0x1C7C90 (game order, esc100)

// FUNCTION: 0x000cf820 (MATCH i6x 33 -> 0: the three points are set at the head of BOTH arms, so VC hoists the copies
// after the `test al,al`; the flag in a bool local. History: h1i 111 -> 33, the frame is the game's 0x74 now: position and tint are one SFeIconRect local, and the tip starts as a copy of its position (`tip = rect.pos; tip += scale * size`). Left: scheduling only, the game loads pointsRight into AL between the tip.x sum and its store and orders the pts stores differently; tried: a `bool right` local at four places, all six pts orders, chained / looped pts assignment, an arrow helper by reference, permuter 540 s. Older note, before h1i: structure, branch layout, calls and the pointsRight arms match; ours has frame 0x94 against 0x74 (game shares [esp+0x20..] between the clamped colour / pos*scale / size*arrowScale temporaries and [esp+0x40] between the tint and the points) and a different load order of the products; the 0xCF640 callee arrives with text in EDX (its own NONMATCHING); tried: tint in an inner block, pts brace-init, unnamed scaled/base, tint inline in Vec4Min)
// A draw callback (no direct callers): draws the cell, then its small arrow triangle.
void FeDrawArrowCell(const CVec2 *pos, const CVec2 *size, int unused, const CFeIconXform *xf,
                     const CFeArrowCell *cell)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    if (!cell->visible)
        return;
    if (FeVec4Equal(cell->colour, g_fe_4A33A0))
        FeDrawScaledText(pos, (const SFeTextStyle *)xf, size, (const SFeScaledText *)cell);
    else
        DrawFeIconAnchored(xf, (const CFeImageBox *)cell, pos, size);
    SFeIconRect rect;
    rect.pos = xf->offset + *pos * xf->scale;
    rect.colour = Vec4Min(cell->tint * xf->tint, one);
    {
        CVec2 tip = rect.pos;
        tip += cell->arrowScale * cell->size;
        CVec2 pts[3];
        bool right = cell->pointsRight;
        if (right) {                    // i6x: each arm sets the three points (VC hoists the common copies)
            pts[2] = pts[1] = pts[0] = tip;
            pts[0].x -= 4.0f;
            pts[1].x += 4.0f;
            pts[1].y -= 8.0f;
            pts[2].x += 4.0f;
            pts[2].y += 8.0f;
        } else {
            pts[2] = pts[1] = pts[0] = tip;
            pts[0].x += 4.0f;
            pts[1].x -= 4.0f;
            pts[1].y -= 8.0f;
            pts[2].x -= 4.0f;
            pts[2].y += 8.0f;
        }
        CVec2 zero(0.0f, 0.0f);
        Draw2DStrip(&rect.colour, &zero, pts, 3);
    }
}

// The entry text from the cursor on (text +0x30D4, cursor +0x0C).
static __forceinline UTF16 *KeyboardCursorText(CB3OnScreenKeyboardComponent *k)
{
    return k->Raw<UTF16 *>(0x30D4) + k->Raw<int>(0x0C);
}

// h15w: WStrNCat takes (dst, size, src), so the size is evaluated after the source; that was the open load schedule below.
// FUNCTION: 0x000cfa90 ?Func_CFA90@CB3OnScreenKeyboardComponent@@QAEXG@Z (h15w MATCH 29 -> 0; before: only the load schedule of the two WStrNCat/WStrNCpy tails in cases 8 and default: the game loads text, n, lea ecx, then max and pushes it, and pushes max before loading the dst for the final WStrNCpy; ours loads max first; everything else (prologue, case order, calls, conventions) matches; tried: arguments inline, rest local, room local, text/n/room locals, sv25_08: char*/int address arithmetic for rest, unsigned size, nested NCpy-in-NCat call (all no better); suspect: scheduler tie, maybe a size expression the game computed differently; best score 32; esc325: now 29 in the current context with these Raw<> reads, the same as esc323's one-view-pointer form (no gain, not applied); left: the game computes WStrNCat's src into ECX and loads n into EDX right before its push, ours loads n into ECX first and pushes early; tried int/char address arithmetic, index-first, Raw/view mixes, `*end = 0` before the rest address, max/text locals (29-32))
// One key press of the text entry (this=ESI): a fresh entry (flag +0x1D) is cleared by any key but
// Enter; Enter (10) reports the event and empties the text, Backspace (8) deletes the character
// before the cursor, a printable key is inserted at the cursor while there is room.
void CB3OnScreenKeyboardComponent::Func_CFA90(unsigned short key)
{
    UTF16 buf[64];
    if (Raw<bool>(0x1D)) {
        if (key != 10) {
            Raw<bool>(0x1D) = false;
            memset(Raw<UTF16 *>(0x30D4), 0, 0x40);
            Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
            Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
            Raw<int>(0x0C) = 0;
        }
    }
    switch (key) {
    case 7:
    case 9:
    case 11:
    case 12:
    case 13:
        return;
    case 10:
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x1B, 0);
        Raw<int>(0x0C) = *Raw<UTF16 *>(0x30D4) = 0;
        Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
        Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
        return;
    case 8: {
        if (Raw<int>(0x0C) <= 0)
            return;
        UTF16 *end = WStrNCpy(buf, Raw<UTF16 *>(0x30D4), Raw<int>(0x0C));
        WStrNCat(end, Raw<int>(0x320C), &Raw<UTF16 *>(0x30D4)[Raw<int>(0x0C)]);
        WStrNCpy(Raw<UTF16 *>(0x30D4), buf, Raw<int>(0x320C));
        --Raw<UTF16 *>(0x30D0);
        KbCursorLeft(this);
        Raw<bool>(0x1E) = true;
        Raw<float>(0x20) = 0.0f;
        return;
    }
    default: {
        if (WStrLen(Raw<UTF16 *>(0x30D4)) >= Raw<int>(0x320C) - 1)
            return;
        UTF16 *end = WStrNCpy(buf, Raw<UTF16 *>(0x30D4), Raw<int>(0x0C) + 1);
        while (*end != 0)
            end++;
        *end++ = key;
        *end = 0;
        WStrNCat(end, Raw<int>(0x320C), &Raw<UTF16 *>(0x30D4)[Raw<int>(0x0C)]);
        WStrNCpy(Raw<UTF16 *>(0x30D4), buf, Raw<int>(0x320C));
        Raw<UTF16 *>(0x30D0) += 1;
        KbCursorRight(this);
        return;
    }
    }
}

// FUNCTION: 0x000cfde0 ?Func_CFDE0@CB3OnScreenKeyboardComponent@@QAEXXZ
// Shows one more character of the text (scrolling the window start on by up to ten when the
// cursor sat at its end), then shortens the start of the window until the line fits the limit.
// this=EBX. The trim loop reads and writes the window through one view pointer: with Raw<>() at
// each access the cursor is kept in its own register (`lea edx,[eax+2]`, esc323).
struct SKeyboardTextWindow
{
    char   pad[0x30CC];
    UTF16 *windowStart;                 // +0x30CC first visible character
    UTF16 *windowEnd;                   // +0x30D0 last visible character
    UTF16 *text;                        // +0x30D4
};
void CB3OnScreenKeyboardComponent::Func_CFDE0()
{
    UTF16 buf[64];
    UTF16 *start = Raw<UTF16 *>(0x30D4);
    int len = WStrLen(Raw<UTF16 *>(0x30D4));
    int n = Raw<int>(0x0C);
    if (n >= len)
        return;
    int next = n + 1;
    Raw<int>(0x0C) = next;
    if (start + next - 1 == Raw<UTF16 *>(0x30D0)) {
        if (next < WStrLen(Raw<UTF16 *>(0x30D4)) - 11)
            Raw<UTF16 *>(0x30D0) = start + next + 10;
        else
            Raw<UTF16 *>(0x30D0) = start + WStrLen(Raw<UTF16 *>(0x30D4));
    }
    if (*Raw<UTF16 *>(0x30CC) == 0)
        return;
    WStrNCpy(buf, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
    float limit = g_feTextRightEdge - 5.0f;
    float width = HudFontTextWidth(g_fontSmall, buf) * 29.0f;
    SKeyboardTextWindow *w = (SKeyboardTextWindow *)this;
    while (width > limit) {
        w->windowStart++;
        if (w->windowEnd == w->windowStart)
            break;
        CopyText(buf, w->windowStart, (int)(w->windowEnd - w->windowStart) + 1);
        width = HudFontTextWidth(g_fontSmall, buf) * 29.0f;
    }
}

// FUNCTION: 0x000cfcc0
// Backspace: removes the last typed character, scrolls the visible window back (by up to ten)
// when the cursor sat at the end, then trims the window end until the text fits the field width.
void CB3OnScreenKeyboardComponent::Func_CFCC0()
{
    UTF16 visibleText[64];
    int length = Raw<int>(0x0C);
    if (length == 0)
        return;
    UTF16 *textStart = Raw<UTF16 *>(0x30D4);
    length--;
    UTF16 *windowStart = Raw<UTF16 *>(0x30CC);
    Raw<int>(0x0C) = length;
    if (textStart + length + 1 == windowStart) {
        if (length > 10)
            Raw<UTF16 *>(0x30CC) = textStart + length - 10;
        else
            Raw<UTF16 *>(0x30CC) = textStart;
    }
    if (*Raw<UTF16 *>(0x30CC) == 0)
        return;
    WStrNCpy(visibleText, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
    float maxWidth = g_feTextRightEdge - 5.0f;
    float textWidth = HudFontTextWidth(g_fontSmall, visibleText) * 29.0f;
    while (textWidth > maxWidth) {
        Raw<UTF16 *>(0x30D0)--;
        if (Raw<UTF16 *>(0x30D0) == Raw<UTF16 *>(0x30CC))
            break;
        CopyText(visibleText, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
        textWidth = HudFontTextWidth(g_fontSmall, visibleText) * 29.0f;
    }
}

// FUNCTION: 0x000cff40 ?Func_CFF40@CB3OnScreenKeyboardComponent@@QAEXXZ
// Redraws the text: copies the part of the string that is shown into a buffer and sets the
// sprite offset (width of the shown text, -2); (-1, -1) while the widget is not active (this=ESI).
void CB3OnScreenKeyboardComponent::Func_CFF40()
{
    UTF16 buf[64];
    CopyText(buf, Raw<UTF16 *>(0x30D8), Raw<int>(0x0C) - (int)(Raw<UTF16 *>(0x30CC) - Raw<UTF16 *>(0x30D4)) + 1);
    float width = buf[0] != 0 ? HudFontTextWidth(g_fontSmall, buf) * 29.0f : 0.0f;
    CVec2 pos(width, -2.0f);
    Raw<CVec2>(0x6D8) = pos;
    if (!Raw<bool>(0x1E)) {
        CVec2 none(-1.0f, -1.0f);
        Raw<CVec2>(0x6D8) = none;
    }
}

// TU-local float constants (dynamic initialisers in the game, 0x570DE4-0x570E6C, in this order).
// esc294: the side panel sits at (48, 200) and is 561 x 184 (0xCDB12: SetupPanelEx divides by
// ECX's (561, 184), ESI's (48, 200) is the anchor); these were named the other way round.
static float kPanelX     = 48.0f;               // 0x570E28
static float kPanelY     = 200.0f;              // 0x570E6C
static float kPanelYAlt  = 192.0f;              // 0x570DE4
static float kPanelW     = 561.0f;              // 0x570DF8
static float kPanelH     = 184.0f;              // 0x570E5C
static float kBarX       = kPanelX + 4.0f;      // 0x570E08
static float kBarY       = kPanelY + 7.0f;      // 0x570DFC
static float kBarYAlt    = kPanelYAlt + 7.0f;   // 0x570E14
static float kBarW       = 512.0f;              // 0x570DEC
static float kBarH       = 150.0f;              // 0x570E58

// FUNCTION: 0x000cdad0 ?Func_CDAD0@CB3OnScreenKeyboardComponent@@QAE_ND@Z (esc604: matches once Func_CE2B0 has its real body and takes this=EDI, caller-pop, as in the game; the notes below are history. esc573 8 -> 6:the m_18/m_19 xor load order fixed by an early dead copy of the m_3208 store (permuter dp; `m_19 = m_18 = false` and swapped stores alone: 8); left: only the Func_CE2B0 call (this pushed vs the game's EDI: our CE2B0 is an MVP draft); best score 8 (esc319: 15 -> 8, the 0x4B-byte fill of 1 at +0x3080 is a byte loop, not memset: it gives the game's `lea edi` before `mov ecx`/`mov eax,0x01010101`; left: Func_CE2B0 this on the stack instead of EDI and the m_18/m_19 xor load order); esc294: behaviour fix, the panel's anchor is (48, y) and its size 561 x 184, the old body swapped them; size declared first then pivot, anchor gives the game's slots and stores); left: Func_CE2B0 is called with this on the stack (game EDI: our CE2B0 is a short MVP draft, so LTCG homes it differently; needs its real body), which also moves `lea edi,[+0x3080]`, and the m_18/m_19 load order of the xor (both operand orders and != compile the same); older notes:`int root = g_feTexDict.m_textureId;` loaded first (before the m_active stores) and reused for both Allocs took 49 -> 25; only slots/scheduling: frame 0x28, calls, conventions and all stores match; the game places the first block's CVec2 locals ascending (anchor, pivot, size at S+8/+0x10/+0x18) and the second block's as pivot, size, anchor, colour, ours reverses them; `push edi` goes after `inc eax` in the game; `lea edi,[+0x3080]` comes before the two ecx/eax loads of the 0x4B-byte fill; flag xor loads [+0x18] into DL first; tried: scoped blocks, member-wise stores, declaration orders, local array v[3] (worse), xor operand order)
// Builds the music-player panel: a 48-wide side panel and a 512x150 bar (the variant for arg
// is a little shorter / higher), resets the text editing state and the page selection.
bool CB3OnScreenKeyboardComponent::Func_CDAD0(char arg)
{
    float y = kPanelY;
    int root = g_feTexDict.m_textureId;
    m_active = true;
    m_0B = false;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(root, m_layer);
    m_48 = panel;
    if (arg)
        y = kPanelYAlt;
    {
        CVec2 size(kPanelW, kPanelH);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(kPanelX, y);
        panel->SetupPanelEx(&anchor, &pivot, &size, 0x11F, 0);
    }
    CFeSpriteDef *bar = g_feTexDict.Alloc(root, m_layer + 1);
    m_4C = bar;
    {
        float y = kBarY;
        if (arg)
            y = kBarYAlt;
        CVec4 colour;
        CVec2 anchor, size, pivot;
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f;
        size.x = kBarW;
        size.y = kBarH;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = kBarX;
        anchor.y = y;
        bar->SetupAnchoredRect(&Raw<char>(0x28), &anchor, &colour, &pivot, &size);
    }
    UTF16 *text = Raw<UTF16 *>(0x30D4);
    Raw<bool>(0x1E) = true;
    // matching (esc573, permuter dp): an early copy of the m_3208 store below (dead, removed by VC) gives the
    // game's m_18-first load order in the closing `m_19 ^ m_18` (8 -> 6)
    m_3208 = 0x27E;
    Raw<float>(0x20) = 0.0f;
    m_18 = false;
    m_19 = false;
    m_1A = false;
    m_1B = false;
    Raw<bool>(0x1C) = false;
    Raw<bool>(0x1D) = false;
    Raw<int>(0x320C) = 0x40;
    m_3208 = 0x27E;
    Raw<int>(0x0C) = 0;
    memset(text, 0, 0x40);
    Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
    Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
    for (int i = 0; i < 0x4B; i++)
        (&Raw<char>(0x3080))[i] = 1;
    Func_CE2B0();
    Func_CED80B(m_19 ^ m_18, m_1A, m_1B);
    return true;
}

// Is `c` one of the characters of the NUL-terminated `row`?
static __forceinline bool FeRowHasChar(const UTF16 *row, UTF16 c)
{
    for (; *row; row++)
        if (*row == c)
            return true;
    return false;
}

// FUNCTION: 0x000ced80 ?Func_CED80B@CB3OnScreenKeyboardComponent@@QAEXE_N0@Z
// Fills the on-screen keyboard's key cells (three rows of letter keys and the special key at
// +0x3200): each cell shows one character of a text-bank row, is lit (1.0, else 0.25) when that
// character also occurs in the row of the current keyboard mode (m_3208), and the two shift keys'
// captions come from three fixed strings.
void CB3OnScreenKeyboardComponent::Func_CED80B(unsigned char shifted, bool symbols, bool accents)
{
    int layoutRow = 0x27e;
    if (m_3208 == 0x282)
        layoutRow = 0x27f;
    int charIdx;
    if (symbols)
        charIdx = 0x34;
    else if (accents)
        charIdx = (shifted ? 0x1a : 0) + 0x4e;
    else
        charIdx = shifted ? 0x1a : 0;
    for (int keyRow = 1; keyRow < 4; keyRow++) {
        int keyCount = (keyRow == 1) ? 0xc : (keyRow == 2) ? 0xb : 9;
        for (int col = 2; col < keyCount; col++, charIdx++) {
            UTF16 **caption = &Raw<UTF16 *>(0x30E4 + keyRow * 0x3C + (col - 2) * 4);
            **caption = g_textBank->strings[layoutRow][charIdx];
            (*caption)[1] = 0;
            bool *enabled = &Raw<bool>(0x3080 + keyRow * 0xF + col);
            float *alpha = &Raw<float>(0x71C + keyRow * 0x870 + (col - 2) * 0x90);
            if (FeRowHasChar(g_textBank->strings[m_3208], **caption)) {
                *enabled = true;
                *alpha = 1.0f;
            } else {
                *enabled = false;
                *alpha = 0.25f;
            }
        }
    }
    int sideIdx = 0x82;
    for (int keyRow = 1; keyRow < 4; keyRow++) {
        for (int col = 12; col < 15; col++, sideIdx++) {
            UTF16 **caption = &Raw<UTF16 *>(0x30E4 + keyRow * 0x3C + (col - 2) * 4);
            **caption = g_textBank->strings[layoutRow][sideIdx];
            (*caption)[1] = 0;
            bool *enabled = &Raw<bool>(0x3080 + keyRow * 0xF + col);
            float *alpha = &Raw<float>(0x71C + keyRow * 0x870 + (col - 2) * 0x90);
            if (FeRowHasChar(g_textBank->strings[m_3208], **caption)) {
                *enabled = true;
                *alpha = 1.0f;
            } else {
                *enabled = false;
                *alpha = 0.25f;
            }
        }
    }
    *Raw<UTF16 *>(0x3200) = g_textBank->strings[layoutRow][sideIdx];
    Raw<UTF16 *>(0x3200)[1] = 0;
    if (FeRowHasChar(g_textBank->strings[m_3208], *Raw<UTF16 *>(0x3200))) {
        Raw<bool>(0x30C9) = true;
        Raw<float>(0x2F0C) = 1.0f;
    } else {
        Raw<bool>(0x30C9) = false;
        Raw<float>(0x2F0C) = 0.25f;
    }
    if (symbols)
        Raw<const UTF16 *>(0x1FF8) = g_textBank->strings[0x276];
    else
        Raw<const UTF16 *>(0x1FF8) = g_textBank->strings[0x278];
    if (accents)
        Raw<const UTF16 *>(0x2868) = g_textBank->strings[0x276];
    else
        Raw<const UTF16 *>(0x2868) = g_textBank->strings[0x277];
}

// After a typed key: a one-shot shift (not caps lock: m_1A) is dropped and the shift cells redrawn
// (Func_CF2E0's helper; above the annotation so the annotation binds to the function).
static __forceinline void DropOneShotShift(CB3OnScreenKeyboardComponent *kb)
{
    if (!kb->m_1A) {
        if (kb->m_18) {
            kb->m_18 = false;
            kb->Func_CF0D0(false, g_fePageIds[0]);
        }
    }
}

// The keys show their shifted characters: shift and caps lock cancel each other.
static __forceinline bool KbShifted(const CB3OnScreenKeyboardComponent *kb)
{
    return (kb->m_18 ^ kb->m_19) != 0;
}

// FUNCTION: 0x000cf2e0 ?Func_CF2E0@CB3OnScreenKeyboardComponent@@QAEXUCFeIdPair@@@Z (NONMATCHING g5 133 -> 130: the page is one by-value CFeIdPair (behaviour fix). m21w 133 unchanged, 9 builds on m6x's 44: the key's words read volatile into locals 117, with a border per arm 82, as arguments 44. m19w 133 unchanged, 23 builds on m6x's 44: page ids unescaped in the driver 44, as constants 101 (VC folds them, so the game's table is not visible);
// the store in an inlined helper with a border as the flag argument 66-70; the pair in a local puts the store right (index first gives the default arm's EAX / ECX) but no arm gets ECX / EDX or EDX / EAX. m17w 133 unchanged, 19 builds on m6x's 44: the store inside the `this` expression, by memset, as `&= 0`, m_18 read back as the argument, a 64-bit key 44; the 64-bit key in a local 119.
// m16w 133 unchanged, 30 builds on m6x's 44: loads into locals keep the late store, and a BLOCK_BORDER at the head of the 8 and the 0xA
// arm keeps all three arms apart up to the joined tail, but every arm then takes EAX / ECX (game ECX / EDX, EDX / EAX, EAX / ECX): 82-84. Func_CF0D0 taking two ints gives no more. m14w 133 unchanged, 14 builds: the key passed through an inlined helper (`Func_CF0D0(m_18 = false, PageOf(type, index))`, no volatile) puts the store
// right in the default arm too, but joins the arms (119); page ids as writable data 44. m12w 133 unchanged, 29 forms on m6x's 44: loads into ints, then `m_18 = false`, then the call puts the store right in the default arm, but arms written alike get the same two registers and are joined (78-136), a BLOCK_BORDER per arm too; arms written differently keep them apart (122). m9w: 17 forms, none below 44 (the page ids as native const data the same; the key's fields in locals put the store right but merge the arms). j1x 133: one shared type + drop-shift tail 279 (too
// long for VC to copy into the arms, unlike Func_CE080's); one by-value CFeIdPair parameter 130; ~100 forms. h13w 136 -> 133: CFeIdPair::Is returns bool as `return a && b;`; h1i 140 -> 136: the shift state through KbShifted() at all three places. Reading the key's index through the pair as well gives 134 and the game's slots for the three saved flags ([esp+0xd..0xf]), but LTCG then sees no use of the `index` parameter and drops it from the callers (0xCDF80..0xCE040 lost): the real parameter is one by-value CFeIdPair, a header change with 25 call sites. Left: the game stores the xor byte itself (`mov [esp+0xf],dl`) where ours adds a setne, and every scratch register after it is one step on in the rotation (game EDX,EAX, ours EAX,ECX); Is() returning bool gives 3 more (header change, see build/reports/h1i.txt). Tried, no gain: the xor stored without `!= 0` as bool / char / unsigned char / int / one-element array / struct member (264-293: the zero register is lost), `^=`, the toggles as `!x`, `? :`, `^ 1`, `< 1`, the enable test as an outer if, the flags read in the other order. Older: w58d: 286 -> 141, insns 202 -> 191 (game 189): the zero register was lost to the saved shift flag: `bool shiftState = m_18 ^ m_19` was allocated to EBX (xor result kept in BL, reloaded after the two EBX-this calls) so no zero constant formed; `(m_18 ^ m_19) != 0` leaves the xor in DL, the flags go to the stack and the zero takes EBX (`m_18 != m_19` gives 156); left: the game stores the xor byte straight (`mov [esp+0xf],dl`) where ours has `setne [esp+0x13]` later, ours puts altState into the dead `index` param slot, Is() tested as AL, sete register choice. Older, w51h: ours has 5 zero stores (m_1B, m_1A, three m_18 in DropOneShotShift) and no zero register although EBX is free (BL is only a short-lived temp for the shift xor); the game's EBX zero turns every `x == false` / `> 0` / WStrLen test into `cmp x,bl` and keeps the three flag bytes straight in [esp+0xd..0xf]; `Func_CF0D0(m_18 = false, ..)` (store after the argument set-up, as the game's `xor al,al; mov [esi+0x18],bl; call` tail) gives the same 286; structure, calls and arms otherwise equal; NONMATCHING structure, branch order, calls and conventions match; register allocation differs: the game holds a zero constant in EBX (cmp [mem],bl / cmp al,bl / mov [..],bl) and writes the three saved flag bytes straight to [esp+0xd..0xf]; ours keeps the xor state in BL (spilled) and tests with `test`, type in EDX vs EBX-free; Is() result tested as AL in the game (bool) vs EAX; tried: == 0 forms, volatile saved flags (worse: type moves to EBX).
// m6x: 44 with only three rows left, NOT applied (volatile reads and an equal-arm ternary, no MATCH). Together: KbShifted returns
// `unsigned char` = m_18 ^ m_19 and shiftState is one too (no setne, as the game); its last read
// `*(MATCH_VOLATILE unsigned char *)&shiftState` (else it takes EBX from the zero); after the three flags
// `int cell = *(MATCH_VOLATILE int *)&index;`, used from there on (the flags' slots); the first arm
// `m_18 = type ? m_18 == false : m_18 == false;` (the game's xor ecx,ecx and the whole register rotation behind it). Left:
// DropOneShotShift's `m_18 = false` stands before the two key loads, in the game behind the pushes in the joined tail
// (+0x1DF). The store as an argument / in an inlined call / in equal arms / volatile: no change; the key read into
// locals first puts the store right but the arms then pick the same registers and are merged whole. Untried: a
// BLOCK_BORDER in front of the store, the arms written out.
// esc472: behaviour fix: the game calls CFA90 (types the key) FIRST and only then drops a one-shot shift (one call +
// shift test per key arm, the 0x20 arm cross-jumping into the default arm's call); the draft dropped the shift before
// typing. Score 243 -> 286 with the fix (the single-call form scored better only because it was wrong). Left: the game's
// EBX zero (an `int zero` local folds away: 286), Is() tested as AL (a bool Is costs 0xCD7D0 its MATCH: 6), slots of the
// three saved flags)
// A key cell (type = key group, index = key in it) was pressed on the on-screen keyboard.
// Shift/caps cells toggle the modifier flags, the special cells edit the shown text, any other
// cell types its character (CFA90); the modifier/key caption cells are rebuilt when the flags
// changed and the cursor cell is redrawn. this=EAX; `type` and `index` are the two words of a
// CFeIdPair passed by value (the pair's address is taken for Is()).
// g5: was (int type, int index) with the pair read through (CFeIdPair *)&type: undefined, and the compiler
// stored altState over the low byte of `index`'s slot, so the symbols and cursor keys were not recognised.
void CB3OnScreenKeyboardComponent::Func_CF2E0(CFeIdPair page)
{
    bool shiftState = KbShifted(this);
    bool altState = m_1A;
    bool symState = m_1B;
    if (Raw<bool>(0x3080 + page.type * 15 + page.index) == false)
        return;
    if (page.type == 1 && page.index == 1) {
        m_18 = (m_18 == false);
    } else if (page.type == 2 && page.index == 1) {
        m_19 = (m_19 == false);
    } else if (page.type == 3 && page.index == 1) {
        m_1A = (altState == false);
        m_1B = false;
    } else if (page.Is(g_fePageIds[3].type, g_fePageIds[3].index)) {
        m_1B = (symState == false);
        m_1A = false;
    } else if (page.Is(g_fePageIds[7].type, g_fePageIds[7].index)) {
        if (Raw<int>(0x0C) > 0) {
            KbCursorLeft(this);
            Raw<bool>(0x1E) = true;
            Raw<float>(0x20) = 0.0f;
        }
    } else if (page.Is(g_fePageIds[8].type, g_fePageIds[8].index)) {
        if (Raw<int>(0x0C) < WStrLen(Raw<UTF16 *>(0x30D4))) {
            KbCursorRight(this);
            Raw<bool>(0x1E) = true;
            Raw<float>(0x20) = 0.0f;
        }
    } else {
        // The game types the key FIRST, then drops a one-shot shift (esc472 behaviour fix: the draft
        // reset the shift and redrew the shift cells before typing, so the key came out unshifted).
        // Each arm types and then drops the shift (the game repeats the shift test after each call).
        if (page.type == 3 && page.index >= 9 && page.index < 12) {
            Func_CFA90(8);
            DropOneShotShift(this);
        } else if (page.type == 4 && page.index >= 2 && page.index < 8) {
            Func_CFA90(0x20);
            DropOneShotShift(this);
        } else if (page.type == 4 && page.index >= 8 && page.index < 12) {
            Func_CFA90(0xA);
            DropOneShotShift(this);
        } else {
            Func_CFA90(*Raw<UTF16 *>(0x30DC + (page.type * 15 + page.index) * 4));
            DropOneShotShift(this);
        }
    }
    if (shiftState != KbShifted(this) || altState != m_1A || symState != m_1B)
        Func_CED80B(KbShifted(this), m_1A, m_1B);
    ShowAt(this, true, page.type, page.index);
}

#include "frontend/fetextrecord.h"
#include "frontend/fesprite.h"                  // g_feTextures
#include "track/texdict.h"

// The keyboard's cell grid (this+0x28; the layout SetupAnchoredRect gets, see render2d_005's
// SFeMeasureGrid / SFeGridLayout): 5 rows x 15 columns of cells, each with a draw callback, a
// measure callback and its data.
struct SFeKbMetric { float offset, extent; bool flexible; };
struct SFeKbCell
{
    void *draw;                                 // +0x00 (pos, size, arg, xf, data)
    void (*measure)(CVec2 *out, int arg, void *data);   // +0x04
    void *data;                                 // +0x08
};
struct SFeKbGrid
{
    CVec2        maxSize;                       // +0x00 (-1 = unlimited)
    int          rows, cols;                    // +0x08
    SFeKbMetric *rowv;                          // +0x10
    SFeKbMetric *colv;                          // +0x14
    SFeKbCell   *cells;                         // +0x18
    int          arg;                           // +0x1C
};
// One key cell (0x90 bytes at this+0x5D0 + index * 0x90): the key's text record, its background
// box (CFeImageBox; a zero colour = text only), the text offset, an optional second string (the
// '|' cursor) offset, a fixed-size flag and the enabled flag.
struct SFeKeyCell
{
    CFeTextRecord text;                         // +0x00 (+0x20 colour, +0x30 pivot, +0x40 height, +0x44 font, +0x48 string)
    CFeImageBox   box;                          // +0x50 (+0x68 size)
    CVec2         offset;                       // +0x70
    CVec2         cursorOffset;                 // +0x78 (-1 = no cursor)
    bool          fixedSize;                    // +0x80 measure as (0, size.y) / draw with box.size
    bool          enabled;                      // +0x81
    char          m_82[0x90 - 0x82];
};
typedef char CheckSize_SFeKeyCell[sizeof(SFeKeyCell) == 0x90 ? 1 : -1];

struct CFeStyledCell;
// 0x1C3750 (render2d_005): draws a styled cell's text fitted to limit->x.
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);

extern CVec4 g_feColourSelected;                // 0x00557890 (g_feFade+0x10)
#include "core/vec4init.h"
extern SVec4Init g_feKeyHighlightData;  // 0x00407930 (the selected key's background: 100,18,26)
#define g_feKeyHighlight ((CVec4 &)g_feKeyHighlightData)
extern SVec4Init g_feKbIconColourData;  // 0x00407950 (white)
#define g_feKbIconColour ((CVec4 &)g_feKbIconColourData)
#include "core/vec2init.h"
extern SVec2Init g_feKbIconSizeData[];  // 0x00407A40 (21x23.8, 21x23.8, 21x21, 21x21)
#define g_feKbIconSize ((CVec2 *)g_feKbIconSizeData)
extern const char g_feKbCursor[];               // 0x003AC6C8 "|"
extern CTexDict *g_hudTextures;                 // 0x004D1FE0 (hud/hudwidget.h)

static __forceinline SFeKeyCell &KeyCell(CB3OnScreenKeyboardComponent *w, int i)
{
    return ((SFeKeyCell *)((char *)w + 0x5D0))[i];
}
static __forceinline SFeKbMetric &RowMetric(CB3OnScreenKeyboardComponent *w, int i)
{
    return ((SFeKbMetric *)((char *)w + 0x50))[i];
}
static __forceinline SFeKbMetric &ColMetric(CB3OnScreenKeyboardComponent *w, int i)
{
    return ((SFeKbMetric *)((char *)w + 0x8C))[i];
}
static __forceinline SFeKbCell &KbCell(CB3OnScreenKeyboardComponent *w, int i)
{
    return ((SFeKbCell *)((char *)w + 0x140))[i];
}
// Func_CE2B0's column-0 button icon: drawn by DrawFeIcon from the glyph's texture and UVs.
// A macro: the game addresses every icon member straight off `this` (a reference parameter made the
// members [lea + 0x10] of a derived base).
#define FeKbInitIcon(cell_, off_, size_, dict_, name_, uv_)            \
    do {                                                               \
        (cell_).draw = (void *)DrawFeIcon;                             \
        (cell_).data = &Raw<CFeIconData>(off_);                        \
        Raw<CFeIconData>(off_).size = (size_);                         \
        Raw<CFeIconData>(off_).colour = g_feKbIconColour;              \
        Raw<CFeIconData>(off_).texture = (dict_)->Find(name_);         \
        Raw<CFeIconData>(off_).uv0 = (uv_).min;                        \
        Raw<CFeIconData>(off_).uv1 = (uv_).max;                        \
        Raw<CFeIconData>(off_).pivot = CVec2(0.5f, 0.5f);              \
    } while (0)
// Func_CE2B0's arrow cells (4,12) / (4,14): a text-style cell with a left or right arrow.
// A macro for the same reason as FeKbInitIcon.
#define FeKbInitArrow(off_, right_)                                    \
    do {                                                               \
        Raw<CFeArrowCell>(off_).colour = g_fe_4A33A0;                  \
        Raw<CFeArrowCell>(off_).size = CVec2(29.0f, 29.0f);            \
        Raw<CFeArrowCell>(off_).m_38 = 0;                              \
        Raw<CFeArrowCell>(off_).visible = true;                        \
        Raw<CFeArrowCell>(off_).pointsRight = (right_);                \
        Raw<CFeArrowCell>(off_).tint = g_feFade.colour;                \
        Raw<CFeArrowCell>(off_).arrowScale = CVec2(0.5f, 0.5f);        \
    } while (0)

// FUNCTION: 0x000cfc70
// Measure callback of a key cell: its box size (width 0 for the fixed-size cells).
void FeKeyCellMeasure(CVec2 *out, int arg, void *data)
{
    SFeKeyCell *cell = (SFeKeyCell *)data;
    if (cell->fixedSize)
        *out = CVec2(0.0f, cell->box.size.y);
    else
        *out = cell->box.size;
}

// FUNCTION: 0x000cf510
// esc661 (28 -> MATCH): three callee-side causes, none in this body. (1) FeVec4Equal 0xCD780 is declared (b, a) and
// (2) DrawFeIconAnchored 0x1C4510 (xf, icon, ..): the game loads the EAX argument before the ECX one at both sites
// of each (R9); (3) FeVec4Equal is a COMDAT (`extern inline __declspec(noinline)`): its body never writes ECX, yet
// the game keeps &cell->box in EDI across the call instead of ECX (esc514/esc516's clobber-all signature).
// Draw callback of a key cell: the background box (or, for a text-only cell, the scaled text
// record), then the key's label and the blinking cursor string.
void FeKeyCellDraw(CVec2 *pos, CVec2 *size, int arg, CFeIconXform *xf, void *data)
{
    SFeKeyCell *cell = (SFeKeyCell *)data;
    if (!cell->enabled)
        return;
    CFeImageBox *box = &cell->box;
    if (FeVec4Equal(box->colour, g_fe_4A33A0))
        FeDrawScaledText(pos, (const SFeTextStyle *)xf, size, (const SFeScaledText *)&cell->box);
    else
        DrawFeIconAnchored(xf, box, pos, size);
    CVec2 p = *pos;
    p.x = cell->offset.x + p.x;
    p.y = cell->offset.y + p.y;
    if (cell->fixedSize)
        DrawFeCellFitB(&p, &cell->box.size, (unsigned short *)arg, xf, (CFeStyledCell *)cell);
    else
        DrawFeCellFitB(&p, size, (unsigned short *)arg, xf, (CFeStyledCell *)cell);
    float cx = cell->cursorOffset.x;
    if (cx != -1.0f) {
        p.x = cx + p.x;
        p.y = cell->cursorOffset.y + p.y;
        CFeTextRecord rec;
        rec = cell->text;
        UTF16 cursor[2];
        rec.m_text = (const char *)cursor;
        Utf8ToUnicode(g_feKbCursor, cursor, 2);
        DrawFeCellFitB(&p, size, (unsigned short *)arg, xf, (CFeStyledCell *)&rec);
    }
}

// FUNCTION: 0x000cf0d0 ?Func_CF0D0@CB3OnScreenKeyboardComponent@@QAEX_NUCFeIdPair@@@Z
// Highlights (highlight) or un-highlights the key at key.type / key.index (row, column): the key's background takes the
// selected colour and its text the selected text colour. The wide keys map to their first cell; the
// arrows (4,12)/(4,14) have their own cells; Shift/Caps Lock keep a faint highlight while latched
// (m_18/m_19); keys that are greyed out (flag table +0x3080) keep a quarter alpha.
void CB3OnScreenKeyboardComponent::Func_CF0D0(bool highlight, CFeIdPair key)
{
    // the pair's fields are used in place: local copies of them take registers (29 differences)
    CONV_STACK(key);
    if (key.type == 3) {
        if (key.index >= 9 && key.index < 12)
            key.index = 9;
    } else if (key.type == 4) {
        if (key.index >= 8 && key.index < 12)
            key.index = 8;
        else if (key.index >= 2 && key.index < 8)
            key.index = 2;
    }
    if (highlight) {
        if (key.type == 4 && key.index == 12) {
            Raw<CFeArrowCell>(0x3000).colour = g_feKeyHighlight;
            Raw<CFeArrowCell>(0x3000).tint = g_feColourSelected;
        } else if (key.type == 4 && key.index == 14) {
            Raw<CFeArrowCell>(0x3040).colour = g_feKeyHighlight;
            Raw<CFeArrowCell>(0x3040).tint = g_feColourSelected;
        } else {
            KeyCell(this, key.type * 15 + key.index).box.colour = g_feKeyHighlight;
            KeyCell(this, key.type * 15 + key.index).text.m_20 = g_feColourSelected;
        }
    } else if (key.type == 1 && key.index == 1 && m_18) {
        KeyCell(this, 16).box.colour = g_feKeyHighlight;
        KeyCell(this, 16).box.colour.w = 0.25f;
        KeyCell(this, 16).text.m_20 = g_feColourSelected;
        KeyCell(this, 16).text.m_20.w = 0.5f;
    } else if (key.type == 2 && key.index == 1 && m_19) {
        KeyCell(this, 31).box.colour = g_feKeyHighlight;
        KeyCell(this, 31).box.colour.w = 0.25f;
        KeyCell(this, 31).text.m_20 = g_feColourSelected;
        KeyCell(this, 31).text.m_20.w = 0.5f;
    } else if (key.type == 4 && key.index == 12) {
        Raw<CFeArrowCell>(0x3000).colour = g_fe_4A33A0;
        Raw<CFeArrowCell>(0x3000).tint = g_feFade.colour;
    } else if (key.type == 4 && key.index == 14) {
        Raw<CFeArrowCell>(0x3040).colour = g_fe_4A33A0;
        Raw<CFeArrowCell>(0x3040).tint = g_feFade.colour;
    } else {
        KeyCell(this, key.type * 15 + key.index).box.colour = g_fe_4A33A0;
        KeyCell(this, key.type * 15 + key.index).text.m_20 = g_feFade.colour;
    }
    if (!Raw<char>(0x3080 + key.type * 15 + key.index))
        KeyCell(this, key.type * 15 + key.index).text.m_20.w = 0.25f;
}

// True for the key cell in row `row`, column `col` of the keyboard grid.
static __forceinline bool KeyIs(const CFeIdPair &key, int row, int col)
{
    return key.type == row && key.index == col;
}

// m28w (rule 200): named constants, not literals: 13 or more names keep the tails of the four icon arms apart, as in the game.
static const float kKbCapsOffset = 2.0f;            // column 1's gap before the loop
static const float kKbKeySize = 29.0f;
static const float kKbFieldHeight = 29.0f;          // the text field (0,1): row height and text size
static const float kKbWideGap = 9.0f;               // below the field, beside the icons and the arrows
static const float kKbGap = 4.0f;
static const float kKbCapsWidth = 76.0f;            // column 1: Shift, Caps Lock, Symbols, Accents
static const float kKbMiddle = 0.5f;
static const float kKbTextSize = 25.0f;
static const float kKbFieldWidth = 516.0f;
static const float kKbFieldInset = 5.0f;
static const float kKbSpaceWidth = 194.0f;          // key (4,2)
static const float kKbDoneWidth = 128.0f;           // key (4,8)
static const float kKbDeleteWidth = 95.0f;          // key (3,9)

// FUNCTION: 0x000ce2b0 ?Func_CE2B0@CB3OnScreenKeyboardComponent@@QAEXXZ (NONMATCHING m28w 212 -> 134, 49 builds: the named constants above and the header's two metric pointers first. Left: row / column
// in ECX / EDX exchanged, the header's stores. In the whole-program link only 212 -> 203: the arms' tails are still joined there with 4 to 20 names. Not applied, 149: measure store through `row + key.index` + equal arms on the 25.0 with `i > (int)this` (address right, 457 without the arms). m21w 212 unchanged, 5 builds: equal-arm int stores on two or three compares of key.index 212-238. m19w 212 unchanged, 32 builds: row / column stay in ECX / EDX whatever the declaration, dead assignments, a do-while or equal-arm uses do
// (212-240); one struct for row, column and cell base 361; the measure store per arm 468-495, through `row + key.index` with i raised now 239; a border in front of the icons' pivot store 249-515. m17w 212 unchanged, 26 builds: borders at the head or end of the icon arms 212, equal arms on their last stores 290-731, six spellings of
// row / column 212-242, six header orders 212-268. m14w 225 -> 212, 57 builds: the header stores in the game's order (cells, maxSize, column 1's 2.0, rowv ..). The measure store
// through `row + key.index` is right (`[row+col+0x1b]`) once i is raised by an equal-arm store of the 25.0 on `i > (int)this`, index in EBX (252). Left: row / column
// in ECX / EDX exchanged; the icon arms' tails: the game reloads row, column, 0.5 and 29.0 inside each arm, ours in one joined block
// (borders, break / goto, tail statements written per arm 456-1811). m10w 230 -> 225, 25 builds: `row` computed once per row, after
// the column index is cleared. Worse: the width stored through `row + key.index` 415-475, equal arms on i 409-421. k2x 234 -> 230: `row` set once before the loops; k1x 349 -> 234, ~420 builds: the loop position is one
// CFeIdPair (the column loop is exact now, the arms are chained as in the game), each draw arm sets the cell index. Left: row / column in
// ECX / EDX, game EDX / ECX; the measure store through row + column (`lea eax,[edx+ecx+0x1b]`: written so, row takes EBX from the
// index, 415); the three icon arms' tails merged; the grid header's store order (35 orders). i7x 401 -> 349: the column loop's test as a switch, the header's
// pointers first, `r` on the stack; the index per draw arm (~170 forms on that base) is still worse. i6x 593 -> 401: arrow cells tested first,
// cell tests through IsCell, `row` on the stack. Left: the game computes the cell index per arm (`mov ebx,row` in the icon
// arms; written that way ours keeps row in EBX and the score is 583-632 although the arms' structure is then the game's), the
// column metric loop is not strength-reduced in the game, store order of the grid header. Older: i4x 688 -> 593: CONV_STACK on the cell index; i2x 759 -> 688: full indexed paths for every cell store, no `first` / `k` / `t` locals (~230 builds: `i` per draw arm 920..1210, the arrow arms first or apart 1150..1174, cell references kept 793); h18w 839 -> 759: the arrow-cell test named as a bool, its arm last; w48j 839 unchanged (conv lines agree; the driver has no pin on it; the game's column loop is not strength-reduced: offset via `lea ecx,[edi+c*12]` computed in each if/else arm, extent via `[edi + (c*3+0x24)*4]`, flexible via the arm's ecx: ours walks one pointer `add eax,0xc`; tried, both score-neutral (839, same code): the extent as `((float *)this)[0x24 + c * 3]`, and an `SFeKbMetric *m` assigned in each arm with `m->flexible` after the join); w47a 839 unchanged (skeleton diff 181 of 551): re-read the game's layout: the enabled chain is a tree on r (`test esi,esi` first, r==0 arm falls straight into the DEFAULT draw block at +0x19b, then r==3, r==4, r==2 arms, the column-0 icon arms each `jmp` into their own icon arm), the arrow tests (`cmp ecx,0xc; je` left arrow in place) come after the chain, the four icon arms, and the right-arrow arm + the shared tail last; `i` assigned per draw arm (declared `int i;`, each arm `i = r * 15 + c`) re-threads the chain but scores 1182 / skeleton 253 (default block placed before the chain, tail behind it); conv lines agree; the prologue differs only in store order (game: cells, maxSize, rowv, rows/cols, colv, arg; ours source order) and the hoisted 2.0 / 76.0 constant loads; w40b 927 -> 839 (551 game / 512 ours insns): rows 2..4 of the metric table written out (VC unrolls only a 2-trip loop; the game has no loop), the metrics through RowMetric/ColMetric(this, i) (the game addresses [edi+0x58..0xA0]; a `rowv`/`colv` pointer local made [eax+k] bases), the column offset as if/else with a store per arm, g_feTextures/g_hudTextures escaped in the driver (the game loads them into ESI after the icon stores; ours hoisted the load), the enabled=true arms of column 0 through a named `first = r * 15` (the game keeps the row base and folds only c: [ecx+edi+0x651]); tried and reverted: `i` assigned per draw arm (VC then jump-threads the enabled arms into the draw chain as the game does, jmp +0x3b3/+0x489/+0x56b/+0x641, but lays the shared tail right behind the default block: 919 -> 1121), `(r==4&&c==12)||(r==4&&c==14)` (same code). Left: the game threads the enabled chain into the draw chain (each enabled arm jumps to the first draw test it cannot decide; ours joins at one point) and has the default draw block at +0x19b and the right-arrow arm + tail at the end; the game's column loop is not strength-reduced (c*3+0x24 float index for the extent store); i/r*15/c homes (game i in EBX, r*15 in a slot, ours EBX = r*15). Older: esc604 1645 -> 1083, convention now the game's (this=EDI, caller-pop; Func_CDAD0 matches): decompiled from the game's shape: the enabled flag stored per arm with r*15+c written out in each (the game folds the known row/column into every address, e.g. [c*0x90+0x1FA1] for row 3), `int i` defined only AFTER the enabled chain (defined at the top it takes a callee-saved register and pushes `this` to EBX, which an aligned caller cannot pass: stack), the column-1 size stores indexed by KeyCell(this, 1) / r*15+1 (the game's folded [edi+0x6A0] / [r*0x870+0x6C8]), CVec2 temporaries for every pair store (each its own slot, hoisted invariants at [esp+0x18..0x2c]), `c > 9 && c < 12` range forms (cmp 9/jle, cmp 0xC/jge). Left: the game keeps i in EBX for the tail (a value every chain arm computes: `mov ebx,edx` in the icon arms) and homes r/c/r*15 in stack slots; ours keeps r*15 in a register and recomputes; block layout (tail after the right-arrow arm) and the per-row icon blocks' register use. Older: MVP draft (mvploop9); esc603:this draft takes `this` on the stack with ret 4 (game EDI, never written, caller-pop), and that is all that keeps Func_CDAD0 0xCDAD0 at 6: a knob copy with the body cut after the metric stores plus one Find call gave CE2B0 this=EDI and CDAD0 MATCH (build/agent_esc603/ab5a8_a.cpp). Ours loses `this` because the per-cell code keeps a cell pointer `k` and a merged icon tail live across the four Find calls (Find wants ESI); the game recomputes `this + i*0x90` per store and has one constant-offset block per icon row (switch on r, `[edi+0x500]`-style stores, separate "TButton"/"Buttons" literals). A per-row forceinline icon helper + `k`/`cells` as macros gave 1645 -> 1517 but still this on the stack)
// Lays the keyboard out: the 5 x 15 grid at +0x28 (row/column metrics, per-cell callbacks), the
// four button-icon cells of column 0 (L / R / black / white), the arrow cells (4,12)/(4,14) and
// every key cell's defaults; row 0 is the text field (cell (0,1), 516 wide, with the cursor).
void CB3OnScreenKeyboardComponent::Func_CE2B0()
{
    SFeKbGrid &g = Raw<SFeKbGrid>(0x28);
    g.cells = &Raw<SFeKbCell>(0x140);
    g.rowv = &RowMetric(this, 0);               // m28w: both metric pointers in front of the sizes (143 -> 134)
    g.colv = &ColMetric(this, 0);
    g.maxSize = CVec2(-1.0f, -1.0f);
    ColMetric(this, 1).offset = kKbCapsOffset;  // m14w: up here, as the game stores it (225 -> 212)
    g.rows = 5;
    g.cols = 15;
    g.arg = 0;
    // the metrics are addressed straight off `this` (a local base pointer made [eax + k] stores)
    RowMetric(this, 0).offset = 0.0f; RowMetric(this, 0).extent = kKbFieldHeight; RowMetric(this, 0).flexible = false;
    RowMetric(this, 1).offset = kKbWideGap; RowMetric(this, 1).extent = kKbKeySize; RowMetric(this, 1).flexible = false;
    RowMetric(this, 2).offset = kKbGap; RowMetric(this, 2).extent = kKbKeySize; RowMetric(this, 2).flexible = false;
    RowMetric(this, 3).offset = kKbGap; RowMetric(this, 3).extent = kKbKeySize; RowMetric(this, 3).flexible = false;
    RowMetric(this, 4).offset = kKbGap; RowMetric(this, 4).extent = kKbKeySize; RowMetric(this, 4).flexible = false;
    ColMetric(this, 0).offset = 0.0f; ColMetric(this, 0).extent = kKbKeySize; ColMetric(this, 0).flexible = false;
    ColMetric(this, 1).extent = kKbCapsWidth; ColMetric(this, 1).flexible = false;
    // k1x: one {row, column} pair for both loops, as in Func_CF0D0 (type = row, index = column). VC does not strength-reduce
    // an index built from a struct member, so the column loop and the cell addresses are recomputed as in the game.
    int row = 0;            // k2x: declared and set before the loops (234 -> 230)
    CFeIdPair key;
    key.index = 2;
    do {
        if (key.index == 1 || key.index == 12)
            ColMetric(this, key.index).offset = kKbWideGap;
        else
            ColMetric(this, key.index).offset = kKbGap;
        ColMetric(this, key.index).extent = kKbKeySize;
        ColMetric(this, key.index).flexible = false;
    } while (++key.index < 15);
    for (key.type = 0; key.type < 5; key.type++) {
        key.index = 0;
        row = key.type * 15;    // m10w: once per row, after the column's start (230 -> 225)
        for (; key.index < 15; key.index++) {
            // enabled: everything but row 0 (except the text field), (3,10..11), (4,3..7),
            // (4,9..11) (the wide keys' spare cells) and (2,11). The game stores per arm (the
            // row folded into each address), so each arm indexes the cell itself; the last test
            // (true for every cell of the grid) is what the game's column > 0 / per-row column == 0 tree reads.
            // The flag is KeyCell(this, row * 15 + column).enabled, written as one offset (i2x, part of 759 -> 688).
#define CELL_ENABLED Raw<bool>(0x651 + (key.type * 15 + key.index) * 0x90)
#define CELL_ENABLED_I Raw<bool>(0x651 + (row + key.index) * 0x90)
            if (key.type == 0 && key.index != 1)
                CELL_ENABLED = false;
            else if (key.type == 3 && key.index > 9 && key.index < 12)
                CELL_ENABLED = false;
            else if (key.type == 4 && key.index > 2 && key.index < 8)
                CELL_ENABLED = false;
            else if (key.type == 4 && key.index > 8 && key.index < 12)
                CELL_ENABLED = false;
            else if (key.type == 2 && key.index == 11)
                CELL_ENABLED = false;
            else if (key.index > 0)
                CELL_ENABLED_I = true;
            else if (KeyIs(key, 1, 0))
                CELL_ENABLED_I = true;
            else if (KeyIs(key, 2, 0))
                CELL_ENABLED_I = true;
            else if (KeyIs(key, 3, 0))
                CELL_ENABLED_I = true;
            else if (KeyIs(key, 4, 0))
                CELL_ENABLED_I = true;
            else
                CELL_ENABLED_I = false;
#undef CELL_ENABLED_I
#undef CELL_ENABLED
            // i6x: the arrow cells first (the game tests the row for 4 twice), then column 0's button icons: L/R
            // ("TButton") come from the front-end dictionary, black/white ("Buttons") from the HUD's.
            // k1x: every arm sets the cell index itself (`mov ebx,edx` in the game's icon arms).
            int i;
            CONV_STACK(i);
            if (KeyIs(key, 4, 12) || KeyIs(key, 4, 14)) {
                i = row + key.index;
                KbCell(this, i).draw = (void *)FeDrawArrowCell;
                if (key.index == 12) {
                    KbCell(this, row + key.index).data = &Raw<CFeArrowCell>(0x3000);
                    FeKbInitArrow(0x3000, true);
                } else {
                    KbCell(this, i).data = &Raw<CFeArrowCell>(0x3040);
                    FeKbInitArrow(0x3040, false);
                }
            } else if (KeyIs(key, 1, 0)) {
                i = row + key.index;
                FeKbInitIcon(KbCell(this, i), 0x4D0, g_feKbIconSize[0], g_feTextures,
                             "TButton", g_feGlyphUv[0]);
            } else if (KeyIs(key, 2, 0)) {
                i = row + key.index;
                FeKbInitIcon(KbCell(this, i), 0x510, g_feKbIconSize[1], g_feTextures,
                             "TButton", g_feGlyphUv[1]);
            } else if (KeyIs(key, 3, 0)) {
                i = row + key.index;
                FeKbInitIcon(KbCell(this, i), 0x550, g_feKbIconSize[2], g_hudTextures,
                             "Buttons", g_feGlyphUv[2]);
            } else if (KeyIs(key, 4, 0)) {
                i = row + key.index;
                FeKbInitIcon(KbCell(this, i), 0x590, g_feKbIconSize[3], g_hudTextures,
                             "Buttons", g_feGlyphUv[3]);
            } else {
                i = row + key.index;
                KbCell(this, i).draw = (void *)FeKeyCellDraw;
                KbCell(this, i).data = &KeyCell(this, i);
            }
            // i2x: every store through its full path, no reference local for the cell (759 -> 688)
            KbCell(this, i).measure = FeKeyCellMeasure;
            KeyCell(this, i).cursorOffset = CVec2(-1.0f, -1.0f);
            KeyCell(this, i).fixedSize = false;
            KeyCell(this, i).offset = CVec2(0.0f, 0.0f);
            KeyCell(this, i).box.colour = g_fe_4A33A0;
            KeyCell(this, i).text.m_20 = g_feFade.colour;
            *(CVec2 *)&KeyCell(this, i).text.m_30 = CVec2(kKbMiddle, kKbMiddle);
            *(float *)&KeyCell(this, i).text.m_40 = kKbTextSize;
            KeyCell(this, i).text.m_44 = (int)g_fontSmall;
            KeyCell(this, i).text.m_4c = 0;
            KeyCell(this, i).text.m_text = (const char *)Raw<UTF16 *>(0x30DC + (row + key.index) * 4);
            if (key.index == 1) {
                if (key.type == 0) {
                    // the text field (0,1)
                    *(float *)&KeyCell(this, key.type * 15 + key.index).text.m_40 = kKbFieldHeight;
                    *(CVec2 *)&KeyCell(this, key.type * 15 + key.index).text.m_30 = CVec2(0.0f, kKbMiddle);
                    KeyCell(this, key.type * 15 + key.index).box.size = CVec2(kKbFieldWidth, kKbFieldHeight);
                    KeyCell(this, key.type * 15 + key.index).fixedSize = true;
                    KeyCell(this, key.type * 15 + key.index).offset = CVec2(kKbFieldInset, -1.0f);
                    KeyCell(this, key.type * 15 + key.index).text.m_text = (const char *)Raw<UTF16 *>(0x30D8);
                } else {
                    KeyCell(this, key.type * 15 + key.index).box.size = CVec2(kKbCapsWidth, kKbKeySize);
                }
            } else if (KeyIs(key, 4, 2)) {
                KeyCell(this, i).box.size = CVec2(kKbSpaceWidth, kKbKeySize);
                KeyCell(this, i).fixedSize = true;
            } else if (KeyIs(key, 4, 8)) {
                KeyCell(this, i).box.size = CVec2(kKbDoneWidth, kKbKeySize);
                KeyCell(this, i).fixedSize = true;
            } else if (KeyIs(key, 3, 9)) {
                KeyCell(this, i).box.size = CVec2(kKbDeleteWidth, kKbKeySize);
                KeyCell(this, i).fixedSize = true;
            } else {
                KeyCell(this, i).box.size = CVec2(kKbKeySize, kKbKeySize);
            }
        }
    }
    KeyCell(this, 16).text.m_text = (const char *)g_textBank->strings[0x9D0 / 4];    // Shift
    KeyCell(this, 31).text.m_text = (const char *)g_textBank->strings[0x9D4 / 4];    // Caps Lock
    KeyCell(this, 46).text.m_text = (const char *)g_textBank->strings[0x9E0 / 4];    // Symbols
    KeyCell(this, 61).text.m_text = (const char *)g_textBank->strings[0x9DC / 4];    // Accents
    KeyCell(this, 54).text.m_text = (const char *)g_textBank->strings[0x9F0 / 4];    // Backspace
    KeyCell(this, 62).text.m_text = (const char *)g_textBank->strings[0x9EC / 4];    // Space
    KeyCell(this, 68).text.m_text = (const char *)g_textBank->strings[0x9F4 / 4];    // Done
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
extern const CFeIdPair g_fePageIds[10] = {               // 0x003973C4 (Func_CDDD0 reads [6], Func_CE2B0's neighbours [7] and [8])
    { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 }, { 3, 9 }, { 4, 2 }, { 4, 8 }, { 4, 12 }, { 4, 14 }, { 2, 11 },
};
extern const char g_feKbCursor[2] = { 124, 0 };          // 0x003AC6C8
SVec4Init g_feKeyHighlightData = { 0.39215687f, 0.07058824f, 0.101960786f, 1.0f }; // 0x00407930
SVec4Init g_feKbIconColourData = { 1.0f, 1.0f, 1.0f, 1.0f }; // 0x00407950
SVec2Init g_feKbIconSizeData[4] = { { 21.0f, 23.8f }, { 21.0f, 23.8f }, { 21.0f, 21.0f }, { 21.0f, 21.0f } }; // 0x00407A40
bool g_fe_411C18;                                        // 0x00411C18
CVec4 g_fe_4A33A0;                                       // 0x004A33A0
float g_feTextRightEdge = StartValue(502.0f);            // 0x00570E18
// ==== end of data ====
