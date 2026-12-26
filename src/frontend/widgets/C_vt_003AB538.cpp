// Front-end widgets / presentation (config/tu_split.csv tu 310, 0xD0860-0xD2C40: headers
// H1 H2 H3 H5 H4 H6 H7). A text-box / list widget (g_widgetMgr+0x68F0, CB3MessageBoxComponent) and the
// string formatters its screen uses.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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

const float krTextLineScale = 0.6f;

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/rdataconst.h"
#include <stdio.h>
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "cg1/raceclock.h"              // CDateTime
#include "game/raceobj.h"                // g_race.input
#include "core/conv.h"
#include "gamemodes/savestate.h"      // g_saveDevice
#include "score/scoremessage.h"          // FormatInt
#include "cg1/fenode.h"                  // HudFontTextWidth
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 309 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krStatRowGap     = 16.0f;
const float krStatTextInset  = 30.0f;
const float krStatGapRows    = 2.0f;
const float krSlideShare     = 0.6f;
const float krStatPanelWidth = 400.0f;
const float krHalfPivot      = 0.5f;
const float krStatTextSize   = 24.0f;

const CVec2 kUpperBoxPosition(64.0f, 112.0f);                           // 0x00407C50
const CVec2 kUpperBoxSize(513.0f, 241.0f);                              // 0x00407C58
const CVec2 kUpperBoxCentre(320.0f, 240.0f);                            // 0x00407C60
const CVec2 kScreenCentre(320.0f, 240.0f);                              // 0x00407C68
const float krMessageTotalWidth = kUpperBoxSize.x - krStatRowGap * 2.0f; // 0x00571074 481
const float krBoxStatGap = krStatRowGap;                                // 0x005710B8 16
extern const float krOpenWindow = 1.0f - krTextLineScale;               // 0x00571124 0.4
extern const float krSlideRateInPixels = 1.0f / krOpenWindow;           // 0x005710F0 2.5
const float krSaveLabelShare = krTextLineScale;                         // 0x005710C0 0.6
CVec2 kPromptPadding(4.0f, 4.0f);                                       // 0x00407C70
const CVec2 kPromptIconSize(42.0f, 32.0f);                              // 0x00407C78
const float krBoxBarBoxHeightPixels = krSaveLabelShare * 40.0f + kPromptPadding.x; // 0x00571118 28
const int kStatSize = (int)(krStatTextSize + krStatGapRows);            // 0x005710B0 26
const CVec2 kStatLabelPivot(0.0f, 0.5f);                                // 0x00407C80
const CVec2 kStatValuePivot(1.0f, 0.5f);                                // 0x00407C88

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants309(float r) { return r * krStatTextInset + r * krSlideShare + r * krStatPanelWidth + r * krHalfPivot + r * krMenuGapX + r * krPopupWidth; }

// Per-TU constants (their own .bss copies with dynamic initialisers; 0x571098, 0x571118).

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0
int  NewestSaveSlot();                  // 0x000D29C0

#include "core/vec2init.h"

// A UTF-16 argument for WStrFormat: either a caller's string or a decimal number (0xD2B90, 0xD2A90).
struct SWStrArg
{
    UTF16        buf[30];
    const UTF16 *text;

    explicit SWStrArg(unsigned value)
    {
        char tmp[0x20];
        text = 0;
        sprintf(tmp, "%u", value);
        Utf8ToUnicode(tmp, buf, 30);
    }
    const UTF16 *Get() { return text ? text : buf; }
};

// One entry of the widget's item table (+0x10, 8 bytes each).
struct SMenuItem
{
    const unsigned short *text;
    bool                  highlighted;
    bool                  m_05;
};
#include "profile/calculateddata.h"

// FUNCTION: 0x000d0860 ?Func_D0860@CB3MessageBoxComponent@@ (i4x 27 -> MATCH: `text` read into a local that CONV_STACK pins; no parameter pinned. History: w3 coordinator: `__fastcall` on the header declaration, this definition and the screens_019.kb.cpp stand-in (w2b's merge item) stays 27, with textId read from the stack and ECX pushed: reverted; esc590 30 -> 27: CONV_STACK(c) + the driver's call from an aligned NEED helper under a provider (the game's caller 0x7F1E0 is aligned; D0860 pads with push ecx) give the game's shape: one register param, four on the stack, ret 0x10, push ecx/pop ecx; but LTCG picks b (ECX) for the register, never textId (EDX in the game). Tried in esc590 (D0890 convention SAME): orders (a,b,textId,..) and (textId,a,b,..), CONV_STACK on b+c / a+c / b+c with a text local first (b+c: all five on the stack, ret 0x14), all-constant driver args like the game (0x8BD,1,1,0,0: still b=ECX, c=AL without CONV_STACK(c)); a register param seems to be chosen among b/c only; esc588: with Func_D0890's convention now the game's (this=EBX), 30: ours takes textId=ECX and c=EAX with three on the stack (the game textId=EDX, four on the stack, dead push ecx/pop ecx); CONV_STACK on a/b/flag/c (35) puts textId on the stack too; c is bool now; earlier notes: the game takes only the text id in EDX with all four other arguments on the stack (and a dead push ecx); we put two of them in EAX/ECX; tried: text id first/second/third/fourth/last, CONV_STACK on a/b/c, two leading dummy params, aligned frame in the driver; sv6_04: CallD0860 helper with ALIGN_PROVIDER (no change), dropping Func_D0890's CONV_STACKs (27), D0860 called from a plain noinline helper off HarnessEntry with no CVec2 (30, but then Func_D0890 takes this=EBX direct as in the game; the constant args 1,1 folded); suspect: our Func_D0890 takes this on the stack because of the CVec2 driver frame above it (R7d), fix D0890's entry first, then call D0860 from an unaligned helper with varied args; esc228: not a declaration order case: ours pushes `this` for Func_D0890 (which takes it on the stack, no `and esp,-16`, 925), the game's this=EBX/textId=EDX entry is D0890's EBX this passed through; fix D0890's frame first; best score 24)
void CB3MessageBoxComponent::Func_D0860(int textId, int a, int b, bool flag, bool c)
{
    // i4x: the string is a local whose address escapes (the game's dead `push ecx` is its home), so VC reads it before
    // the other arguments; that alone gives textId = EDX and the other four on the stack.
    const unsigned short *text = g_textBank->strings[textId];
    CONV_STACK(text);
    Func_D0890(flag, a, text, b, c);
}

// esc44 wrapper (esc73): Func_D0890 realigns (CVec2 locals in its own body); its direct call of Func_D19F0 ->
// FormatInt 0x589E0 -> WStrFormat 0x1B2FF0 took WStrFormat's EBX param (arg4) away in the whole program.
static __forceinline int MsgBoxFillItems(CB3MessageBoxComponent *box, unsigned sel)
{
    return box->Func_D19F0(sel);
}

static __forceinline void MsgBoxItemLabel(CB3MessageBoxComponent *self, bool flag, int index, float x);
static __forceinline void MsgBoxSelBar(CB3MessageBoxComponent *self, float t);

// esc588: the game expands CFeTexDict::Alloc 0x1C6850 in Func_D0890's item loop and selection-bar block
// (the first two Allocs stay calls) and CFeSpriteDef::SetupFontText 0x1C1B20 in the item labels (only
// HudFontTextWidth 0x1C0F50 is called). TU-local copies of those bodies (render2d_006 FeMoveBlock / Alloc,
// render2d_005 SetupFontText).
static __forceinline CFeBlock *MsgBoxMoveBlock(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *b = heap->freeList;
    if (!b)
        return 0;
    heap->freeList = b->next;
    if (b->next)
        b->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        b->next = used;
    } else {
        b->next = used;
        used->prev = b;
    }
    list->used = b;
    return b;
}

