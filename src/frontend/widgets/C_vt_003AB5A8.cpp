// Front-end widget CB3OnScreenKeyboardComponent (config/tu_split.csv tu 307, 0xCD780-0xD0150, .CRT$XCU segment
// 292: headers H1 H2 H3 H5 H4 H6 H7). 28 functions; only Release is decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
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
#include "frontend/online/screens_C_vt_003ABF04.h" // g_feFade.m_strings.m_next
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 306 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krCaretBlinkTime   = 0.5f;
const float krKeySize          = 29.0f;
const float krSmallKeyTextSize = 25.0f;
const float krKeyGap           = 4.0f;
const float krKeyGroupGap      = 9.0f;
const float krEntryMargin      = 5.0f;

const float krKeysAnchorX = krTilePixels * 3.0f;                        // 0x00570E28 48
const float krPanelStartY = krSmallKeyTextSize * 8.0f;                  // 0x00570E6C 200
const float krRaisedPanelY = krTilePixels * 12.0f;                      // 0x00570DE4 192
const float krInputKeysExtentX = krKeySize * 19.0f + 10.0f;             // 0x00570DF8 561
const float krKeysSizeY = krKeySize * 6.0f + 10.0f;                     // 0x00570E5C 184
const float krBarInsetX = krKeysAnchorX + krKeyGap;                     // 0x00570E08 52
const float krInputBarTopY = krPanelStartY + 7.0f;                      // 0x00570DFC 207
const float krRaisedBarBaseY = krRaisedPanelY + 7.0f;                   // 0x00570E14 199
const float krBarWidth = krTilePixels * 32.0f;                          // 0x00570DEC 512
const float krBarRise = krKeySize * 5.0f + krEntryMargin;               // 0x00570E58 150
const float krTextEndX = krBarWidth - 10.0f;                            // 0x00570E18 502

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants306(float r) { return r * krKeyGroupGap + r * krPopupWidth; }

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
    if (g_feFade.m_phase == 5) {
        float dt = *(float *)&arg;
        float t = Raw<float>(0x20) + dt;
        Raw<float>(0x20) = t;
        if (t > krCaretBlinkTime) {
            Raw<bool>(0x1E) = !Raw<bool>(0x1E);
            t -= krCaretBlinkTime;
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
        g_feFade.m_texDict.Free(m_layer, m_48);
    if (m_4C)
        g_feFade.m_texDict.Free(m_layer + 1, m_4C);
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
        if (g_feFade.m_screen == &g_screenMgr.m_s3810) {
            Raw<void *>(0x35C) = 0;
            Raw<bool>(0x1FA1) = false;
        } else {
            Raw<void *>(0x35C) = (void *)DrawFeIcon;
            Raw<bool>(0x1FA1) = true;
        }
        FeSpriteFunc_1C4A60(m_4C);
        CFeIdPair pageId = kFeKeyDone;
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
        if (g_feFade.m_phase == 5) {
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
bool CFeIdPair::Is(CFeIdPair o) const
{   // m55x: one by-value pair: 0xCF2E0 pushes the named pairs (kFeKeyShift ..) from memory, never folded
    return type == o.type && index == o.index;     // h13w: `return a && b` of a bool gives the game's `mov eax,1` (an if form `mov al,1`)
}

// Keyboard glyph atlas: per language an 8-float table (4 glyph origins), the glyph sizes and the
// atlas sizes (all .data at 0x407960-0x407A3C, never written). The UV rects land at 0x570E80.
struct SFeGlyphUv { CVec2 min, max; };
// 5 rows (0x407960..0x4079FF): g_feGlyphSize follows at 0x407A00 (mvploop42; a 6th zero row overlapped it).
// (q33x) CVec2 with its constructor: the three tables lie in the block of the constant vectors.
// (q35x) Defined at the end of the file, behind g_feKbIconColourData, as in the game.
extern CVec2 g_feGlyphOrigins[5][4];
extern CVec2 g_feGlyphSize[4];
extern CVec2 g_feAtlasSize[4];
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
    const CVec2 *o;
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
        GlyphUv(g_feGlyphUv[i], o[i].x, o[i].y, g_feGlyphSize[i].x, g_feGlyphSize[i].y, g_feAtlasSize[i].x, g_feAtlasSize[i].y);
    GlyphUv(g_feGlyphUv[3], o[3].x, o[3].y, g_feGlyphSize[3].x, g_feGlyphSize[3].y, g_feAtlasSize[3].x, g_feAtlasSize[3].y);
    UTF16 *p = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    Raw < UTF16 * > (0x30D4) = p;
    p = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    Raw < UTF16 * > (0x30D8) = p;
    {
        UTF16 **label = &Raw < UTF16 * > (0x30DC);
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 15; col++) {
                p = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 2;
                *label++ = p;
            }
        }
    }
    return true;
}

