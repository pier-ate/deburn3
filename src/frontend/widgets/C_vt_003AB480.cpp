// Front-end widget CB3EventSummaryComponent (config/tu_split.csv tu 296, .CRT$XCU segment 281: headers H1
// H2 H3 H5 H4 H6). Split correction: the TU starts at 0xC4620 (Init, which the split puts at the
// end of C_vt_003AB4B0.cpp). Not decompiled yet: 0xC4690, 0xC4AC0, 0xC5670 (Release), 0xC5A20,
// 0xC5AC0.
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
#include "core/consts/oldnames.h"
#include "frontend/C_vt_003AB480.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include <stdio.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "hud/timerwidget.h"            // FormatTitleText
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"                // Draw2DImage
#include "frontend/C_vt_003AB5D8.h"       // g_iconRects, g_feArrowTexture
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText, g_hudGridBottom/Left
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_feFade.m_selected
#include <float.h>
#include "frontend/fetext.h"              // FormatMoney, g_feFade.m_strings
#include "score/scoremessage.h"           // FormatInt
#include "vehicle/vehiclemodelset.h"      // g_vehicleModelSet
#include "vehicle/netsnapshot.h"          // g_session
#include "gamemodes/gamemode.h"           // CGameMode::V39
#include "game/racers.h"                  // g_raceState
#include "game/raceobj.h"                 // g_race
#include "app/racetask.h"                 // g_735524, g_fe_5A3759
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 295 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTitleTextSize  = 40.0f;
const float krFirstLineY     = 140.0f;
const float krLowerPromptY   = 400.0f;
const float krUpperPromptY   = 360.0f;
const float krSummaryLeft    = 170.0f;
const float krLabelGap       = 5.0f;
const float krFirstRowY      = 210.0f;
const float krPromptWidth    = 330.0f;
const float krRowBlockHeight = 120.0f;
const float krBarOverhang    = 60.0f;
const float krIconGap        = 5.0f;
const float krPromptTextSize = 36.0f;
const float krIconSize       = 32.0f;
const float krIconRowHeight  = 40.0f;
const float krRowTextSize    = 28.0f;
const float krBarHeight      = 30.0f;
const float krMedalSize      = 50.0f;

const float krTitleX = krMenuTotalWidth * 0.5f;                         // 0x005705D8 320
const float krPromptX = krMenuTotalWidth * 0.5f;                        // 0x005705AC 320
const float krRowTrackNameCentreX = krTitleX;                           // 0x00570640 320
const float krLineAnchorY = krFirstLineY;                               // 0x00570568 140
const float krCarX = krTitleX;                                          // 0x00570598 320
const float krRowCarRowY = krLineAnchorY + krTitleTextSize * 2.0f;      // 0x005705E8 220
const float krTitleTargetX = krTitleX;                                  // 0x00570574 320
const float krGoalPosY = krRowCarRowY + krTitleTextSize;                // 0x00570570 260
const float krRowX = krMenuTotalWidth * 0.5f;                           // 0x005705A0 320
const float krRowGroupHeight = krRowBlockHeight;                        // 0x00570600 120
const float krTitleEntryStepYPixels = krRowGroupHeight * 0.5f;          // 0x005705F8 60
const float krRowsX = krSummaryLeft + krMedalSize;                      // 0x00570604 220
const float krNameX = krRowsX;                                          // 0x005705B8 220
const float krLinePosX = krNameX;                                       // 0x00570638 220
const float krTextX = krLinePosX + krTitleTextSize * 2.0f;              // 0x005705CC 300

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants295(float r) { return r * krPromptWidth + r * krIconGap + r * krIconSize + r * krIconRowHeight + r * krPopupWidth; }


// FUNCTION: 0x000c4620
void CB3EventSummaryComponent::Init()
{
    Register(3);
    for (int i = 0; i < 3; i++) {
        // esc204: an item pointer (not m_items[i]. per store) anchors the loop pointer on &pair as the game does.
        CFeItem480 *it = &m_items[i];
        it->sprite = 0;
        it->m_0C = 0;
        memset(&it->pair, 0, sizeof(it->pair));
        it->m_10 = 0;
    }
    // esc204: the game stores m_48[0..1] before the pops and the rest after: a pair cleared by its own
    // inline Clear (MERGE ITEM: m_48[0..1] is probably a CFePair480 member in the header).
    ((CFePair480 *)m_48)->Clear();
    m_48[2] = 0;
    m_48[3] = 0;
    m_48[4] = 0;
    m_48[5] = 0;
    m_60 = 0;
}