static __forceinline CFeSpriteDef *MsgBoxAlloc(int parent, int layer)
{
    CFeBlock *block = MsgBoxMoveBlock(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

static __forceinline void MsgBoxFontText(CFeSpriteDef *spr, CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                         const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                         float height)
{
    float w = HudFontTextWidth(font, text);
    // f2d: the font and the text go through ONE pointer to the invSize pair (two named slot pointers stored the
    // font first; the game's inlined copy stores the text, then the font: 7 -> MATCH)
    void **slots = (void **)&spr->invSize;
    float *invWidth = (float *)&spr->m_28;
    PFN_FeSpriteDraw *drawSlot = &spr->draw;   // esc590: a named slot keeps the store before the 1/size divides
    slots[0] = font;
    slots[1] = (void *)text;
    float sw = w * height;
    *invWidth = 1.0f / w;
    CVec2 sz(sw, height);
    CVec2 off(*pivot * CVec2(sw, height));
    spr->pos = *anchor - off;
    spr->size = sz;
    spr->colour = *colour;
    *drawSlot = draw;
}

// esc447: the bodies of Func_D1830 / Func_D1930 as __forceinline helpers: the game expands both in Func_D0890
// (no call there) and calls them out of line from 0xD0D80 and the others.
static __forceinline void MsgBoxItemLabel(CB3MessageBoxComponent *self, bool flag, int index, float x)
{
    float y = self->Raw<CVec2 *>(0x88)->y + self->Raw<float>(0xF4) + 15.0f;
    y += (float)index * 32.0f;
    int style = (flag != 0);
    if (self->Raw<bool>(0x6C) && self->Raw<SMenuItem>(0x10 + index * 8).highlighted)
        style = 2;
    float height;
    if (flag) {
        self->Raw<float>(0x64) = 0.0f;
        height = krMenuGapY;
    } else {
        height = g_k3A7964;
    }
    CFeSpriteDef *spr = self->Raw<CFeSpriteDef *>(0x38 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    MsgBoxFontText(spr, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style],
                   self->Raw<SMenuItem>(0x10 + index * 8).text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

static __forceinline void MsgBoxSelBar(CB3MessageBoxComponent *self, float t)
{
    CFeSpriteDef *sel = self->Raw<CFeSpriteDef *>(0x38 + self->Raw<unsigned short>(0x0C) * 4);
    float x = ((sel->size.x + krBoxBarBoxHeightPixels) - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y = self->Raw<CVec2 *>(0x88)->y + self->Raw<float>(0xF4) + 15.0f;
    y += (float)self->Raw<unsigned short>(0x0C) * 32.0f;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)self->Raw<CFeSpriteDef *>(0x4C))->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - x) + krBoxBarBoxHeightPixels * 0.5f) * 0.5f, x, &g_feFade.m_white);
}

// FUNCTION: 0x000d0890 ?Func_D0890@CB3MessageBoxComponent@@
// f2d 7 -> MATCH: MsgBoxFontText stores the font and the text through one `void **slots` pointer to invSize.
// (formerly NONMATCHING w3d 10 -> 7 (permuter 540 s): the text-box block nested as `if (mode != 5) { if (mode != 6) {..} }` and tpos.y assigned after tpos.x (stores x, x, y as the game); left: the label's text store before the font store (a swap in MsgBoxFontText: 185 again); esc590 29 -> 10: the draw store through a named pointer local in MsgBoxFontText (`*drawSlot = draw`, like the font/text/1-over-w slots; the plain member store was sunk below the 1/size divides, and that also swapped XMM4/XMM5 for 30.0/320.0 in the loop: 29 -> 15), the text-box pivot/pos written member by member (pivot.y first, pos.y, pivot.x, pos.x: 23 -> 18, with the draw slot 10). Left: the game stores the label's text before the font (every text-first form: 185, the font gets spilled across HudFontTextWidth and the store sinks; tried direct casts, declaration orders, a text copy local), and pivot.x/pos.x/pos.y store order after the pushes (game x, x, y; ours y, x, x; `float ty` first 13, x-x-y 23, x-y-x 16). Permuter 900 s at 29 found nothing. esc588 731 -> 29, conv SAME (this=EBX, flag=CL, four on the stack, ret 0x10). Fixed: the game expands CFeTexDict::Alloc in the item loop and the bar block (TU-local MsgBoxAlloc; the first two Allocs stay calls) and SetupFontText in the labels (MsgBoxFontText, only HudFontTextWidth called): that was the missing 0x135 bytes; wide is a bool (byte test), panelFlags = 0x1B set at the top, `size` assigned (copied out of the return slot), Func_D19F0 returns int (no movzx), +0x70 is a CVec2 store, the text-heap bump `t = g; g += n`, returns true (`mov al,1`); in the driver: unaligned direct callers (this=EBX), g_graphicsManager.m_font escaped, SetupTextBox stand-in with the game's write set. Left: XMM4/XMM5 swapped for 320.0/30.0 in the loop, the label's font store after the text store and the draw store scheduled earlier in the game, the text-box pivot.x stored after the pushes; tried: text-before-font with direct casts or named slots (frame +0x10), direct casts (39), tpos before tpivot (53). Before: p590 frame/this-on-stack notes; mvploop8 draft)
// Lays out the message box: mode (+0x90) 0 = text only, 1-4 = text and choices, 5 = choices only, 6 = save
// slots. The panel goes to +0x88, the text sprite to +0x8C, one label per item to +0x38.., the bar to +0x4C.
bool CB3MessageBoxComponent::Func_D0890(bool flag, int mode, const unsigned short *text, int sel, bool wide)
{
    CONV_STACK(mode);                   // this=EBX, flag=CL, the other four on the stack (as the driver's old stand-in)
    CONV_STACK(text);
    CONV_STACK(sel);
    CONV_STACK(wide);
    m_active = true;
    m_0B = false;
    int parent = g_feFade.m_texDict.m_textureId;
    int panelFlags = 0x1B;
    Raw<char>(0x90) = (char)mode;
    Raw<bool>(0x6C) = flag;
    Raw<float>(0xF4) = 0.0f;
    Raw<CFeSpriteDef *>(0x88) = g_feFade.m_texDict.Alloc(parent, m_layer);
    if (Raw<char>(0x90) != 5)
        Raw<CFeSpriteDef *>(0x8C) = g_feFade.m_texDict.Alloc(parent, m_layer + 1);
    if (Raw<char>(0x90) == 6) {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        Raw<unsigned short *>(0x5DC) = t;
    }
    Raw<CVec2>(0x70) = CVec2(0.0f, 0.0f);
    Raw<CFont *>(0x80) = g_graphicsManager.m_font;
    Raw<float>(0x7C) = 1.0f;
    Raw<float>(0x78) = g_k3A7964;
    Raw<short>(0x84) = -1;
    Raw<short>(0x86) = -1;
    for (int i = 0; i < 5; i++)
        Raw<CFeSpriteDef *>(0x38 + i * 4) = 0;
    int count = MsgBoxFillItems(this, (unsigned)sel);
    Raw<int>(0x50) = -1;
    Raw<float>(0x64) = -1.0f;
    CVec2 size;
    size = Func_D1E10(text, count);
    if (wide)
        panelFlags = 0x11B;
    CVec2 pivot(0.5f, 0.5f);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x88))->SetupPanelEx(&kScreenCentre, &pivot, &size, panelFlags, 0);
    for (int i = 0; i < count; i++) {
        Raw<CFeSpriteDef *>(0x38 + i * 4) = MsgBoxAlloc(parent, m_layer + 1);
        MsgBoxItemLabel(this, false, i, 320.0f);
    }
    if (Raw<char>(0x90) != 5) {
        if (Raw<char>(0x90) != 6) {
            CVec2 tpivot;                   // esc590: member by member (the game stores pivot.y before the pushes)
            tpivot.y = 0.0f;
            CVec2 tpos;
            tpivot.x = 0.5f;
            tpos.x = 320.0f;
            tpos.y = Raw<CFeSpriteDef *>(0x88)->pos.y + krBoxStatGap;    // w3d (permuter): x, x, y store order
            Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, &tpos, &tpivot, &g_feFade, text, &Raw<char>(0x70), 3, 0);
        }
    }
    if (Raw<char>(0x90) == 6)
        Func_D2020(Raw<int>(0x68));
    Raw<CFeSpriteDef *>(0x4C) = 0;
    if (count > 0) {
        Raw<CFeSpriteDef *>(0x4C) = MsgBoxAlloc(parent, m_layer + 1);
        MsgBoxSelBar(this, 0.0f);
    }
    return true;
}