// FUNCTION: 0x000cdf80
void CB3OnScreenKeyboardComponent::Func_CDF80()
{
    Func_CF2E0(kFeKeyShift);
    if (m_page.type != 1 || m_page.index != 1)
        Func_CF0D0(false, kFeKeyShift);
}

// FUNCTION: 0x000cdfc0
void CB3OnScreenKeyboardComponent::SelectPage2()
{
    Func_CF2E0(kFeKeyCapsLock);
    if (m_page.type != 2 || m_page.index != 1)
        Func_CF0D0(false, kFeKeyCapsLock);
}

// FUNCTION: 0x000ce000
void CB3OnScreenKeyboardComponent::SelectPage3()
{
    Func_CF2E0(kFeKeySymbols);
    if (m_page.type != 3 || m_page.index != 1)
        Func_CF0D0(false, kFeKeySymbols);
}

// FUNCTION: 0x000ce040
void CB3OnScreenKeyboardComponent::SelectPage4()
{
    Func_CF2E0(kFeKeyAccents);
    if (m_page.type != 4 || m_page.index != 1)
        Func_CF0D0(false, kFeKeyAccents);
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

#include "core/vec4init.h"
extern CVec4F g_fe_4A33A0;              // 0x004A33A0 (the "text cell" marker colour)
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
    float limit = krTextEndX - krEntryMargin;
    float width = HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f;
    SKeyboardTextWindow *w = (SKeyboardTextWindow *)this;
    while (width > limit) {
        w->windowStart++;
        if (w->windowEnd == w->windowStart)
            break;
        CopyText(buf, w->windowStart, (int)(w->windowEnd - w->windowStart) + 1);
        width = HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f;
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
    float maxWidth = krTextEndX - krEntryMargin;
    float textWidth = HudFontTextWidth(g_graphicsManager.m_fontSmall, visibleText) * 29.0f;
    while (textWidth > maxWidth) {
        Raw<UTF16 *>(0x30D0)--;
        if (Raw<UTF16 *>(0x30D0) == Raw<UTF16 *>(0x30CC))
            break;
        CopyText(visibleText, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
        textWidth = HudFontTextWidth(g_graphicsManager.m_fontSmall, visibleText) * 29.0f;
    }
}

// FUNCTION: 0x000cff40 ?Func_CFF40@CB3OnScreenKeyboardComponent@@QAEXXZ
// Redraws the text: copies the part of the string that is shown into a buffer and sets the
// sprite offset (width of the shown text, -2); (-1, -1) while the widget is not active (this=ESI).
void CB3OnScreenKeyboardComponent::Func_CFF40()
{
    UTF16 buf[64];
    CopyText(buf, Raw<UTF16 *>(0x30D8), Raw<int>(0x0C) - (int)(Raw<UTF16 *>(0x30CC) - Raw<UTF16 *>(0x30D4)) + 1);
    float width = buf[0] != 0 ? HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f : 0.0f;
    CVec2 pos(width, -2.0f);
    Raw<CVec2>(0x6D8) = pos;
    if (!Raw<bool>(0x1E)) {
        CVec2 none(-1.0f, -1.0f);
        Raw<CVec2>(0x6D8) = none;
    }
}

// esc294: the side panel sits at (48, 200) and is 561 x 184 (0xCDB12: SetupPanelEx divides by ECX's (561, 184), ESI's (48, 200) is the anchor).
// q25x: Func_CDAD0 reads the constants at the top of the file (0x570DE4-0x570E6C), not a second set of its own.

// FUNCTION: 0x000cdad0 ?Func_CDAD0@CB3OnScreenKeyboardComponent@@QAE_ND@Z (esc604: matches once Func_CE2B0 has its real body and takes this=EDI, caller-pop, as in the game; the notes below are history. esc573 8 -> 6:the m_18/m_19 xor load order fixed by an early dead copy of the m_3208 store (permuter dp; `m_19 = m_18 = false` and swapped stores alone: 8); left: only the Func_CE2B0 call (this pushed vs the game's EDI: our CE2B0 is an MVP draft); best score 8 (esc319: 15 -> 8, the 0x4B-byte fill of 1 at +0x3080 is a byte loop, not memset: it gives the game's `lea edi` before `mov ecx`/`mov eax,0x01010101`; left: Func_CE2B0 this on the stack instead of EDI and the m_18/m_19 xor load order); esc294: behaviour fix, the panel's anchor is (48, y) and its size 561 x 184, the old body swapped them; size declared first then pivot, anchor gives the game's slots and stores); left: Func_CE2B0 is called with this on the stack (game EDI: our CE2B0 is a short MVP draft, so LTCG homes it differently; needs its real body), which also moves `lea edi,[+0x3080]`, and the m_18/m_19 load order of the xor (both operand orders and != compile the same); older notes:`int root = g_feTexDict.m_textureId;` loaded first (before the m_active stores) and reused for both Allocs took 49 -> 25; only slots/scheduling: frame 0x28, calls, conventions and all stores match; the game places the first block's CVec2 locals ascending (anchor, pivot, size at S+8/+0x10/+0x18) and the second block's as pivot, size, anchor, colour, ours reverses them; `push edi` goes after `inc eax` in the game; `lea edi,[+0x3080]` comes before the two ecx/eax loads of the 0x4B-byte fill; flag xor loads [+0x18] into DL first; tried: scoped blocks, member-wise stores, declaration orders, local array v[3] (worse), xor operand order)
// Builds the music-player panel: a 48-wide side panel and a 512x150 bar (the variant for arg
// is a little shorter / higher), resets the text editing state and the page selection.
bool CB3OnScreenKeyboardComponent::Func_CDAD0(char arg)
{
    float y = krPanelStartY;
    int root = g_feFade.m_texDict.m_textureId;
    m_active = true;
    m_0B = false;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
    m_48 = panel;
    if (arg)
        y = krRaisedPanelY;
    {
        CVec2 size(krInputKeysExtentX, krKeysSizeY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krKeysAnchorX, y);
        panel->SetupPanelEx(&anchor, &pivot, &size, 0x11F, 0);
    }
    CFeSpriteDef *bar = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_4C = bar;
    {
        float y = krInputBarTopY;
        if (arg)
            y = krRaisedBarBaseY;
        CVec4 colour;
        CVec2 anchor, size, pivot;
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f;
        size.x = krBarWidth;
        size.y = krBarRise;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = krBarInsetX;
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
            kb->Func_CF0D0(false, kFeKeyShift);
        }
    }
}

// The keys show their shifted characters: shift and caps lock cancel each other.
static __forceinline unsigned char KbShifted(const CB3OnScreenKeyboardComponent *kb)
{
    return kb->m_18 ^ kb->m_19;
}

// The shift key's new state (m55x: an int from two returns; the game has `xor ecx,ecx` in front of this one `sete` only).
static __forceinline int Toggled(bool on)
{
    if (on)
        return 0;
    return 1;
}

// FUNCTION: 0x000cf2e0 ?Func_CF2E0@CB3OnScreenKeyboardComponent@@QAEXUCFeIdPair@@@Z (MATCH m55x 156 -> 0, plain C++: (1) the special keys are named pairs, not elements of an array: only then are their loads free of the store `m_18 = false`, which lands behind the pushes in the joined tail; (2) Is() takes the pair by value (loads, never folded constants); (3) m_18 is a byte: the shift state is the raw xor, and the shift key's toggle an int from two returns (`xor ecx,ecx; sete cl`), whose block gives EBX to the zero. Keep the pair by value (g5: two ints read through &type lost the parameter) and the drop-shift step after each call, behind the typing (esc472).)
// A key cell (type = key group, index = key in it) was pressed on the on-screen keyboard.
// Shift/caps cells toggle the modifier flags, the special cells edit the shown text, any other
// cell types its character (CFA90); the modifier/key caption cells are rebuilt when the flags
// changed and the cursor cell is redrawn. this=EAX; `type` and `index` are the two words of a
// CFeIdPair passed by value (the pair's address is taken for Is()).
// g5: was (int type, int index) with the pair read through (CFeIdPair *)&type: undefined, and the compiler
// stored altState over the low byte of `index`'s slot, so the symbols and cursor keys were not recognised.
void CB3OnScreenKeyboardComponent::Func_CF2E0(CFeIdPair page)
{
    unsigned char shiftState = KbShifted(this);
    bool altState = m_1A;
    bool symState = m_1B;
    if (Raw<bool>(0x3080 + page.type * 15 + page.index) == false)
        return;
    if (page.type == 1 && page.index == 1) {
        m_18 = Toggled(m_18);
    } else if (page.type == 2 && page.index == 1) {
        m_19 = !m_19;
    } else if (page.type == 3 && page.index == 1) {
        m_1A = !altState;
        m_1B = false;
    } else if (page.Is(kFeKeyAccents)) {
        m_1B = !symState;
        m_1A = false;
    } else if (page.Is(kFeKeyLeft)) {
        if (Raw<int>(0x0C) > 0) {
            KbCursorLeft(this);
            Raw<bool>(0x1E) = true;
            Raw<float>(0x20) = 0.0f;
        }
    } else if (page.Is(kFeKeyRight)) {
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

#include "core/vec4init.h"
extern SVec4Init g_feKeyHighlightData;  // 0x00407930 (the selected key's background: 100,18,26)
#define g_feKeyHighlight ((CVec4 &)g_feKeyHighlightData)
extern SVec4Init g_feKbIconColourData;  // 0x00407950 (white)
#define g_feKbIconColour ((CVec4 &)g_feKbIconColourData)
#include "core/vec2init.h"
extern SVec2Init g_feKbIconSizeData[];  // 0x00407A40 (21x23.8, 21x23.8, 21x21, 21x21)
#define g_feKbIconSize ((CVec2 *)g_feKbIconSizeData)

static __forceinline SFeKeyCell &KeyCell(CB3OnScreenKeyboardComponent *w, int i)
{
    return ((SFeKeyCell *)((char *)w + 0x5D0))[i];
}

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
        Utf8ToUnicode("|", cursor, 2);                  // 0x003AC6C8 (q37x: a string of the function, it stands among the strings)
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
            Raw<CFeArrowCell>(0x3000).tint = g_feFade.m_selected;
        } else if (key.type == 4 && key.index == 14) {
            Raw<CFeArrowCell>(0x3040).colour = g_feKeyHighlight;
            Raw<CFeArrowCell>(0x3040).tint = g_feFade.m_selected;
        } else {
            KeyCell(this, key.type * 15 + key.index).box.colour = g_feKeyHighlight;
            KeyCell(this, key.type * 15 + key.index).text.m_20 = g_feFade.m_selected;
        }
    } else if (key.type == 1 && key.index == 1 && m_18) {
        KeyCell(this, 16).box.colour = g_feKeyHighlight;
        KeyCell(this, 16).box.colour.w = 0.25f;
        KeyCell(this, 16).text.m_20 = g_feFade.m_selected;
        KeyCell(this, 16).text.m_20.w = 0.5f;
    } else if (key.type == 2 && key.index == 1 && m_19) {
        KeyCell(this, 31).box.colour = g_feKeyHighlight;
        KeyCell(this, 31).box.colour.w = 0.25f;
        KeyCell(this, 31).text.m_20 = g_feFade.m_selected;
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

// m55x: the keyboard's own arrays as members. The game's compiler knew that the stores of the grid header lie apart; through Raw<T>(offset) each
// store waits for the one before it and the header comes out in another order.
struct SKbLayout
{
    char         m_00[0x28];
    SFeKbGrid    grid;                          // +0x28
    char         m_48[0x50 - 0x48];
    SFeKbMetric  rows[5];                       // +0x50
    SFeKbMetric  cols[15];                      // +0x8C
    SFeKbCell    cells[75];                     // +0x140
    char         m_4C4[0x4D0 - 0x4C4];
    CFeIconData  icons[4];                      // +0x4D0 the button icons in column 0
    SFeKeyCell   keys[75];                      // +0x5D0
    CFeArrowCell arrows[2];                     // +0x3000 cursor left / right
    char         m_3080[0x30D8 - 0x3080];
    UTF16       *shown;                         // +0x30D8 the entered text as it is drawn
    UTF16       *labels[75];                    // +0x30DC
};
typedef char CheckOffs_SKbLayout[offsetof(SKbLayout, keys) == 0x5D0 && offsetof(SKbLayout, labels) == 0x30DC ? 1 : -1];

// m55x: the button icons' cells are named pairs too, like the special keys (compared with plain numbers the compiler folds the whole cell index away).
static const CFeIdPair kKbShiftIcon = { 1, 0 };
static const CFeIdPair kKbCapsLockIcon = { 2, 0 };
static const CFeIdPair kKbSymbolsIcon = { 3, 0 };
static const CFeIdPair kKbAccentsIcon = { 4, 0 };
// (q18x) both tables behind the pairs, in the game's order
extern const CFeIdPair kFeKeyShift = { 1, 1 };           // 0x003973C4
extern const CFeIdPair kFeKeyCapsLock = { 2, 1 };
extern const CFeIdPair kFeKeySymbols = { 3, 1 };
extern const CFeIdPair kFeKeyAccents = { 4, 1 };
extern const CFeIdPair kFeKeyBackspace = { 3, 9 };
extern const CFeIdPair kFeKeySpace = { 4, 2 };
extern const CFeIdPair kFeKeyDone = { 4, 8 };
extern const CFeIdPair kFeKeyLeft = { 4, 12 };
extern const CFeIdPair kFeKeyRight = { 4, 14 };
extern const CFeIdPair kFeKey2_11 = { 2, 11 };
extern const char kKbIconTexture[4][9] = { "TButton", "TButton", "Buttons", "Buttons" };     // 0x00397414

static __forceinline int KeyIndex(const CFeIdPair &key) { return key.type * 15 + key.index; }
static __forceinline bool KeyIs(const CFeIdPair &key, CFeIdPair o) { return key.type == o.type && key.index == o.index; }

// A cursor key (4,12) / (4,14): a text-style cell with a left or right arrow.
static __forceinline void KbInitArrow(SKbLayout &k, int n, bool right)
{
    k.arrows[n].colour = g_fe_4A33A0;
    k.arrows[n].size = CVec2(29.0f, 29.0f);
    k.arrows[n].m_38 = 0;
    k.arrows[n].visible = true;
    k.arrows[n].pointsRight = right;
    k.arrows[n].tint = g_feFade.colour;
    k.arrows[n].arrowScale = CVec2(0.5f, 0.5f);
}

// A button icon in column 0: drawn by DrawFeIcon from the glyph's texture and UVs. A macro: as an inline function the dictionary is loaded too early.
#define KbInitIcon(n_, dict_)                                          \
    do {                                                               \
        k.cells[KeyIndex(key)].draw = (void *)DrawFeIcon;              \
        k.cells[KeyIndex(key)].data = &k.icons[n_];                    \
        k.icons[n_].size = g_feKbIconSize[n_];                         \
        k.icons[n_].colour = g_feKbIconColour;                         \
        k.icons[n_].texture = (dict_)->Find(kKbIconTexture[n_]);       \
        k.icons[n_].uv0 = g_feGlyphUv[n_].min;                         \
        k.icons[n_].uv1 = g_feGlyphUv[n_].max;                         \
        k.icons[n_].pivot = CVec2(0.5f, 0.5f);                         \
    } while (0)

// FUNCTION: 0x000ce2b0 ?Func_CE2B0@CB3OnScreenKeyboardComponent@@QAEXXZ (MATCH m55x 134 -> 0, plain C++: the cell index is written out everywhere (KeyIndex(key), no `row` and no index variable: the compiler's own common
// subexpression is what the game has in EBX and [esp+0x14]), the cells are compared with NAMED pairs, the arrays are members (SKbLayout), and the four texture names are one char[4][9]. m28w's named floats are not needed any more.
// Lays the keyboard out: the 5 x 15 grid (row/column metrics, per-cell callbacks), the four button-icon cells of column 0
// (L / R / black / white), the arrow cells (4,12) / (4,14) and every key cell's defaults; row 0 is the text field (cell (0,1), 516 wide, with the cursor).
void CB3OnScreenKeyboardComponent::Func_CE2B0()
{
    SKbLayout &k = *(SKbLayout *)this;
    k.grid.rows = 5;
    k.grid.cols = 15;
    k.grid.rowv = k.rows;
    k.grid.colv = k.cols;
    k.grid.cells = k.cells;
    k.grid.arg = 0;
    k.grid.maxSize = CVec2(-1.0f, -1.0f);
    k.rows[0].offset = 0.0f; k.rows[0].extent = 29.0f; k.rows[0].flexible = false;
    k.rows[1].offset = 9.0f; k.rows[1].extent = 29.0f; k.rows[1].flexible = false;
    k.rows[2].offset = 4.0f; k.rows[2].extent = 29.0f; k.rows[2].flexible = false;
    k.rows[3].offset = 4.0f; k.rows[3].extent = 29.0f; k.rows[3].flexible = false;
    k.rows[4].offset = 4.0f; k.rows[4].extent = 29.0f; k.rows[4].flexible = false;
    k.cols[0].offset = 0.0f; k.cols[0].extent = 29.0f; k.cols[0].flexible = false;
    k.cols[1].offset = 2.0f; k.cols[1].extent = 76.0f; k.cols[1].flexible = false;
    CFeIdPair key;                              // type = row, index = column
    for (key.index = 2; key.index < 15; key.index++) {
        if (key.index == 1 || key.index == 12)
            k.cols[key.index].offset = 9.0f;
        else
            k.cols[key.index].offset = 4.0f;
        k.cols[key.index].extent = 29.0f;
        k.cols[key.index].flexible = false;
    }
    for (key.type = 0; key.type < 5; key.type++) {
        for (key.index = 0; key.index < 15; key.index++) {
            // Row 0 is the text field alone, in cell (0,1); the wide keys leave the cells behind them unused.
            if (key.type == 0 && key.index != 1)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 3 && key.index > 9 && key.index < 12)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 4 && key.index > 2 && key.index < 8)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 4 && key.index > 8 && key.index < 12)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 2 && key.index == 11)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.index > 0)
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbShiftIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbCapsLockIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbSymbolsIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbAccentsIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else
                k.keys[KeyIndex(key)].enabled = false;

            if (KeyIs(key, kFeKeyLeft) || KeyIs(key, kFeKeyRight)) {
                k.cells[KeyIndex(key)].draw = (void *)FeDrawArrowCell;
                if (key.index == 12) {
                    k.cells[KeyIndex(key)].data = &k.arrows[0];
                    KbInitArrow(k, 0, true);
                } else {
                    k.cells[KeyIndex(key)].data = &k.arrows[1];
                    KbInitArrow(k, 1, false);
                }
            } else if (KeyIs(key, kKbShiftIcon)) {          // L and R come from the front end's dictionary ..
                KbInitIcon(0, g_feTextures);
            } else if (KeyIs(key, kKbCapsLockIcon)) {
                KbInitIcon(1, g_feTextures);
            } else if (KeyIs(key, kKbSymbolsIcon)) {        // .. black and white from the HUD's
                KbInitIcon(2, g_hudTextures);
            } else if (KeyIs(key, kKbAccentsIcon)) {
                KbInitIcon(3, g_hudTextures);
            } else {
                k.cells[KeyIndex(key)].draw = (void *)FeKeyCellDraw;
                k.cells[KeyIndex(key)].data = &k.keys[KeyIndex(key)];
            }

            k.cells[KeyIndex(key)].measure = FeKeyCellMeasure;
            k.keys[KeyIndex(key)].cursorOffset = CVec2(-1.0f, -1.0f);
            k.keys[KeyIndex(key)].fixedSize = false;
            k.keys[KeyIndex(key)].offset = CVec2(0.0f, 0.0f);
            k.keys[KeyIndex(key)].box.colour = g_fe_4A33A0;
            k.keys[KeyIndex(key)].text.m_20 = g_feFade.colour;
            *(CVec2 *)&k.keys[KeyIndex(key)].text.m_30 = CVec2(0.5f, 0.5f);
            *(float *)&k.keys[KeyIndex(key)].text.m_40 = 25.0f;
            k.keys[KeyIndex(key)].text.m_44 = (int)g_graphicsManager.m_fontSmall;
            k.keys[KeyIndex(key)].text.m_4c = 0;
            k.keys[KeyIndex(key)].text.m_text = (const char *)k.labels[KeyIndex(key)];
            if (key.index == 1) {
                if (key.type == 0) {
                    // the text field
                    *(float *)&k.keys[KeyIndex(key)].text.m_40 = 29.0f;
                    *(CVec2 *)&k.keys[KeyIndex(key)].text.m_30 = CVec2(0.0f, 0.5f);
                    k.keys[KeyIndex(key)].box.size = CVec2(516.0f, 29.0f);
                    k.keys[KeyIndex(key)].fixedSize = true;
                    k.keys[KeyIndex(key)].offset = CVec2(5.0f, -1.0f);
                    k.keys[KeyIndex(key)].text.m_text = (const char *)k.shown;
                } else {
                    k.keys[KeyIndex(key)].box.size = CVec2(76.0f, 29.0f);
                }
            } else if (KeyIs(key, kFeKeySpace)) {
                k.keys[KeyIndex(key)].box.size = CVec2(194.0f, 29.0f);
                k.keys[KeyIndex(key)].fixedSize = true;
            } else if (KeyIs(key, kFeKeyDone)) {
                k.keys[KeyIndex(key)].box.size = CVec2(128.0f, 29.0f);
                k.keys[KeyIndex(key)].fixedSize = true;
            } else if (KeyIs(key, kFeKeyBackspace)) {
                k.keys[KeyIndex(key)].box.size = CVec2(95.0f, 29.0f);
                k.keys[KeyIndex(key)].fixedSize = true;
            } else {
                k.keys[KeyIndex(key)].box.size = CVec2(29.0f, 29.0f);
            }
        }
    }
    k.keys[1 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9D0 / 4];      // Shift
    k.keys[2 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9D4 / 4];      // Caps Lock
    k.keys[3 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9E0 / 4];      // Symbols
    k.keys[4 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9DC / 4];      // Accents
    k.keys[3 * 15 + 9].text.m_text = (const char *)g_textBank->strings[0x9F0 / 4];      // Backspace
    k.keys[4 * 15 + 2].text.m_text = (const char *)g_textBank->strings[0x9EC / 4];      // Space
    k.keys[4 * 15 + 8].text.m_text = (const char *)g_textBank->strings[0x9F4 / 4];      // Done
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
SVec4Init g_feKeyHighlightData(0.39215687f, 0.07058824f, 0.101960786f, 1.0f); // 0x00407930
CVec2 g_unread407940(29.0f, 29.0f);                      // 0x00407940 (q38x: a glyph size; nothing reads it)
SVec4Init g_feKbIconColourData(1.0f, 1.0f, 1.0f, 1.0f);  // 0x00407950
CVec2 g_feGlyphOrigins[5][4] = {                         // 0x00407960
    { CVec2(0.0f, 0.0f), CVec2(0.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(15.0f, 0.0f), CVec2(15.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(30.0f, 0.0f), CVec2(30.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(45.0f, 0.0f), CVec2(45.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(60.0f, 0.0f), CVec2(60.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
};
CVec2 g_feGlyphSize[4] = { CVec2(13.0f, 15.0f), CVec2(13.0f, 15.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f) };          // 0x00407A00
CVec2 g_feAtlasSize[4] = { CVec2(128.0f, 32.0f), CVec2(128.0f, 32.0f), CVec2(128.0f, 64.0f), CVec2(128.0f, 64.0f) };      // 0x00407A20
SVec2Init g_feKbIconSizeData[4] = {                      // 0x00407A40
    SVec2Init(21.0f, 23.8f), SVec2Init(21.0f, 23.8f), SVec2Init(21.0f, 21.0f), SVec2Init(21.0f, 21.0f),
};
CVec4F g_fe_4A33A0(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A33A0
// ==== end of data ====