// TU-local layout constants (dynamic initialisers: 0x570600 / 0x5705f8 / 0x570604 / 0x5705b8 / 0x570638 / 0x5705cc).

#include "core/vec2init.h"
extern SVec2Init g_fe_407010Data;  // 0x00407010 (.data (1.2, 1.2): the row texts' scale numerator)
#define g_fe_407010 ((CVec2 &)g_fe_407010Data)
static const signed char kRowIcon[4] = { 14, 15, 16, 0 };          // 0x396668
static const signed char kRacerOrder[4] = { 2, 1, 0, 0 };          // 0x39666C
static const signed char kRowPrompt[4] = { 1, 2, 3, 0 };           // 0x396670
static const int kRowString[6] = { 0x2e4, 0x2e5, 0x2e6, 0xc1c, 0xc1d, 0xc1e };   // 0x396674 (the last three: Show's row values, 0x396680)
// p5x: Show's two blank row captions are constant arrays in the game, behind the tables.
extern const wchar_t kRowBlanks[] = L"            ";                // 0x0039668C
extern const wchar_t kRowBlank[] = L" ";                            // 0x003966A8

// Places a split-bar sprite: its texture scale for the current HUD grid, then position, size and colour
// (the same block as C_vt_003AB500.cpp's SetSplitBar, with the width's reciprocal taken first).
static __forceinline void SetSplitBar(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour)
{
    float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float inv = 1.0f / size.x;
    float kx = k * 38.0f;
    float ky = k * 19.0f;
    CVec2 *invSize = &spr->invSize;
    invSize->x = (kx * inv) * size.y;   // the parentheses give the game's multiply order
    invSize->y = (ky * inv) * size.y;
    spr->pos = anchor - pivot * size;
    spr->size = size;
    spr->colour = colour;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
}