// (p564: harness-visible; callees unresolved in the driver, /FORCE:UNRESOLVED)

// The selected label's pulse: `timer` counts up to 0.4 s; -1 switches it off.
static __forceinline float MsgBoxPulse(float timer)
{
    return timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
}

// Centres an item label on x = 320 (p: the caller's position temporary).
static __forceinline void MsgBoxCentreX(CFeSpriteDef *s, CVec2 &p)
{
    p = s->pos;
    p.x = 320.0f - s->size.x * 0.5f;
    s->pos = p;
}

// h9w 346 -> MATCH (~410 builds over hand-written alternatives; older history in docs/research/batches/w32f.md and
// w51c.md): signed ints for the cursor compares and loops (`Raw(0x50) >= 0`), the pulse through MsgBoxPulse and, in the
// 3/4 loop, through the sprite's draw data; `t` declared per case; one function-scope `i` for the loops of cases 5 and
// 3/4 (it puts the unrolled loop's counter in the slot case 2's clamp uses).
// FUNCTION: 0x000d0d80 ?Slot0@CB3MessageBoxComponent@@UAEXH@Z
// Per frame (dt on the stack). Phase 2: the items slide in from the left one after another, the bar
// follows. Phases 3/4: (once) every label is laid out again with the selected one highlighted; the
// items fade with the transition and the selected one pulses. Phase 5: a cursor move re-lays the old and
// new labels (and plays the move sound), and the selected label pulses for 0.4 s.
void CB3MessageBoxComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    if (!Raw<char>(0x90))
        return;
    const int n = Raw<unsigned short>(0x0E);
    if (n == 0)
        return;
    int i;
    CVec2 p;
    switch (g_feFade.m_phase) {
    case 2: {
        float step = 0.6f / (float)n;
        float t = g_feFade.m_progress;
        for (int i = 0; i < n; i++) {
            float slide = krOpenWindow;
            float rate = krSlideRateInPixels;
            float start = (float)i * step;
            float v = ClampF(t, start, start + slide);
            CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + i * 4);
            p = spr->pos;
            p.x = (320.0f - (1.0f - (v - start) * rate) * 400.0f) - spr->size.x * 0.5f;
            spr->pos = p;
        }
        Func_D1930(t);
        return;
    }
    case 5: {
        int cur = Raw<unsigned short>(0x0C);
        if (cur != Raw<int>(0x50)) {
            if (Raw<int>(0x50) < 0) {
                for (i = 0; i < n; i++)
                    MsgBoxCentreX(Raw<CFeSpriteDef *>(0x38 + i * 4), p);
            } else {
                Func_D1830(false, Raw<int>(0x50), 320.0f);
            }
            g_sfx.Func_141400();
            Raw<int>(0x50) = Raw<unsigned short>(0x0C);
            Func_D1830(true, Raw<int>(0x50), 320.0f);
            Func_D1930(1.0f);
        }
        if (Raw<float>(0x64) < 0.0f)
            return;
        Raw<float>(0x64) += dt;
        float v = MsgBoxPulse(Raw<float>(0x64));
        Raw<CFeSpriteDef *>(0x38 + Raw<int>(0x50) * 4)->m_2C = v;
        return;
    }
    case 3:
    case 4: {
        float t = g_feFade.m_progress;
        int sel = g_feFade.m_phase == 3 ? (int)Raw<unsigned short>(0x0C) : -1;
        if (Raw<int>(0x50) >= 0) {
            Raw<int>(0x50) = -1;
            for (i = 0; i < n; i++) {
                if (i == sel) {
                    Func_D1830(true, i, 320.0f);
                    Raw<CFeSpriteDef *>(0x38 + i * 4)->m_2C = -1.0f;
                } else {
                    Func_D1830(false, i, 320.0f);
                }
            }
        }
        float pulse, a;
        if (t < 0.5f) {
            a = t * 2.0f;
            pulse = 1.0f - a;
        } else {
            a = 1.0f;
            pulse = -1.0f;
        }
        for (i = 0; i < n; i++) {
            if (i == sel) {
                // The flash value +0x2C, through the label's draw data (+0x20), as the game (0xD1179).
                float *drawData = (float *)&Raw<CFeSpriteDef *>(0x38 + i * 4)->invSize;
                if (pulse < 0.0f)
                    drawData[3] = -1.0f;
                else
                    drawData[3] = pulse + 2.0f;
            } else {
                CVec4 c = Raw<CFeSpriteDef *>(0x38 + i * 4)->colour;
                if (Raw<bool>(0x6C) && Raw<bool>(0x14 + i * 8))
                    c = g_feFade.m_highlight;
                c.w = a;
                Raw<CFeSpriteDef *>(0x38 + i * 4)->colour = c;
            }
        }
        Func_D1930(t);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x000d1440 ?Release@CB3MessageBoxComponent@@UAEXXZ
// esc160 / f41e: the entry `push edi` is the pad of an aligned-entry NEED function (it keeps the three Free calls
// 8-aligned). Release itself held a deleted 8-aligned object: all 29 game callers call it aligned and 8 pad for
// it, while CFeTexDict::Free 0x1C68C0 is not W (a dead double there costs 14 link MATCHes, relink f41e_r1).
// CONV_ALIGN_NEED here: whole-program link 19 -> MATCH, 0 lost (relink f41e_r2).
// Slot 1: gives the box's sprites back to the layer heaps. The three pointer fields at +0x88/+0x8C/+0x4C
// go through the out-of-line FeFree; the item sprites (+0x38..+0x48) are freed by its inlined copy.
void CB3MessageBoxComponent::Release()
{
    CONV_ALIGN_NEED();
    m_active = false;
    g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x88));
    if (Raw<char>(0x90) != 5)
        g_feFade.m_texDict.Free(m_layer + 1, Raw<void *>(0x8C));
    if (Raw<void *>(0x4C)) {
        g_feFade.m_texDict.Free(m_layer + 1, Raw<void *>(0x4C));
        Raw<void *>(0x4C) = 0;
    }
    if (Raw<void *>(0x38)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x38), m_layer + 1);
        Raw<void *>(0x38) = 0;
    }
    if (Raw<void *>(0x3C)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x3C), m_layer + 1);
        Raw<void *>(0x3C) = 0;
    }
    if (Raw<void *>(0x40)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x40), m_layer + 1);
        Raw<void *>(0x40) = 0;
    }
    if (Raw<void *>(0x44)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x44), m_layer + 1);
        Raw<void *>(0x44) = 0;
    }
    if (Raw<void *>(0x48)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x48), m_layer + 1);
        Raw<void *>(0x48) = 0;
    }
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    Raw<void *>(0x88) = 0;
    Raw<void *>(0x8C) = 0;
}

// FUNCTION: 0x000d1660
// The list widget's input step (this=EDI; player and accept on the stack, ret 8): up/down move the
// cursor, back returns 12, accept/select returns the action code of the highlighted entry for the
// widget's mode (0..11), 13 = nothing happened.
int CB3MessageBoxComponent::Func_D1660(int a, bool b)
{
    char player = (char)a;
    if (!m_active || !Raw<char>(0x90))
        return 13;
    unsigned short &cur = Raw<unsigned short>(0xC);
    if (g_game.input.MenuUp(player) && cur != 0) {
        cur = cur - 1;
    } else if (g_game.input.MenuDown(player) && cur + 1 < Raw<unsigned short>(0xE)) {
        cur = cur + 1;
    } else {
        if (g_game.input.MenuBack(player))
            return 12;
        bool ok;
        if (!b)
            ok = g_game.input.MenuSelect(player);
        else
            ok = g_game.input.MenuAccept(player);
        if (!ok)
            return 13;
        int idx = cur;
        switch (Raw<signed char>(0x90)) {
        case 1:
            switch (idx) {
            case 0: return 0;
            case 1: return 1;
            }
            break;
        case 2:
            if (idx == 0)
                return 2;
            break;
        case 3:
            switch (idx) {
            case 0: return 2;
            case 1: return 3;
            }
            break;
        case 4:
            switch (idx) {
            case 0: return 4;
            case 1: return 5;
            }
            break;
        case 5:
            switch (idx) {
            case 0: return 4;
            case 1: return 6;
            case 2: return 7;
            case 3: return 8;
            }
            break;
        case 6:
            if (Raw<bool>(0x14 + idx * 8))
                break;
            switch (idx) {
            case 0: return 9;
            case 1: return 10;
            case 2: return 11;
            }
            break;
        }
        return 13;
    }
    if (Raw<signed char>(0x90) == 6)
        Func_D2020(cur);
    return 13;
}

// FUNCTION: 0x000d1830
// (the same body as MsgBoxItemLabel above: written out, as calling the helper cost the match, 0 -> 18)
void CB3MessageBoxComponent::Func_D1830(bool flag, int index, float x)
{
    float y = Raw<CVec2 *>(0x88)->y + Raw<float>(0xF4) + 15.0f;
    y += (float)index * 32.0f;
    int style = (flag != 0);
    if (Raw<bool>(0x6C) && Raw<SMenuItem>(0x10 + index * 8).highlighted)
        style = 2;
    float height;
    if (flag) {
        Raw<float>(0x64) = 0.0f;
        height = 40.0f;
    } else {
        height = g_k3A7964;
    }
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style], Raw<SMenuItem>(0x10 + index * 8).text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000d1930
// (the same body as MsgBoxSelBar above, written out for the same reason: 0 -> 27 through the helper)
void CB3MessageBoxComponent::Func_D1930(float t)
{
    CFeSpriteDef *sel = Raw<CFeSpriteDef *>(0x38 + Raw<unsigned short>(0x0C) * 4);
    float x = ((sel->size.x + krBoxBarBoxHeightPixels) - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y = Raw<CVec2 *>(0x88)->y + Raw<float>(0xF4) + 15.0f;
    y += (float)Raw<unsigned short>(0x0C) * 32.0f;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x4C))->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - x) + krBoxBarBoxHeightPixels * 0.5f) * 0.5f, x, &g_feFade.m_white);
}

// The list position pair {cursor, count}.
static __forceinline void SetListPos(unsigned short *pos, int cur, int count)
{
    pos[1] = (unsigned short)count;
    pos[0] = (unsigned short)cur;
}

// FUNCTION: 0x000d19f0 ?Func_D19F0@CB3MessageBoxComponent@@QAEHI@Z (MATCH i8x 30 -> 0: the driver escapes g_saveSpaceNeeded as the link does (the second loop's ESI / EDI: 30 -> 10), then the empty arm's plain `ok = true`; before: i7x 30 unchanged: the second slot loop storing through items[i] gives 24 here but 10 -> 26 in the whole-program link, not kept; i5x 223 -> 30, ~2,600 builds: `return mode ?
// count : 0` for the masked count; the {cursor, count} pair stored through a helper; mode 5's third text stored in each arm;
// the first slot loop as if / else-if / else with the label formatted in both arms through one function-level `n` and
// `ok = slot.profile.empty` in the empty arm (the game stores the constant 1 there: written as `true` VC takes the zero
// register away, 239); `for (i = 0;` in both loops on one `i` initialised at the top (`for (; ..)` in the first: 239).
// Left: that `ok` store, and label / item in ESI / EDI in the second loop (game EDI / ESI; 250 declaration and helper forms).
// Older: h18w 292 -> 223: the second slot loop's empty arm first; h11w 329 -> 292: the second slot loop formats the label in both arms instead of a goto, and stores profiles[i] first; other goto-free forms of the first loop were no better; older: w60b 374 -> 360: the function-scope `int i = 0;` is initialised at the top and the first slot loop continues from it (`for (; i < kNumSaveSlots; i++)`, the second keeps `i = 0`): VC then forms the zero register at entry (`xor edi,edi`: cur = 0 is `mov [esp+0xc],edi`, as the game's `mov [esp+0x10],ebx`), which the old `int i;` form never did; left: the register choice (zero in EDI, this in EBX, 1 in ESI where the game has zero EBX, this ESI, 1 EDI), `saves == 0` is still `test eax,eax` (the game `cmp eax,ebx`), loop 1's `i` is a stack slot [esp+0x14] shared with `count` (VC folds i == count == 3 after the loop; the game keeps both), and both loops keep `ok` in a stack byte (the game: BL in loop 2); tried: `for (; i ..)` in BOTH loops 355 but 257 insns vs 264 (the game re-zeroes loop 2), declaring i before count/cur (360, same); w51c 375 -> 374 (one function-scope `int i` for both slot loops, f35a): the cause is the web order, not statements: in the game EBX holds the constant 0 from the prologue (`xor ebx,ebx`; cur = 0 is `mov [esp+0x10],ebx`, `saves == 0` is `cmp eax,ebx`) and that register IS the first slot loop's `i` (`mov eax,ebx` = Validate(i), `lea ecx,[ebx+1]`, `inc ebx`), EDI holds the constant 1, ESI = this is the walked item pointer in both loops and `this` is reloaded from [esp+0x34] after them; ours keeps this in EBX through the loops, has no zero register and spills i to [esp+0x18]; the second loop's `ok` is BL in the game (i in [esp+0x1c]) and a stack byte in the first loop (ours: [esp+0x30] in both); esc588: returns int (the game's caller pushes EAX with no movzx); esc567 382 -> 380: the driver no longer escapes &g_saveJob.m_clustersNeeded (tools/escprune.py);structure and per-case stores match the game but register homes differ: the game keeps constants 0/1 in EBX/EDI and `this` in ESI (clobbered as the item pointer in the slot loops, reloaded from the stack slot after), ours keeps this in EBP, 1 in ESI, no zero register and spills the slot index; tried: int vs ushort count/cur, sel<=1 compare, CONV_STACK_THIS, goto-shared FormatInt tails)
// h9w 360 -> 329 (~580 builds): declarations cur, i, count; the menu item through a reference in both slot loops; mode
// 5's third text through MsgBoxPickText. The zero is now in EBX as in the game; left: `this` / the constant 1 in ESI / EDI (ours EDI / ESI), and `ok` in the dead
// parameter slot of `sel` where the game gives it a frame byte. No gain: CONV_STACK(sel), a counter per loop, the loops
// as inlined members, the item set-up through a helper.
// Fills the item table (+0x10, 8 bytes per item) for the box's mode (+0x90): the button labels,
// or, for the save-slot lists (mode 6), one entry per slot. Returns the item count (0 when the
// widget has no mode); the initial selection `sel` is clamped to the item count and stored at +0x0C.
int CB3MessageBoxComponent::Func_D19F0(unsigned sel)
{
    CONV_STACK_THIS();
    int count = 1;
    int cur = 0;
    int n;
    int i = 0;
    switch (Raw<char>(0x90)) {
    case 1:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x680 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x684 / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 2:
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x6a0 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        break;
    case 3:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x6a0 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x6b4 / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 4:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        if (g_feFade.m_screen == &g_screenMgr.m_s3184) {
            int saves = g_saveDevice.CountSaves(0);
            Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
            Raw<SMenuItem>(0x10).highlighted = !saves;
            Raw<SMenuItem>(0x10).m_05 = false;
            if (!saves)
                cur = 1;
        } else {
            Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
            Raw<SMenuItem>(0x10).highlighted = false;
            Raw<SMenuItem>(0x10).m_05 = false;
        }
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x65c / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 5:
        count = 4;
        cur = 3;
        if (sel <= 3)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x64c / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        if (((const char *)&g_options)[0x3F])       // i5x: a store per arm
            Raw<SMenuItem>(0x20).text = g_textBank->strings[0x654 / 4];
        else
            Raw<SMenuItem>(0x20).text = g_textBank->strings[0x658 / 4];
        Raw<SMenuItem>(0x20).highlighted = false;
        Raw<SMenuItem>(0x20).m_05 = false;
        Raw<SMenuItem>(0x28).text = g_textBank->strings[0x65c / 4];
        Raw<SMenuItem>(0x28).highlighted = false;
        Raw<SMenuItem>(0x28).m_05 = false;
        break;
    case 6: {
        count = 3;
        cur = Raw<int>(0x68) = NewestSaveSlot();
        const SProfileRecord *profiles[kNumSaveSlots];
        if (g_feFade.m_screen == &g_screenMgr.m_s17D8) {
            for (i = 0; i < kNumSaveSlots; i++) {
                SMenuItem &item = Raw<SMenuItem>(0x10 + i * 8);
                UTF16 *label = (UTF16 *)&Raw<char>(0x92 + i * 0x20);
                bool ok;
                SSaveSlot &slot = g_saveGame.m_slots[i];
                profiles[i] = &slot.profile;
                if (slot.profile.empty) {
                    ok = true;
                    n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                } else if (g_saveGame.Validate(i) == 2) {
                    WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                    ok = true;
                } else {
                    ok = slot.profile.empty != 0;
                    n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                }
                item.text = label;
                item.highlighted = ok;
                item.m_05 = false;
            }
        } else if (g_feFade.m_screen == &g_screenMgr.m_s17E4 || g_feFade.m_screen == &g_screenMgr.m_s1810) {
            for (i = 0; i < kNumSaveSlots; i++) {
                SSaveSlot &slot = g_saveGame.m_slots[i];
                profiles[i] = &slot.profile;
                SMenuItem &item = Raw<SMenuItem>(0x10 + i * 8);
                UTF16 *label = (UTF16 *)&Raw<char>(0x92 + i * 0x20);
                bool ok = false;
                if (slot.profile.empty) {       // h18w: the empty arm first (292 -> 223)
                    if (g_saveDevice.m_freeClusters < g_saveJob.m_clustersNeeded) {
                        WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                        ok = true;
                    } else {
                        int n = i + 1;
                        FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                    }
                } else if (g_saveGame.Validate(i) == 2) {
                    WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                    ok = true;
                } else {
                    ok = slot.profile.empty != 0;
                    int n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                }
                item.text = label;
                item.highlighted = ok;
                item.m_05 = false;
            }
        }
        break;
    }
    }
    SetListPos(&Raw<unsigned short>(0x0C), cur, count);
    return Raw<char>(0x90) ? count : 0;
}