// A CVec2 temporary built in a call's argument list.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// FUNCTION: 0x000c4690 ?BuildRow@CB3EventSummaryComponent@@QAEXHPBG0_N@Z (harness match since h18w 8 -> 0: the icon's position stored as size[-1] of its named size pointer. h6w: a 600 s permuter run found nothing better; left: the icon's size.x store one group late. h5w 99 -> 47, and 8 once SetPromptText takes (font, pos, pivot, colour, a, b, c, height, text, d, maxWidth), with both prompt vectors as argument temporaries (with the text second, 32 for the pivot as a local); left then: the icon's size.x store. How: the bar through the inlined SetSplitBar with item->m_10 written in the call (constants' XMM homes), the first text sprite read after its pivot / anchor, the icon's size through a named CVec2 pointer, the prompt's string slot read before the pivot, its position as a temporary; left: only the prompt call's set-up (the game reads the strings base and the text id before the pushes, strings[id] after them, and stores pivot / pos last: the same residue as 0xC3E90 and 0xCD350) and one late icon size.x store; tried: 14 SetPromptText parameter orders (60-83), all orders of pivot / pos / sprite / kind / label (46-72), id and strings locals (47-68), a prompt helper with 8 parameter lists (69); f12d 101 -> 99: promptPivot declared before promptPos; a named `iconOffset = iconPivot * iconSize`: no change; stmtsweep (11 variants over the bar / icon statements): none better; left: the 1.0 / 30.0 constants sit in XMM6 / XMM5 in the game (ours XMM5 / XMM6, same load order), the icon block stores pos.x, size.x, pos.y, size.y (ours pos.x late and size.x after pos.y), and the prompt call's argument set-up (the game stores Draw2DImage and loads the 0.5 before the pushes and writes promptPos / promptPivot after them); esc610 157 -> 101: the bar's
// invSize through a named `CVec2 *invSize` (0xE3F20's slot form; a pos slot as well: no change); esc474 453 -> 157: CVec2 operator forms (`textScale = g_fe_407010 / size` from the .data (1.2, 1.2) CVec2, `pos = anchor - pivot * size` for the bar and the icon), each sprite's CVec2 locals in their own block (frame 0x24 like the game), pivot declared before anchor, the bar's 38/19 scales as separate statements (one expression folded them to *1140/*570), the icon uvs as two CVec2 copies (the struct copy took `lea ecx,[eax+0x20]`), CONV_STACK(index) (the game homes index in EBX but passes it on the stack: esc456, aligned caller Show); behaviour fix: the prompt pivot is (1.0, 0.5), the draft had 0.5; left: the bar block's schedule (the game multiplies by 38/19 before anchor - pivot*size and stores invSize before pos; a `pos` local first: 169), xmm5/xmm6 for the 1.0/30 constants; tried also: one-expression `* barSize.y` (182); the TU statics kRowBase.. are guessed names)
void CB3EventSummaryComponent::BuildRow(int index, const unsigned short *caption, const unsigned short *value, bool wide)
{
    CONV_STACK(index);
    int layer = m_layer;
    int layer1 = m_layer + 1;
    int layer2 = m_layer + 2;
    CFeItem480 *item = &m_items[index];
    float y = (float)index * krTitleEntryStepYPixels + krFirstRowY;
    item->m_10 = g_feFade.m_texDict.Alloc((int)m_60, layer);
    item->m_0C = g_feFade.m_texDict.Alloc((int)m_60, layer1);
    int *pair = &item->pair.a;
    for (int k = 2; k != 0; k--, pair++)
        *pair = (int)g_feFade.m_texDict.Alloc((int)m_60, layer2);
    item->sprite = g_feFade.m_texDict.Alloc((int)m_60, layer2);

    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(krTextX, y);
        CFeSpriteDef *s = (CFeSpriteDef *)item->pair.a;
        s->SetupFontText(krTitleTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, caption, g_2dTextDraw[2]);
        *(CVec2 *)&s->textScale = g_fe_407010 / s->size;
    }
    float gap = 8.0f;
    if (!wide)
        gap = 0.0f;

    {
        const CFeSpriteDef *s = (const CFeSpriteDef *)item->pair.a;
        CFeSpriteDef *t = (CFeSpriteDef *)item->pair.b;
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(s->size.x + s->pos.x + gap + krLabelGap, y);
        t->SetupFontText(krRowTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_selected, value, g_2dTextDraw[2]);
        *(CVec2 *)&t->textScale = g_fe_407010 / t->size;
    }

    // the value bar
    CFeSpriteDef *r = (CFeSpriteDef *)item->pair.b;
    float w = r->size.x + r->pos.x - krLinePosX + krBarOverhang;
    SetSplitBar((CFeSpriteDef *)item->m_10, CVec2(krLinePosX, y), CVec2(0.0f, 0.5f), CVec2(w, krBarHeight),
                g_feFade.m_white);

    // the arrow icon
    CFeSpriteDef *icon = (CFeSpriteDef *)item->m_0C;
    ((struct CTexture **)icon)[0x30 / 4] = g_feArrowTexture[kRowIcon[index]];
    ((int *)icon)[0x34 / 4] = 0;
    icon->invSize = g_iconRects[0].uv0;
    *(CVec2 *)&icon->m_28 = g_iconRects[0].uv1;
    {
        CVec2 iconSize(krMedalSize, krMedalSize);
        CVec2 iconPivot(0.5f, 0.5f);
        CVec2 iconAnchor(krNameX, y);
        CVec2 *size = (CVec2 *)&icon->size;     // h18w: size[-1] is icon->pos (8 -> MATCH; `pos` by name: 8)
        size[-1] = iconAnchor - iconPivot * iconSize;
        size[0] = iconSize;
    }
    icon->colour = g_feFade.m_white;
    icon->draw = (PFN_FeSpriteDraw)Draw2DImage;

    // the prompt text (right-aligned: pivot x 1.0, esc474 behaviour fix; the draft had 0.5)
    {
        const wchar_t **label = (const wchar_t **)&g_textBank->strings[kRowString[index]];
        ((CHudSprite *)item->sprite)->SetPromptText(g_graphicsManager.m_font, TempVec2(CVec2(krRowsX, y)), TempVec2(CVec2(1.0f, 0.5f)), &g_feFade.m_white, kRowPrompt[index], 2, 0, 32.0f, *label, 0, 3.4028235e38f);
    }
}

// The text part of a HUD sprite (CHudSprite +0x20, same layout as C_vt_003AB500.cpp's copy).
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          m_0c;                // +0x0C
    unsigned char  m_10;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    unsigned char  m_12;                // +0x12
    unsigned char  m_13;                // +0x13
    float          tableValue;          // +0x14 g_hudPromptTable[index]
};
struct CUiFadeEntry { float a, b; };
extern float g_hudPromptTable[];        // 0x0054FE20 (placeholder)
extern CUiFadeEntry g_uiFadeTable[];    // 0x0049FAC8 (placeholder; g_uiClock+0x30)
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);      // 0x5DFD0 (scale=EAX, view on the stack)
void PromptDrawA(CHudSprite *spr, void *ctx);                           // 0x5AC20