// FUNCTION: 0x000d1e10 ?Func_D1E10@CB3MessageBoxComponent@@QAE?AUCVec2@@PBGH@Z
// MATCH w2b (permuter 13 -> 0): explicit parentheses `(g_fe_5710B8 * 2.0f) + x` (VC keeps an explicit grouping: without them 13), the case-0 box through the raw member with a function-scope `unsigned long` offset variable for the size.y re-read, case 5 as the chained store `Raw<float>(0xF4) = y = g_fe_5710B8`, case 6 `f = a*2; f += 5 * g_fe_5710B0`, default `(n - 1) * k` int-first. Was NONMATCHING esc296: game layout = default case computes f then falls into the rows tail at 0xD1ED4, case 6 computes f and jumps back into it (xmm0 = B8, xmm3 = 2.0 shared); a goto into the default's rows block (88) and a re-read sprite pointer / B8 local (19) don't help; convention, frame and every call match; only instruction order differs in the float tails: game loads 2.0 before the sprite pointer and keeps f in XMM1 across the shared rows tail of cases 6/default (cvtsi2ss after the mulss in case 6), ours loads ecx first and orders cvtsi2ss first; tried: operand swap in case 6 and case 0, f split into two statements either order (all score-neutral), goto-shared tail (worse), sprite-first locals; suspect: the original shares the 6/default tail through a phi the duplicated tails lose, or an inline helper; best score 19)
CVec2 CB3MessageBoxComponent::Func_D1E10(const unsigned short *text, int n)
{
    CONV_STACK(n);
    CVec2 result;
    result.x = kUpperBoxSize.x;
    float y;
    unsigned long boxOff;               // w2b: function scope (a block-local copy scores 13 against this form's MATCH)
    switch (Raw<char>(0x90)) {
    case 0: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        // w2b (permuter 13 -> 0): the box through the raw member, its size.y re-read through an offset variable
        boxOff = 0x8C;
        Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, &pos, &pivot, (const CFeFade *)&colour, text, &Raw<char>(0x70), 3, 0);
        y = (krBoxStatGap * 2.0f) + Raw<CFeSpriteDef *>(boxOff)->size.y;   // w2b: the parentheses matter (explicit grouping kept)
        Raw<float>(0xF4) = y;
        break;
    }
    case 5: {
        Raw<float>(0xF4) = y = krBoxStatGap;     // w2b: chained assignment (the separate `y = ..; store y` is 13)
        float k = (float)(n - 1);
        y += 40.0f;
        y += k * g_k3A7964;
        y += k * 2.0f;
        break;
    }
    case 6: {
        float f = (krBoxStatGap * 2.0f);
        f += 5 * kStatSize;
        float k = (float)(n - 1);
        y = krBoxStatGap + 40.0f;
        y += k * g_k3A7964;
        y += k * 2.0f;
        y += f;
        Raw<float>(0xF4) = f;
        break;
    }
    default: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, &pos, &pivot, (const CFeFade *)&colour, text, &Raw<char>(0x70), 3, 0);
        float f = (krBoxStatGap * 2.0f) + Raw<CFeSpriteDef *>(0x8C)->size.y;
        y = krBoxStatGap + 40.0f;
        y += (n - 1) * g_k3A7964;
        y += 2.0f * (n - 1);
        y += f;
        Raw<float>(0xF4) = f;
        break;
    }
    }
    result.y = y + 1.0f;
    return result;
}
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b, const unsigned *c);
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b);

// esc489: Func_D2020 is compiled everywhere now (was B3_MVP || B3_FINAL_DRAFTS: its harness build gave
// this=EDI/pos on the stack, ret 4, which cost Func_D1660 0xD1660's MATCH). Its convention (this=ECX copied to
// EDI, pos=EAX copied to ESI, caller-pop) needed (1) the record pointer and box centre computed after the
// ED140 call, the params pointer `&Raw(0x70)` re-taken at each use, rolled do-while line loops (the unrolled
// `for` kept a zero byte in EBX and spilled rec: no register left for pos), and (2) the harness callees with
// the game's conventions (harness/frontend/widgets/C_vt_003AB538.callees.cpp: the real Func_ED090 body,
// FromSeconds/ToLocalTime, ApplyProfile/ED6C0/SetupAnchoredRect stand-ins). Earlier (mvploop94, p568) tried:
// plain 4-float/8-byte locals, early `this` uses, no 16-class locals, ALIGN_NEED stand-ins for ED090/ED6C0.
// A styled table cell as the stat rows build it (CFeStyledCell of render2d_005.cpp: colour +0x20,
// pivot +0x30, height +0x40, font +0x44, text +0x48, style +0x4C; 0x50 bytes).
struct SStatCell
{
    char                  m_pad[0x20];
    CVec4                 colour;
    CVec2                 pivot;
    CVec2                 scale;
    float                 height;
    CFont                *font;
    const unsigned short *text;
    unsigned int          style;
};
// The table's draw record of one cell, and one row's label / value pair (+0x16C, five rows).
struct SStatCellRec
{
    void *draw, *drawText, *data;
};
struct SStatCellPair
{
    SStatCellRec label, value;
};
struct CFeIconXform;
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                                              // 0x001C4750

struct SPlainVec2 { float x, y; };      // a CVec2 without the 8-byte alignment
struct SPlainVec4 { float x, y, z, w; };

// One column/row descriptor of the stat table (12 bytes: offset, extent, flag).
struct SStatLine
{
    float         offset;
    float         extent;
    unsigned char flag;
};

// m23w: the statistics table inside CB3MessageBoxComponent (+0xF8..+0x5E0), as Func_D2020 fills it.
struct SStatTable
{
    CVec2         maxSize;              // +0xF8 (-1 = unlimited)
    int           rows, cols;           // +0x100
    SStatLine    *rowLine;              // +0x108
    SStatLine    *colLine;              // +0x10C
    SStatCellRec *cells;                // +0x110
    int           arg;                  // +0x114
};
struct SStatView
{
    char          m_00[0xF8];
    SStatTable    table;                // +0xF8
    SStatLine     rowLine[5];           // +0x118
    SStatLine     colLine[2];           // +0x154
    SStatCellRec  cells[5][2];          // +0x16C [row][label / value]
    char          m_1e4[0x1F0 - 0x1E4];
    SStatCell     text[2][5];           // +0x1F0 [label / value][row]
    char          m_510[0x5DC - 0x510];
    int           m_5dc;                // +0x5DC
};
typedef char CheckLayout_SStatView[(int)&((SStatView *)0)->cells == 0x16C && (int)&((SStatView *)0)->text == 0x1F0 && (int)&((SStatView *)0)->m_5dc == 0x5DC ? 1 : -1];

// esc44 wrappers (esc72): Func_D2020 realigns (the CVec4 colour copy); its direct calls into FormatThreeNumbers /
// FormatTwoNumbers -> WStrFormat took EBX (WStrFormat's arg4) away in the whole program.
static __forceinline void FormatThreeNumbersW(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b,
                                              const unsigned *c)
{
    FormatThreeNumbers(a, dst, fmt, b, c);
}

static __forceinline void FormatTwoNumbersW(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b)
{
    FormatTwoNumbers(a, dst, fmt, b);
}

// esc600: IntToWStr written in an inline candidate. The aligned Func_D2020's two direct calls took IntToWStr's dst
// out of EAX for the whole program (sublink string_001 + this TU; the game keeps EAX). Same rule as worldtime's
// RaceMsgDigits (esc598); 0xD2020's harness score 1323 -> 1316.
static __forceinline void MsgBoxDigits(UTF16 *p, unsigned n, UTF16 sep)
{
    IntToWStr(p, n, 1, sep);
}

// w32f: the game expands CB3TableComponent::Func_ED090 (flags 2) inside Func_D2020 (0xD274C..0xD29AC) and keeps the
// out-of-line 0xED090 for its other callers: a TU-local forceinline copy of the body (the w32c rule).

// 0x1C6850 CFeTexDict::Alloc and 0xFAD30 CFeSpriteSetup::SetupPanelEx are expanded inside Func_D2020 too (the
// other callers keep the calls): TU-local copies of the bodies.
// h7w: the layer comes in as a pointer (`m_layers + layer + 1` folds into the game's `lea edx,[edx+eax+0x14]`).
static __forceinline CFeSpriteDef *AllocInline(int parent, CFeHeapLayer *layer)
{
    CFeBlock *block = MsgBoxMoveBlock(&layer->blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;     // as CFeTexDict::Alloc (render2d_006.cpp)
    return spr;
}

static __forceinline void SetupPanelExInline(CFeSpriteSetup *p, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                             int a, int b)
{
    CVec2 *inv = &p->invSize;           // h7w: the sprite's data slots (+0x20..+0x2C) through one pointer
    *inv = CVec2(1.0f / size->x, 1.0f / size->y);
    ((int *)inv)[2] = a;                // m_28
    ((int *)inv)[3] = b;                // m_2C
    p->pos = *anchor - *pivot * *size;
    p->size = *size;
    p->colour = g_feFade.m_white;
    p->draw = DrawFePanelEx;
}

static __forceinline void PanelBehindTable(CB3TableComponent &t, bool panel, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, const void *data, bool panelBox)
{
    t.m_active = true;
    t.m_0B = false;
    t.m_flags = panel ? 1 : 0;
    if (panelBox)
        t.m_flags |= 2;
    t.Raw<int>(0x1C) = 0;
    int root = g_feFade.m_texDict.m_textureId;
    CFeSpriteDef *text = AllocInline(root, g_feFade.m_texDict.m_layers + t.m_layer + 1);
    t.m_0c = text;
    text->SetupAnchoredRect(data, anchor, &g_feFade.m_black, pivot, size);
    if (t.m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)AllocInline(root, g_feFade.m_texDict.m_layers + t.m_layer);
        t.m_10 = (int)back;
        if (t.m_flags & 2)
            SetupPanelExInline(back, anchor, pivot, &((CFeSpriteDef *)t.m_0c)->size, 0x1F, 0);
        else
            SetupPanelExInline(back, anchor, pivot, size, 0x1F, 0);
    }
}