// CHudSprite::SetPromptText (0x5AA60) as the game inlines it into Show's footer text.
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 *pivot, const CVec4 *colour, int a, int b, int c,
                                             float height, int d, float maxWidth)
{
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->m_0c = 0.0f;
    view->m_10 = (unsigned char)a;
    view->type = (char)c;
    view->m_12 = 0;
    view->m_13 = (unsigned char)d;
    view->tableValue = g_hudPromptTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_uiFadeTable[n].a - (0.5f - g_uiFadeTable[n].b) * 0.4f;
        if (f <= 0.0f)
            f = 1.0f;
    } else
        f = 1.0f;
    size.x = f * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    PFN_FeSpriteDraw fn = 0;
    switch (c) {
    case 0:
    case 1: fn = (PFN_FeSpriteDraw)PromptDrawA; break;
    }
    CVec2 offset = *pivot * size;
    spr->pos = *pos - offset;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = fn;
}

// The free-list pop of CFeTexDict::Alloc (0x1C6850) and the node set-up of CGt2dFrame::AddChild (0x1C1530),
// both expanded in place.
static __forceinline CFeBlock *FeTakeBlock(CFeBlockList *list)
{
    CFeBlock *block = list->heap->freeList;
    if (!block)
        return 0;
    list->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = list->used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    list->used = block;
    return block;
}
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(&parent->kids);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
static __forceinline void FeResetRect(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}
static __forceinline CFeSpriteDef *FeAllocInline(int parent, int layer)
{
    CFeBlock *block = FeTakeBlock(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

#define g_463C60 IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60

// "x.y" style number text of the signed value v written at dst: a minus sign, then the digits.
static __forceinline void FeWriteSigned(unsigned short *dst, int v)
{
    if (v < 0) {
        v = -v;
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, v, 0, 0);
}

// One title line of Show: lays the text out at the screen centre, shrunk to the screen width. The CVec2
// temporaries live in these helpers, not in Show's own body (esc43).
static __forceinline void FeTitleLine(CFeSpriteDef **slot, const unsigned short *text, float y)
{
    // The pivot and position are built again for the shrink (esc161: the game reloads kCentreA after
    // SetPromptText and keeps y in a stack slot; one pair of locals for both reuses the call's copies).
    {
        CVec2 pivot(0.5f, 1.0f);
        CVec2 pos(krTitleX, y);
        ((CHudSprite *)*slot)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, 0, krPromptTextSize, (const wchar_t *)text, 0, FLT_MAX);
    }
    static float limit = krMenuTotalWidth - krBarOverhang;
    CVec2 size = (*slot)->size;
    if (size.x > limit) {
        float ratio = limit / size.x;
        size.x = ratio * size.x;
        size.y = size.y * ratio;
        (*slot)->size = size;
        CVec2 pivot(0.5f, 1.0f);
        CVec2 offset = pivot * size;
        CVec2 pos(krTitleX, y);
        (*slot)->pos = pos - offset;
    }
}
// esc184: pos.y is stored straight into the position (the game keeps y in pos's own slot, [esp+0x4c]); a
// `float y` parameter or `pos(kCentreB, big ? 360 : 400)` spills y to a separate slot.
static __forceinline void FeFooterLine(CFeSpriteDef *spr, const unsigned short *text, bool big)
{
    CVec2 pivot(0.5f, 1.0f);
    CVec2 pos;
    pos.x = krPromptX;
    if (big)
        pos.y = krUpperPromptY;
    else
        pos.y = krLowerPromptY;
    FeInlinePromptText(spr, (CPromptTextView *)((char *)spr + 0x20), g_graphicsManager.m_font, (const wchar_t *)text, &pos, &pivot,
                       &g_feFade.m_white, 1, 1, 0, krPromptTextSize, 0, FLT_MAX);
}

// esc43/esc44: Show holds CVec2 locals; calling FeFormatByteText through a wrapper without any keeps the
// callee's WStrFormat arg4 in EBX.
static __forceinline void FeFormatByteTextW(const unsigned char *value, unsigned short *dst, const unsigned short *fmt)
{
    FeFormatByteText(value, dst, fmt);
}

// FUNCTION: 0x000c4ac0 ?Show@CB3EventSummaryComponent@@QAE_NH@Z (MATCH in the harness since m12w, 58 -> 0: the title loop's second read through volatile with its index in equal arms (`i ? i : i`: the game's `mov ecx,eax`), the pointer read used in equal arms, the third index in equal arms, the slot pointer stepped by the loop. Older: l3x 82 -> 58: FeWriteSigned negates before it stores the minus sign, and case 15 / 20 sets text[1] before `extra`, the game's order (112 before `extra` lost its start value, better since). Only the title loop is left: the game reads text[i] three times and keeps the new sprite in EDI. No effect: struct / class with operator[], references, casts, byte offsets, own index copies, rule 24, one helper per read; volatile reads give 53 with other registers; CONV_EXPOSE(i) gives the third read but 110. Older: i8w 119 -> 82: `extra` has no start value and every case sets it, which frees EBX for the constant 0 as in the game; left: the title loop reads text[i] three times in the game (ours keeps it in EDI), text[1] / extra order in case 15 (the game's order scores 112), a `neg`; ~370 forms. h18w 127 -> 119: the first stores' order; h8w 148 -> 127, the whole-program score: the driver links the real SetPromptText / MeasurePromptText and escapes g_fe_5A3759; the zero web below is all that matters now (287 forms of the declarations / entry stores: 121 only with m_68 stored before m_0B, against the game's order, not kept); w14c 196 -> 148: case 15/20 assigns `extra = g_feTextHeap` before `text[1]` (stmtsweep run 24; locally worse at 0x651, but the title loop's eax/ecx/edx roles and the FeSplitTitleText arg reloads then match); permuter 148 -> 143 only through a pointer-walk strlen in case 12 (`while (g_textBank->strings[0x306c / 4][len])`: m_rows = ebx there, but the game's loop is indexed `cmp [ecx+eax*2],bx`; not kept); `extra = 0` first in case 3: 241; still two zero webs (game: EBX from the entry `xor ebx,ebx` used by the flag byte stores AND the inlined FeTakeBlock compares; ours: EBX for the bytes, a second zero EDI created after them); esc192 196, no change: no callee of Show takes an EBX argument in the game (convprobe of all 11 callees; standinaudit SAME/benign), so esc188's split-web cause does not apply; lab build/agent_esc192/lab1.cpp: extra and the CSE'd zero become one web when extra is not live across the title LOOP (title loop unrolled, footer first, or the tail in a call), and stay two webs with any loop form after the switch (function-scope i, do-while, counter from a global, slot-pointer loop); on Show itself footer-first gives one EDI web (905) and the unrolled loop still two (952), so the game's single EBX web is not reproduced by any source form found; also tried here: extra declared after big or assigned after root (197/203), count/stats declaration order (196), FeTakeBlock's empty-list arm as `= 0`, without else or `u != 0` (196/201/206); esc184 298 -> 196: the MeasurePromptText stand-in is a leaf with asm register clobbers (the opaque clobber call made kCentreB look writable, so ours kept it in a stack slot where the game re-reads the global after the call; 279), FeInlinePromptText's view stores in the game's order font/text/scale/m_0c/a/c/m_12/d (267), the footer pos.y assigned per branch into pos (266), the title y assigned whole in each arm (`y = i*36 + 140` / `+ 220`: the game stores y at both defs; 202), root read before the flag stores (201), the title slot as &m_48[i] (196); left: the free-list/m_rows/i zero web is EDI in ours, EBX in the game (extra's initial value and the CSE'd zero are one web there; tried no initialiser with extra = 0 in every case, initialiser plus assignments, assignments at the case ends: 358 each; big first/last, `int i = 0`, chained flag stores, int big: no gain), the title loop's i/text[i] registers (EDX vs EAX), the shrink's ratio register, case 15's m_rows store order, the default case's string index load order; esc172 364 -> 298: `extra = 0` as the declaration's initialiser and no assignment in the call-free cases 3/8/9/17 (the game's entry `xor ebx,ebx` and its `mov [esi+0xb],bl` / `mov [esp+0xf],bl` byte stores and case-3 `m_rows = ebx` are that initial value; removing every per-case `extra = 0` instead: 587), one function-scope `i` for the six row loops (stack slots); left: the free-list compares/stores and the m_rows = 0 of cases 3/9/17/15 still use a separate EDI zero (game: EBX = extra's 0; tried extra declared first, assigned after the flag stores, big assigned late, m_rows late in case 15: no better), text[i] reloads (a global escape of text does not give them: the reloads stay CSE'd), the 1.0f XMM; esc161 626 -> 364, instruction count now equal: `extra = 0` written at the end of each case (the game's EBX re-zeroing after FeSplitTitleText and the loops is that per-case assignment, and it puts extra in EBX for the footer), the AddTime result in a local before BuildRow, case 15/20 reading the game mode inside each arm with an int kind, FeTitleLine's size as a struct copy of (*slot)->size and its pivot/pos built again for the shrink; left: (a) the entry zero is EDI in ours, EBX in the game (game `xor ebx,ebx` first, `push edi` late; ours EBX goes to the free-list `next` temp), (b) the title loop reloads text[i] at each use in the game (three loads; ours caches it in EDI across Alloc: text looks globally escaped in the game; tried an inline taking `const unsigned short *const &`, `!= 0` forms), (c) case 2's buf/i registers swapped (game buf=EDI, i=EBX), (d) the hoisted 1.0f in XMM0 vs ours XMM1; tried also: extra declared with its initialiser, extra = 0 first, statement orders of the head stores; best score 364)
// Opens the frame for a screen kind (mode 1-20): fills the rows (up to three, through BuildRow), splits the
// two title lines (or takes them from the text bank), and adds the footer line (a number text) when there is one.
bool CB3EventSummaryComponent::Show(int mode)
{
    const unsigned short *text[2];
    unsigned short *extra;              // i8w: every case sets it (119 -> 82)
    int count;
    int i;                              // the row loops' counter (the title loop has its own)
    int stats[3];
    bool big = false;
    CB3GameMode *gm;
    m_active = true;
    m_0B = false;                       // h18w: both flags in front of the layer and root loads (127 -> 119)
    int layer2 = m_layer + 2;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_68 = false;
    m_60 = (CFeSpriteDef *)FeAddChildInline(root);
    FeResetRect(m_60);

    switch (mode) {
    case 3:
        m_rows = 0;
        text[0] = g_textBank->strings[0x2590 / 4];
        text[1] = g_textBank->strings[0x2594 / 4];
        extra = 0;
        break;
    case 4:
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        text[0] = g_textBank->strings[0x25a0 / 4];
        text[1] = g_textBank->strings[0x25a4 / 4];
        extra = 0;
        break;
    case 5:
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        text[0] = g_textBank->strings[0x25a8 / 4];
        text[1] = g_textBank->strings[0x25ac / 4];
        extra = 0;
        break;
    case 2:
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            int v = (*(int **)((char *)&g_raceState + 0x119c))[kRacerOrder[i]];
            FeWriteSigned(buf, v);
            BuildRow(i, buf, g_textBank->strings[0x3090 / 4], true);
        }
        FeSplitTitleText(g_textBank->strings[0x258c / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    case 1:
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            g_feFade.m_strings.m_next += 10;
            float t = (*(float **)((char *)&g_raceState + 0x1198))[kRacerOrder[i]];
            unsigned short *s = g_feFade.m_strings.AddTime(t);
            BuildRow(i, s, kRowBlanks, false);
        }
        FeSplitTitleText(g_textBank->strings[0x2588 / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    case 6:
        g_vehicleModelSet.GetStats(&stats[2], &stats[1], &stats[0]);
        gm = *(CB3GameMode **)((char *)g_session + 0x1B8);
        if (gm->V39())
            count = *(int *)((char *)g_735524 + 0x3ac);
        else
            count = *(int *)((char *)g_735524 + 0x3ac);
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FormatMoney(buf, stats[i]);
            BuildRow(i, buf, kRowBlank, false);
        }
        text[0] = g_textBank->strings[0x25b0 / 4];
        text[1] = g_textBank->strings[0x25b4 / 4];
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        break;
    case 7:
    case 11:
    case 16:
        FeSplitTitleText(g_textBank->strings[0x2584 / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        m_rows = 0;
        break;
    case 9:
        m_rows = 0;
        text[0] = g_textBank->strings[0x25c0 / 4];
        text[1] = g_textBank->strings[0x25c4 / 4];
        extra = 0;
        break;
    case 12: {
        const unsigned short *s = g_textBank->strings[0x306c / 4];
        int len = 0;
        while (s[len])
            len++;
        unsigned short *dst = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += len + 4;
        extra = 0;
        m_rows = 0;
        FeFormatByteTextW(&g_463C60, dst, s);
        FeSplitTitleText(dst, (unsigned short **)&text[0], (unsigned short **)&text[1]);
        break;
    }
    case 17:
        m_rows = 0;
        text[0] = g_textBank->strings[0x25e8 / 4];
        text[1] = g_textBank->strings[0x25ec / 4];
        extra = 0;
        break;
    case 8:
        m_rows = 0;
        text[0] = g_textBank->strings[0x25b8 / 4];
        text[1] = g_textBank->strings[0x25bc / 4];
        extra = 0;
        break;
    case 10:
        m_rows = 0;
        text[0] = g_textBank->strings[0x25c8 / 4];
        text[1] = g_textBank->strings[0x25cc / 4];
        count = *(int *)((char *)g_735524 + 0x3ac);
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    case 13:
    case 18:
        m_rows = 0;
        text[0] = g_textBank->strings[0x25d0 / 4];
        text[1] = g_textBank->strings[0x25d4 / 4];
        count = *(int *)((char *)g_735524 + 0x3ac);
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    case 14:
    case 19:
        m_rows = 0;
        text[0] = g_textBank->strings[0x25d8 / 4];
        text[1] = g_textBank->strings[0x25dc / 4];
        count = *(int *)((char *)g_735524 + 0x3ac);
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    case 15:
    case 20: {
        m_rows = 0;
        int kind = *(unsigned char *)((char *)&g_game + 0x2e181);
        if (g_fe_5A3759) {
            if ((*(CB3GameMode **)((char *)g_session + 0x1B8))->V39())
                count = *(int *)((char *)g_735524 + 0x3ac);
            else
                count = *(int *)((char *)g_735524 + 0x3ac);
            text[0] = (const unsigned short *)((char *)&g_raceState + 0x19d0);
        } else {
            int id;
            if ((*(CB3GameMode **)((char *)g_session + 0x1B8))->V39()) {
                count = *(int *)((char *)g_735524 + 0x3ac);
                id = kind + 0x242;
            } else {
                count = *(int *)((char *)g_735524 + 0x3ac);
                id = kind + 0x2f4;
            }
            text[0] = g_textBank->strings[id];
        }
        text[1] = g_textBank->strings[0x1294 / 4];
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    }
    default:
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        FeSplitTitleText(g_textBank->strings[0x2584 / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    }

    // the two title lines (m12w: the game reads text[i] three times; the conditional expressions with equal arms
    // and the volatile read only set its registers and reloads, they change no value)
    {
        int i = 0;
        CFeSpriteDef **slot = (CFeSpriteDef **)&m_48[0];
        for (; i < 2; i++, slot++) {
            if (text[i]) {
                const unsigned short *line = *(const unsigned short *MATCH_VOLATILE *)&text[i ? i : i];
                if (*(line ? line : line)) {
                    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc((int)m_60, layer2);
                    *slot = spr;
                    float y;            // esc184: assigned whole in each arm (the game stores y at both defs)
                    if (m_rows > 0)
                        y = (float)i * krPromptTextSize + krFirstLineY;
                    else
                        y = (float)i * krPromptTextSize + 220.0f;
                    const int k = i ? i : i;
                    FeTitleLine(slot, text[k], y);
                }
            }
        }
    }

    // the footer line (the number text)
    if (extra) {
        CFeSpriteDef *spr = FeAllocInline((int)m_60, layer2);
        m_48[2] = spr;
        FeFooterLine(spr, extra, big);
    }
    return true;
}

// FUNCTION: 0x000c5610
// Slot 0: fade the frame with the screen while it opens or closes.
void CB3EventSummaryComponent::Slot0(int arg)
{
    if (g_feFade.m_phase >= 2 && g_feFade.m_phase <= 4) {
        CVec4 colour = m_60->colour;
        colour.w = g_feFade.m_progress;
        m_60->colour = colour;
    }
}

#include "frontend/freeroot.h"             // FreeRootInline (0xC5670)

// FUNCTION: 0x000c5670 ?Release@CB3EventSummaryComponent@@UAEXXZ (MATCH in the harness since i4w's null test; i5w: FreeRootInline for the link. Older: f6b 16 -> 16: all 12 rows are the inlined root free's free-list push, the esc563 skip class (ltcg-matching.md: list in a callee-saved register, else temp ECX: ours loads the heap into EDX then ECX, the game ECX then EDX) plus what follows from it: with EDX free the game reloads `this` into EAX after the last store, ours into EDX before it. The `self` copy of this is not needed for the prologue any more (plain m_60: same 16). Tried in the driver: the real 0x1C1610 body as an inline, list first 36 (list moves to ECX), block first 16; as a plain function in its own harness file it is called, not inlined (354). Older: tail, best 16 (esc254 from ddc, was 48: layerB = 1 + layer declared first, chained m_48[4] = m_48[3] = 0, a `self` copy for the root free fixed the prologue): left ECX/EDX swapped in the inlined root-node unlink and the pop/store order after it; tried before: layer locals, inline layer+1, flag local)
// Widget slot 1: frees the items' blocks, the extra blocks and the root node. Byte +0x68 selects
// the whole-block form (out-of-line FeFree) over the per-item form (FeFree inlined).
void CB3EventSummaryComponent::Release()
{
    int layer = m_layer;
    int layerB = 1 + layer;
    int layerA = layer + 2;
    m_active = false;
    if (m_68) {
        if (m_48[3]) g_feFade.m_texDict.Free(layerA, m_48[3]);
        if (m_48[4]) g_feFade.m_texDict.Free(layerA, m_48[4]);
        if (m_48[5]) g_feFade.m_texDict.Free(layerA, m_48[5]);
        if (m_48[0]) { g_feFade.m_texDict.Free(layerA, m_48[0]); m_48[0] = 0; }
        if (m_48[2]) { g_feFade.m_texDict.Free(layerA, m_48[2]); m_48[2] = 0; }
        if (m_items[0].m_0C) g_feFade.m_texDict.Free(layerB, m_items[0].m_0C);
        m_48[4] = m_48[3] = 0;
        m_48[5] = 0;
        m_48[0] = 0;
        m_48[2] = 0;
        m_items[0].m_0C = 0;
    } else {
        CFeItem480 *item = m_items;
        for (int n = 3; n != 0; n--, item++) {
            if (item->sprite) {
                g_feFade.m_texDict.Free(layerA, item->sprite);
                item->sprite = 0;
            }
            int *pair = &item->pair.a;
            for (int k = 2; k != 0; k--, pair++) {
                if (*pair) {
                    g_feFade.m_texDict.FreeInline((void *)*pair, layerA);
                    *pair = 0;
                }
            }
            if (item->m_0C) {
                g_feFade.m_texDict.FreeInline(item->m_0C, layerB);
                item->m_0C = 0;
            }
            if (item->m_10) {
                g_feFade.m_texDict.FreeInline(item->m_10, layer);
                item->m_10 = 0;
            }
        }
        if (m_48[0]) { g_feFade.m_texDict.FreeInline(m_48[0], layerA); m_48[0] = 0; }
        if (m_48[1]) { g_feFade.m_texDict.FreeInline(m_48[1], layerA); m_48[1] = 0; }
        if (m_48[2]) { g_feFade.m_texDict.FreeInline(m_48[2], layerA); m_48[2] = 0; }
    }
    FreeRootInline(m_60);
    m_60 = 0;
}

// FUNCTION: 0x000c5a20
void __stdcall FeSplitTitleText(const unsigned short *text, unsigned short **start, unsigned short **end)
{
    int len = 0;
    while (text[len])
        len++;
    int size = len * 2;
    unsigned short *dst = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += size;
    FormatTitleText(dst, text, size, false);
    unsigned short *p = dst + size / 2;
    while (*p != ' ' && p != dst)
        p--;
    if (p == dst) {
        p = dst + size / 2;
        while (*p != ' ' && *p != 0)
            p++;
        if (*p != 0)
            p = dst + size / 2;
    }
    *p = 0;
    *start = dst;
    *end = p + 1;
}

// FUNCTION: 0x000c5ac0
void FeFormatByteText(const unsigned char *value, unsigned short *dst, const unsigned short *fmt)
{
    char number[32];
    struct { UTF16 wide[30]; const UTF16 *extra; } t;
    t.extra = 0;
    sprintf(number, "%d", *value);
    Utf8ToUnicode(number, t.wide, 30);
    const UTF16 *arg = t.extra;
    if (!arg)
        arg = t.wide;
    WStrFormat(dst, fmt, arg, 0, 0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2init.h"
SVec2Init g_fe_407010Data = { 1.2f, 1.2f };              // 0x00407010
// ==== end of data ====