// h7w 403 -> 40 (template climbs, ~1000 builds): one FormatTwoNumbersW call per plural form (VC merges the tails), the
// line loops walked from the extent, the digits cursor taken straight from the member buffer (no eventsText local) with
// the sign after the negation, the panel block's Alloc taking the layer by pointer and its data slots through one
// pointer, pivot before anchor. Left: the table descriptor stores (+0x108..+0x114, +0xF8: the game spills the +0xF8
// pointer before storing through it) and the cell record pointer's base (+0x170 in the game, +0x16C in ours).
// FUNCTION: 0x000d2020
// m23w 30 -> MATCH: the table and its records as typed members, cells[row][column] and text[column][row] (header and loop
// exact, 83: only the registers of the text loads left), and the equal choice on the timestamp for those registers.
// Older notes: (m22w 30 unchanged, 47 builds; not applied, 6: the header is right with the cells store in equal arms on `(int)cols > 0 && (int)cols > count` (build/agent_m22w/s/n2.py "d"); left: the value cell's lea and `style = 0` against the first draw store. m20w 30 unchanged, 27 builds: header addresses and registers right with the origin copied in equal arms, its spill store then 2 rows late (14). m15w 30 unchanged, 47 builds on m10w's 8 form: the two column / cell addresses change places (10) or
// registers (8), never both; the row's constant goes to EBX with the pointers named (34-36). m10w 30 unchanged, not applied 8 (24 builds): m9w's form with the cells' address taken before the columns' and
// `value->style = 0` after label.data; left: those two leas swapped (game columns EAX first, then cells ECX, count EDX), the style store one row off. m9w, not applied, 10 (75 builds): -1.0f read from g_k3B16C0 into `m`; lines in a local, the +0x108 store, count in a local; the cells' then the columns' address in equal arms on `rec`; a BLOCK_BORDER; the stores +0x10C, +0x110, +0x114; CVec2(m, m) at +0xF8; 5 and 2; and `stamp ? stamp : stamp` as FromSeconds' argument (101 -> 18: turns the scratch registers of everything after it). Left: the two leas in swapped order, `value->style = 0` two rows early. m2x 32 -> 30: the row's record through one named pointer; the header's stores: 60 forms, 37-163; i7x 38 -> 32, ~900 forms: the cells' draw records as an indexed array of label / value pairs; left: the table header's four stores; h14w 40 -> 38, the link's score: g_feFade.m_white defined in the driver; older: w53d 497 -> 493: the two minus-sign writes go through MsgBoxPutMinus, `UTF16 *e = cursor++; *e = g_minusSign;` (the w53b SetV form; `e = cursor; *e = ..; cursor = e + 1` is 497, the plain `*out++ =` 497); left: the game stores through the copied cursor and bumps it in place (`mov eax,esi; neg ecx; mov [eax],bx; add eax,2`), ours stores through the base and writes `lea eax,[ebx+2]` (the base copy-propagates into the arm); w52f 541 -> 497: (1) the (-1, -1) descriptor pair is `Raw<CVec2>(0xF8) = CVec2(-1.0f, -1.0f)` (the game builds it in a stack temporary and copies the dword pair; two float stores were 541 -> 511); (2) in the two rolled line loops the `extent` store is written first (511 -> 497; the game's walked pointer is based at +4 = extent, `[eax-4]`/`[eax]`/`[eax+4]`, ours still at +0: no ordering of the three stores moved the base: flag-first 513, rev 508, off/flag/ext 515); w49w re-measured 541 under the faithful stand-ins (w49t SetupAnchoredRect real body), no change kept: re-tested the five
// block-scope pivot/at message locals as two function-scope locals (541, same code), panel size/anchor/pivot declared pivot-first (559), the time-format
// ternary as an if/else local (541, same code), rec6[2] = label stored first (544; the game anchors the record pointer on rec6[1]) -- the layout left is
// frame slots (game hidden/date 0x20, message at 0x30, selected 0x40; ours message 0x18) and register homes (the game frees EDI/ESI after the last `this` use and
// uses ESI as the zero register in the panel block). Older: w32f 1305 -> 550: TU-local __forceinline copies of Func_ED090, CFeTexDict::Alloc and SetupPanelEx (all three, or 0xD0890 loses its MATCH), the message line expanded at its five sites, the time-format text id as a nested ternary argument, medal count with separator 0 (behaviour fix, docs/research/batches/w32f.md); left: register homes, slots, moved rows. Earlier: esc489 2350 -> 1321, un-guarded, conv SAME (this=ECX, pos=EAX, caller-pop), 0xD1660 stays MATCH. Left: the game expands Func_ED090 here with CFeTexDict::Alloc and SetupPanelEx inside it (0xD274C..0xD29AC), ours calls ED090; the five cell records are a rolled pointer loop in the game (`dec esi; jne 0xD2630`), ours unrolls them; frame 0x44 vs ours 0x68. MVP draft from the disassembly (mvploop94): the panel behind the rows is the inline body of CB3TableComponent::Func_ED090 (flags 2) in the game, called out of line here; structure, callee set and stores follow the game, order and registers untuned)
// The message / statistics box of the profile screens (this=ECX, pos=EAX; slot `pos`): for an empty,
// unreadable or no-space slot just the message line (text ids 0x22C4, 0x220, 0x22C8); otherwise the
// slot's profile statistics: name, date of save, playing time, events unlocked, gold medals, as
// five label/value cells in a two-column table (descriptor at +0xF8, lines at +0x118 / +0x154, cell
// records at +0x16C) with a panel behind them.
void CB3MessageBoxComponent::Func_D2020(int pos)
{
    SPlainVec4 hidden = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    // esc489: the record pointer and the box centre after the ED140 call (the game computes them there,
    // 0xD206A; computed above it, pos was read once and went to the stack: this=EDI, pos [ebp+8], ret 4).
    CVec4 selected;
    selected.v = g_feFade.m_selected.v;
    SProfileRecord *rec = &g_saveGame.m_slots[pos].profile;
#define D2020_CENTRE_Y (Raw<float>(0xF4) * 0.5f + Raw<CFeSpriteDef *>(0x88)->pos.y)

    // Plain (unaligned) pairs: the game's function holds no 8-aligned object (only the 16-byte colour
    // copy), and an aligned CVec2 here would put FormatThreeNumbers/FormatTwoNumbers into alignment
    // mode and re-home WStrFormat's EBX argument (R7a).
    // w32f: the game expands the message line at each of its five uses (own pushes per arm, the tails shared
    // by cross-jumping).
#define D2020_MESSAGE(fade, id)                                                                                    \
    do {                                                                                                           \
        SPlainVec2 pivot = { 0.5f, 0.5f };                                                                         \
        SPlainVec2 at = { 320.0f, D2020_CENTRE_Y };                                                                \
        Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, (const CVec2 *)&at, (const CVec2 *)&pivot, (fade),   \
                                                g_textBank->strings[(id) / 4], &Raw<char>(0x70), 3, 0);          \
    } while (0)
    if (g_feFade.m_screen == &g_screenMgr.m_s17D8) {
        if (rec->empty) {
            D2020_MESSAGE(&g_feFade, 0x22C4);
            return;
        }
        if (g_saveGame.Validate(pos) == 2) {
            D2020_MESSAGE(&g_feFade, 0x220);
            return;
        }
    } else if (g_feFade.m_screen == &g_screenMgr.m_s17E4 || g_feFade.m_screen == &g_screenMgr.m_s1810) {
        if (rec->empty) {
            if (g_saveDevice.m_freeClusters < g_saveJob.m_clustersNeeded)
                D2020_MESSAGE(&g_feFade, 0x22C8);
            else
                D2020_MESSAGE(&g_feFade, 0x22C4);
            return;
        }
        if (g_saveGame.Validate(pos) == 2) {
            D2020_MESSAGE(&g_feFade, 0x220);
            return;
        }
    }

    // Statistics: the (invisible) title line first, then the table.
    D2020_MESSAGE((const CFeFade *)&hidden, 0x22C4);
    SStatView *v = (SStatView *)this;           // m23w: the table through its real members
    v->table.rowLine = v->rowLine;
    v->table.colLine = v->colLine;
    v->table.cells = v->cells[0];
    v->table.arg = v->m_5dc;
    v->table.maxSize = CVec2(-1.0f, -1.0f);     // w52f: a pair copied from a temporary (541 -> 511)
    v->table.rows = 5;
    v->table.cols = 2;

    CDateTime date;
    // m23w: ONLY FOR THE MATCH: two equal choices. They are folded away, but move EAX/ECX/EDX on by one for the table
    // text loads below (83 without).
    unsigned stamp = rec->timestamp;
    date.FromSeconds(stamp ? stamp : stamp);
    date.ToLocalTime();

    float rowHeight = (float)kStatSize;
    // Rolled loops over the {offset, extent, flag} lines, walked from the extent (the game's pointer is based there,
    // 0xD23E0 / 0xD2400; h7w).
    float *line = &Raw<SStatLine>(0x118).extent;
    for (int n = 5; n > 0; n--) {
        line[-1] = 0.0f;
        line[0] = rowHeight;
        *(char *)&line[1] = 0;
        line += 3;
    }
    float *column = &Raw<SStatLine>(0x154).extent;
    for (int m = 0; m < 2; m++) {
        column[-1] = 0.0f;
        column[0] = 200.0f;
        *(char *)&column[1] = 0;
        column += 3;
    }

    Raw<const unsigned short *>(0x514) = g_textBank->strings[0x2830 / 4];
    Raw<const unsigned short *>(0x518) = g_textBank->strings[0x2834 / 4];
    Raw<const unsigned short *>(0x51C) = g_textBank->strings[0x2838 / 4];
    Raw<const unsigned short *>(0x520) = g_textBank->strings[0x12F4 / 4];
    Raw<const unsigned short *>(0x524) = g_textBank->strings[0x2840 / 4];

    // Name; date of save as month/day/year.
    Raw<const unsigned short *>(0x528) = rec->name;
    unsigned month = date.m_month;
    unsigned day = date.m_day;
    unsigned year = date.m_year;
    UTF16 *dateText = &Raw<UTF16>(0x53C);
    FormatThreeNumbersW(&month, dateText, g_textBank->strings[0x2844 / 4], &day, &year);
    Raw<const unsigned short *>(0x52C) = dateText;

    // Playing time as hours and minutes; the text id picks the singular or plural forms.
    unsigned seconds = (unsigned)rec->playTime;
    unsigned hours = seconds / 3600;
    unsigned minutes = (seconds % 3600) / 60;
    UTF16 *timeText = &Raw<UTF16>(0x564);
    if (hours == 1) {
        if (minutes == 1)
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x2848 / 4], &minutes);
        else
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x284C / 4], &minutes);
    } else {
        if (minutes == 1)
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x2850 / 4], &minutes);
        else
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x2854 / 4], &minutes);
    }
    Raw<const unsigned short *>(0x530) = timeText;

    // Events unlocked and gold medals come from the live tables of the applied profile.
    ApplyProfile(rec);
    int events = g_calculatedData.m_numEventsUnlocked;      // q17x: in the game's order (0xD25A2 0x44D15C, 0xD25A7 0x44D160)
    events += g_calculatedData.m_numCrashesUnlocked;        // q31x: in one expression the whole-program link crosses the two loads
    UTF16 *out = &Raw<UTF16>(0x58C);
    if (events < 0) {
        events = -events;
        *out++ = g_minusSign;
    }
    MsgBoxDigits(out, events, g_thousandSep);
    Raw<const unsigned short *>(0x534) = &Raw<UTF16>(0x58C);
    int medals = g_calculatedData.m_numGold;
    out = &Raw<UTF16>(0x5B4);
    if (medals < 0) {
        medals = -medals;
        *out++ = g_minusSign;
    }
    MsgBoxDigits(out, medals, 0);          // the game passes 0 here (no thousands separator for the medal count)
    Raw<const unsigned short *>(0x538) = &Raw<UTF16>(0x5B4);

    // Five label/value cell pairs and their draw records (label at +0x1F0, value at +0x380).
    // esc489: the game keeps this loop rolled (`dec esi; jne 0xD2630`); a do-while with walking pointers
    // scored 1437 against the unrolled for's 1321 while ED090 is still called out of line (re-try after that).
    // m23w: the records as two-dimensional arrays (cells[row][column], text[column][row]): the loop is then exact.
    for (int i = 0; i < 5; i++) {
        v->text[0][i].pivot = kStatLabelPivot;
        v->text[0][i].colour.v = selected.v;
        v->text[0][i].text = Raw<const unsigned short *>(0x514 + i * 4);
        v->text[0][i].height = 24.0f;
        v->text[0][i].font = g_graphicsManager.m_font;
        v->text[0][i].style = 0;
        v->text[1][i].pivot = kStatValuePivot;
        v->text[1][i].colour.v = selected.v;
        v->text[1][i].text = Raw<const unsigned short *>(0x528 + i * 4);
        v->text[1][i].height = 24.0f;
        v->text[1][i].font = g_graphicsManager.m_font;
        v->text[1][i].style = 0;
        v->cells[i][0].draw = (void *)DrawFeCellFitB;
        v->cells[i][0].drawText = (void *)FeDrawCellText;
        v->cells[i][0].data = &v->text[0][i];
        v->cells[i][1].draw = (void *)DrawFeCellFitB;
        v->cells[i][1].drawText = (void *)FeDrawCellText;
        v->cells[i][1].data = &v->text[1][i];
    }

    // The panel behind the table: 400 x (5 rows), centred on the box (the game expands Func_ED090 here).
    SPlainVec2 size = { 400.0f, (float)(kStatSize * 5) };
    SPlainVec2 pivot = { 0.5f, 0.5f };
    SPlainVec2 anchor = { 320.0f, D2020_CENTRE_Y };
    PanelBehindTable(g_widgetMgr.m_w49D0, false, (const CVec2 *)&anchor, (const CVec2 *)&pivot, (const CVec2 *)&size,
                     &Raw<char>(0xF8), true);
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// The later of two used slots, the lower one on a tie.
static __forceinline int NewerSlot(const unsigned *stamp, int a, int b)
{
    if (stamp[b] > stamp[a])
        return b;
    return a;
}

// FUNCTION: 0x000d29c0 ?NewestSaveSlot@@
// h7w 104 -> MATCH: every arm returns its own result (VC merges the two slot-0-vs-2 tails into the middle one, as
// the game), `empty` before `stamp` in the fill loop, and slot 0 vs 1 through NewerSlot. History: esc412 170 -> 104: the `if (empty[0])` arm first (the game's fall-through after `test dl,dl; je` is the slot-0-empty case; ours had `if (!empty[0])` first: 110), stamp stored before empty in the fill loop (104; two loops 108); left: the game places the shared `stamp[0] < stamp[2] ? 2 : 0` tail in the middle (after the empty[1] arm) and the !empty[1] arm's `ja` jumps back into it (esc33 late cross-jump): writing that arm as `if (!empty[2] && stamp[2] > stamp[1]) return <same>; return stamp[0] < stamp[1];` gives the game's block order but the two copies differ by register (ours `cmp esi,[esp+0x14]` vs `cmp esi,eax`), so they do not merge (112); and register homes of the unrolled fill loop (game: empty[0] DL, stamp[0] EAX, stamp[1] ECX, empty[2] BL (EBX pushed), empty[1]/empty[2]/stamp[2] at [esp+1]/[esp+2]/[esp+0xc]; ours pushes EDI instead of EBX and keeps empty[1] in CL); earlier: the game spills the slot 1/2 empty flags and slot 2 timestamp to the stack and tests slot 0 first; ours reads all three first and orders blocks differently; tried: bool locals, arrays, struct array, Ghidra shape, three find-newest loops)
// Which of the three save slots holds the newest profile (0 when none is in use): flags are
// "slot empty", the timestamps break ties towards the lower slot.
// f42i (104, no change; 26 variants): the game's fill loads ascend (empty0, empty1, stamp0, stamp1, empty2, stamp2)
// and keep stamp0 / stamp1 / empty0 in EAX / ECX / DL, the rest in memory; ours loads stamp2 first. The loop is
// needed (six explicit statements, any order: 134-141); counted down 126-131, do/while 164, unsigned index, a slot
// walker, a slot pointer in the body, char flags, output pointers 104, empty stored first 110, two loops 108.
int NewestSaveSlot()
{
    bool     empty[kNumSaveSlots];
    unsigned stamp[kNumSaveSlots];
    for (int i = 0; i < kNumSaveSlots; i++) {
        empty[i] = !!g_saveGame.m_slots[i].profile.empty;
        stamp[i] = g_saveGame.m_slots[i].profile.timestamp;
    }
    if (empty[0]) {
        if (empty[1]) {
            if (empty[2])
                return 0;
            return 2;
        }
        if (empty[2])
            return 1;
        return stamp[2] > stamp[1] ? 2 : 1;
    }
    if (empty[1]) {
        if (empty[2])
            return 0;
        return stamp[0] < stamp[2] ? 2 : 0;
    }
    if (empty[2])
        return NewerSlot(stamp, 0, 1);
    if (stamp[2] > stamp[1])
        return stamp[0] < stamp[2] ? 2 : 0;
    return NewerSlot(stamp, 0, 1);
}

// FUNCTION: 0x000d2a90 ?FormatThreeNumbers@@
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b,
                        const unsigned *c)
{
    SWStrArg sa(*a);
    SWStrArg sb(*b);
    SWStrArg sc(*c);
    WStrFormat(dst, fmt, sa.Get(), sb.Get(), sc.Get(), 0);
}

// FUNCTION: 0x000d2b90 ?FormatTwoNumbers@@
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b)
{
    SWStrArg sa(*a);
    SWStrArg sb(*b);
    WStrFormat(dst, fmt, sa.Get(), sb.Get(), 0, 0);
}
#undef D2020_CENTRE_Y

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
// ==== end of data ====
