// Button-prompt bar widget C_vt_003AB5A0 (g_widgetMgr+0xE70; config/tu_split.csv tu 305,
// 0xCBE40-0xCD350, .CRT$XCU segment 290: headers H1 H2 H3 H5 H4 H6, then this file's statics).
// p20_fe: the row layout helpers (0xCCF00, 0xCCFF0, 0xCD0A0) and the cursor poll (0xCD2A0).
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

const float krPromptScale = 0.6f;

#include "core/consts/layout.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 304 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLabelInset    = 16.0f;
const float krLabelTextSize = 30.0f;
const float krIconGap       = 2.0f;
const float krBoxGap        = 10.0f;
const float krSlideShare    = 0.9f;
const float krSlideDistance = 320.0f;
const float krHalfWay       = 0.5f;

const CVec2 kPromptBox[3] = { CVec2(64.0f, 112.0f), CVec2(513.0f, 241.0f), CVec2(320.0f, 240.0f) }; // 0x004077A0 position, size and text of the first layout
const CVec2 kTallPromptBox[3] = { CVec2(64.0f, 80.0f), CVec2(513.0f, 321.0f), CVec2(320.0f, 240.0f) }; // 0x004077B8 the same when the rows overlap
const float krMessageTotalWidth = kPromptBox[1].x - 32.0f;              // 0x00570C64 481
const CVec2 kBarBorder(4.0f, 4.0f);                                     // 0x004077D0
const CVec2 kPromptIconSize(42.0f, 32.0f);                              // 0x004077D8
const float krRowLength = 1.0f - krSlideShare;                          // 0x00570D04 0.1
const float krInvItemWindow = 1.0f / krRowLength;                       // 0x00570CD4 10
const float krPromptRatio = krPromptScale;                              // 0x00570CC4 0.6
const float krBarExtraWidthInPixels = krPromptRatio * 40.0f + kBarBorder.x; // 0x00570C8C 28

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants304(float r) { return r * krLabelInset + r * krLabelTextSize + r * krIconGap + r * krSlideDistance + r * krHalfWay + r * krMenuGapX + r * krPopupWidth; }

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_buttonTextIds[15] = { 425, 426, 429, 286, 427, 428, 3984, 3984, 3984, 3984, 0, 0, 0, 0, 0 }; // 0x003EBC5C (b6x: 15; g_promptButtons holds 0-14, 15 = none)
// (q31x) From screens_026.cpp: the game has them between the button texts and the data of render_r329.cpp.
CPromptButtons g_promptButtons[10] = {                   // 0x003EBC98
    { 15, 15 }, { 15, 15 }, { 0, 15 }, { 1, 15 }, { 0, 1 }, { 2, 1 }, { 2, 3 }, { 4, 5 }, { 15, 15 }, { 13, 14 },
};
// (q27x) Date and playing-time formats; nothing reads them.
wchar_t g_formatDate[] = L"%1/%2/%3";                    // 0x003EBCE8
wchar_t g_formatHourMin[] = L"%1 Hour %2 Min";           // 0x003EBCFC
wchar_t g_formatHourMins[] = L"%1 Hour %2 Mins";         // 0x003EBD1C
wchar_t g_formatHoursMin[] = L"%1 Hours %2 Min";         // 0x003EBD3C
wchar_t g_formatHoursMins[] = L"%1 Hours %2 Mins";       // 0x003EBD5C
wchar_t g_textMedalsAwarded[] = L"Medals Awarded";       // 0x003EBD80
extern UTF16 g_3EBDA0[];
UTF16 g_3EBDA0[2] = { '-', 0 };                          // 0x003EBDA0 a time that is not there (C_vt_003AB500.cpp)

// ---- widgets_003.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x000cbde0
// Callers 0x75E8D, 0x7765D, 0x88466, 0x8AB3E, 0x8AC3E, 0x934BA, 0xB3BFA (all on g_widgetMgr+0xE70).
void C_vt_003AB5A0::SetPrompt(int prompt, const unsigned short *text, int style, bool flag)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[prompt].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];
    if (g_promptButtons[prompt].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];
    SetPromptTexts(prompt, text, button1, button2, style, flag);
}

// FUNCTION: 0x000cbe40 ?SetPromptTexts@C_vt_003AB5A0@@QAE_NHPBG00H_N@Z
// m23w 6 -> MATCH: the five zero stores at +0x20 are two arrays (labels[2], icons[3]), each through its own pointer.
// Older notes: (m16w 6 unchanged, 17 builds: +0x70 / +0x74 set by an inlined helper 12-19, as one CVec2 28-95, +0x70 / +0x74 / +0x44 / +0x95 through the label or +0x68 pointer 22-38. m12w 6 unchanged, 8 forms: +0x70 through p68 or a reference 22, 30.0 in a local 12-60, an equal-arm label store 6. m9w 6 unchanged, 20 forms: each LayoutPrompt argument in equal arms on another 6, the +0x70 store's address in equal arms 22-37. m8w 6 unchanged, 24 forms: volatile and reordered +0x70 / label stores 6-16, equal arms on LayoutPrompt's arguments 6, a BLOCK_BORDER 6 / 51. h18w 12 -> 6: the +0x70 store after the first two pointers (858 store orders, 163 with AssignRef: none better); h14w 31 -> 12: the five zero stores +0x20..+0x30 through one named pointer; left: two of LayoutPrompt's pushes one or two stores early; about 700 store orders: 10 / 11 only in orders with no reason behind them, not kept; older: f43b 96 -> 31: (1) the +0x60 flag store written after m_active / m_0B (stmtsweep; the game still emits it first): 88; (2) the rows pick written out in each arm of the overlay.m_active if / else, the closed arm without Release tests (the game's 0xCC03F block never tests m_active; one shared pick re-tests it on both paths, the tests copied into the closed arm 145, a bool local 110-116): 31. Left: the game interleaves the first LayoutPrompt's pushes with the +0x74 .. +0x44 stores, ours pushes first (a second sweep of 15 moves: no change). Before, w27b 126 -> 96: the overlap test is one `||` chain `a.y > b.y || (first && b.bottom > first->y) || (!first && b.bottom > a.bottom)` (the game's second `cmp edx,ebx` at 0xCBF49 is the third operand's `!first`, entered from the second's fall-through; `je` for first == 0 jumps past it); swapping the overlay arms (`!m_active` first) 98. Left: the game threads the known `m_active == 0` into the zero arm (no Release test, direct `jg` into the shared push block) and tail-duplicates the `rows` dispatch into both arms; LayoutPrompt's constant pushes interleave with the +0x20..+0x44 stores. Older: esc618 181 -> 126:+0x68
// through a named CVec2 pointer (164), `first` read in the else arm of the first overlap test (159), the rows arms in
// the game's order (151), declared bool / returns true: the game ends `mov al,1` (126; widgetmgr.h + 5 stand-ins);
// left: the LayoutPrompt pushes interleave with the +0x20..+0x44 zero stores in the game, the overlap compare loads.
// Older: frame (and esp,-16), convention and control flow match; the game keeps this=EDI and g_feTextureId/style in ESI (we swap ESI/EDI), schedules the stores/constant loads differently, tail-merges the three D4700 arms differently and returns `mov al,1` (our decl is void); tried: tex local vs direct g_feTextureId, CVec2 temp vs float zero, CVec4 dead local for the frame; esc547 191 -> 181: the prompt byte stored after the tex load (183), g_graphicsManager.m_font escaped in the driver (the game loads it after the +0x84 store); left: LayoutPrompt's pushes scheduled earlier in ours)
// Shows a button-prompt bar: allocates the two layout sprites, lays the rows out (a second time
// with the other boxes when they overlap) and slides the overlay widget to fit the row count.
bool C_vt_003AB5A0::SetPromptTexts(int prompt, const unsigned short *text,
                                   const unsigned short *button1, const unsigned short *button2,
                                   int style, bool flag)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    m_active = true;
    m_0B = false;
    Raw<bool>(0x60) = flag;
    int tex = g_feFade.m_texDict.m_textureId;
    Raw<char>(0x94) = (char)prompt;
    Raw<CFeSpriteDef *>(0x80) = g_feFade.m_texDict.Alloc(tex, m_layer);
    Raw<CFeSpriteDef *>(0x84) = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
    CVec4 aligned16;                    // dead: the original frame is `and esp,-16`
    aligned16.v = _mm_setzero_ps();
    CVec2 zero(0.0f, 0.0f);
    CVec2 *p68 = &Raw<CVec2>(0x68);    // esc618: through a named CVec2 pointer (esc610 form): 181 -> 164
    *p68 = zero;
    Raw<CFont *>(0x78) = g_graphicsManager.m_font;
    Raw<short>(0x7C) = -1;
    Raw<short>(0x7E) = -1;
    Raw<float>(0x74) = 1.0f;
    Raw<float>(0x70) = g_k3A7964;
    // m23w: two arrays (SPromptBarView: labels[2], icons[3]), each through its own pointer (6 -> 0)
    CFeSpriteDef **labels = &Raw<CFeSpriteDef *>(0x20);
    labels[0] = 0;
    labels[1] = 0;
    CFeSpriteDef **icons = &Raw<CFeSpriteDef *>(0x28);
    icons[0] = 0;
    icons[1] = 0;
    icons[2] = 0;
    Raw<int>(0x44) = 0;
    Raw<bool>(0x95) = false;
    LayoutPrompt(&kPromptBox[0].x, &kPromptBox[1].x, &kPromptBox[2].x, text, button1,
                 button2, style);
    CFeSpriteDef *a = Raw<CFeSpriteDef *>(0x80);
    CFeSpriteDef *b = Raw<CFeSpriteDef *>(0x84);
    // w27: the game's chain falls from the `first` test into a second `first == 0` test (cmp edx,ebx at 0xCBF49).
    if (a->pos.y > b->pos.y ||
        (Raw<CFeSpriteDef *>(0x20) && b->size.y + b->pos.y > Raw<CFeSpriteDef *>(0x20)->pos.y) ||
        (!Raw<CFeSpriteDef *>(0x20) && b->size.y + b->pos.y > a->size.y + a->pos.y)) {
        Raw<bool>(0x95) = true;
        LayoutPrompt(&kTallPromptBox[0].x, &kTallPromptBox[1].x, &kTallPromptBox[2].x, text, button1,
                     button2, style);
    }
    int rows;
    char mode = Raw<char>(0x94);
    if (mode == 8)
        rows = 3;
    else if (g_promptButtons[mode].first != 15)     // esc618: the game's arm order (`je` to rows = 0 last)
        rows = Raw<unsigned short>(0x0E);
    else
        rows = 0;
    if (!Raw<bool>(0x60)) {
        CB3PromptsComponent &overlay = g_widgetMgr.m_w0D80;
        CFeWidget *overlayBase = &overlay;
        // f43b: the rows pick is written out in each arm. The open arm re-reads m_active after the three stores
        // (`mov al,[0x550CBA]` behind `cmp eax,1`) and tests it per row arm; the closed arm (0xCC03F) has no
        // Release test at all and jumps into the open arm's D4700 tails.
        if (overlay.m_active) {
            Raw<int>(0x88) = overlay.Raw<int>(0x10);
            Raw<int>(0x8C) = overlay.Raw<int>(0x14);
            Raw<int>(0x90) = overlay.Raw<int>(0x18);
            if (rows > 1) {
                if (overlay.m_active)
                    overlayBase->Release();
                overlay.Func_D4700(0x104, 3);
            } else if (rows == 1) {
                if (overlay.m_active)
                    overlayBase->Release();
                overlay.Func_D4700(4, 0);
            } else {
                if (overlay.m_active)
                    overlayBase->Release();
                overlay.Func_D4700(0, 0);
            }
        } else {
            Raw<int>(0x88) = 0;
            Raw<int>(0x8C) = 0;
            Raw<int>(0x90) = 0;
            if (rows > 1)
                overlay.Func_D4700(0x104, 3);
            else if (rows == 1)
                overlay.Func_D4700(4, 0);
            else
                overlay.Func_D4700(0, 0);
        }
    }
    return true;
}
// ==== end of data ====
// ---- end of it ----

#define g_promptIconTex IN_OBJECT(g_carSlots, 0x5d4, CTexture *(*)[])  // 0x004645EC (one texture per row)

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0


// File-local view of the bar's members behind CFeWidget (the header keeps them as m_data[0x8c]):
// the row structs {text, two flag bytes} at +0x10, the label and icon sprite arrays, the layout state.
struct SPromptRow { const unsigned short *text; char a, b; short pad; };
struct SPromptBarView
{
    char            base[0x0C];
    short           cursor;             // 0x0C
    unsigned short  rowCount;           // 0x0E
    SPromptRow      rows[2];            // 0x10
    CFeSpriteDef   *labels[2];          // 0x20
    CFeSpriteDef   *icons[3];           // 0x28
    char            pad34[0x10];
    CFeSpriteDef   *bar;                // 0x44
    int             m_48;
    char            pad4C[4];
    float           top;                // 0x50
    char            pad54[8];
    float           m_5C;
    bool            flag60;
    char            pad61[7];
    char            textBuf[0x18];      // 0x68
    CFeSpriteSetup *setup;              // 0x80
    CFeSpriteDef   *textBox;            // 0x84
    char            pad88[0x0C];
    char            mode;               // 0x94
};

static __forceinline void SetPromptRow(SPromptRow *row, const unsigned short *text)
{
    row->text = text;
    row->a = 0;
    row->b = 0;
}

// h7w 83 -> 13 (template climb): style pinned with CONV_STACK (not exposed), rowCount = 2 stored inside each arm (VC
// merges them), the label loop indexes v->rows[i] (no walker), rowCount / +0x5C stored through a pointer, the icon
// height through a local. Left then: `top = boxA[1] + boxB[1]` (the game loads boxA[1] first and the boxB pointer late;
// ~90 spellings of the sum and its place: 13 or worse) and the `mov al,[mode]` one row late.
// m8w 8 -> MATCH: the sum goes into a local in front of the mode read, with a volatile read of boxA[1] ONLY (of boxB[1] 13,
// no volatile 15), and is stored behind it.
// FUNCTION: 0x000cc080 ?LayoutPrompt@C_vt_003AB5A0@@QAEXPBM00PBG11H@Z
// History before the match (h8w 13 -> 8:the mode read before the top sum. Left: boxB loaded one row late and the sum's two loads crossed; `boxA[1] + boxB[1]` with the mode first puts boxB in ESI (8). ~525 forms of the sum / mode / pulse statements: none under 8; h1j 151 -> 83: the row set-up is an inlined helper taking the row's pointer, `extra` is read before the rowCount store, title.z / .w are set before .x / .y; left: the game reloads v->mode after the two arms join (+0xEC), ours keeps it in AL from the first test, and the style load and boxB's register follow from that; tried: cursor / rowCount helpers, mode through Raw or a reference, a row-count getter 98-136, rowCount = 2 inside each arm 81 (not kept). f43i 173 -> 151 (CONV_EXPOSE(style) for the dead CONV_STACK pin: style is read from [ebp+0x20] at 0xCC113 and 0xCC13C); w49ag 197 -> 173: a file-local overlay SPromptBarView (named fields, rows[2] of {text, a, b}) and a `SPromptRow *row = v->rows` used for the early row stores and walked (`row++`) in the label loop: the byte [edi+0x94] is then reloaded after the row stores like the game, the loop (walker in [esp+0x10], labels pointer in EBX) and the 244-insn count match; left: VC hoists `lea ecx,[edi+0x10]; mov [esp+0x10],ecx` to the first row store (the game does it at the loop pre-header and stores [edi+0x10] directly), so the row stores go through ECX, and the later reloads (after the 0xC/0xE/0x48/0x5C/0x50 stores) are not reproduced; variants: row[i] indexing with no walker 225 (reload and direct stores like the game, but the loop indexes [edi+ebx*8+0x10]); walker declared only before the loop and the early stores through v->rows[] 263 (no reload); a copy `text = row` as the loop walker 191. Before that: w32e 197 unchanged; the reload of the mode byte [edi+0x94] after every row store is the biggest row group: the stores to +0x10/+0x14/+0x15/+0x18/+0x1C/+0x1D through a row-struct pointer local (`SPromptRow *prow = (SPromptRow *)&Raw<char>(0x10)`) make VC reload the byte like the game (197 -> 188) but also add `lea eax,[edi+0x10]` (247 insns vs 244) and a cached `cl`: not kept (cast row struct, the game has no lea); bool instead of char stores, stores through `char *self = (char *)this`: no change (VC proves the offsets disjoint); the game also holds 0xF in EDX (`mov edx,0xf` then `cmp ecx,edx`, `cmp [idx*8+tbl],edx`) and re-reads boxB [ebp+0xc]; f13d: BEHAVIOUR FIX boxA is the panel ANCHOR and boxB its SIZE (the game passes [ebp+8] in ESI = SetupPanelEx's first parameter, [ebp+0xc] in ECX = its third; g_promptLayoutA = {64,112},{513,241}); ours had them swapped. Also: `char mode` local for the rows test, rows / m_0C as if/else, textScale through a CVec2 temporary. Older: prologue (and esp,-16 via the CVec4 {pivot,anchor} locals), stack convention and body structure match; we cache boxB/mode in ESI/EAX where the game reloads [ebp+0xc] and re-reads byte [edi+0x94] after each byte store, differ in local slot order (tex at esp+0x10, rows esp+8) and constant loads; tried: no CONV_STACK, CONV_STACK on all 7, CVec2 locals, CVec4 pair locals)
// Lays the prompt rows out inside the three boxes (boxA = panel size, boxB = panel anchor, boxC =
// text-box anchor; each a {x, y} pair): the panel, the row labels (or, in mode 8, the icon rows)
// and the title text box. this=EDI, seven stack arguments (ret 0x1C).
void C_vt_003AB5A0::LayoutPrompt(const float *boxA, const float *boxB, const float *boxC,
                                 const unsigned short *text, const unsigned short *button1,
                                 const unsigned short *button2, int style)
{
    CONV_STACK(boxA);
    CONV_STACK(boxB);
    CONV_STACK(boxC);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    SPromptBarView *v = (SPromptBarView *)this;
    int tex = g_feFade.m_texDict.m_textureId;
    int panelId = 0x1B;
    if (v->mode != 1 && !v->flag60)
        panelId = 0x11B;
    CVec2 zero(0.0f, 0.0f);
    v->setup->SetupPanelEx((const CVec2 *)boxA, &zero, (const CVec2 *)boxB, panelId, 0);
    if (g_promptButtons[v->mode].first != 0xF)
        SetPromptRow(&v->rows[0], button1);
    if (g_promptButtons[v->mode].second != 0xF) {
        SetPromptRow(&v->rows[1], button2);
        if (style == g_promptButtons[v->mode].second) {
            v->rowCount = 2;
            v->cursor = 1;
        } else {
            v->rowCount = 2;
            v->cursor = 0;
        }
    } else {
        v->rowCount = 1;
        v->cursor = 0;
    }
    v->m_48 = -1;
    {
        float *pulse = &v->m_5C;        // h7w: stored through a pointer (the game's position in the block)
        *pulse = -1.0f;
    }
    // matching: the volatile read of the first operand keeps the order of the two loads and of the mode read behind them (m8w)
    float top = *(MATCH_VOLATILE const float *)&boxA[1] + boxB[1];
    char mode = v->mode;
    v->top = top;
    int rows;
    if (g_promptButtons[mode].first != 0xF)
        rows = v->rowCount;
    else
        rows = 0;
    float extra;
    if (mode == 8) {
        rows = 3;
        if (style >= 6 && style <= 9)
            v->cursor = (short)(style - 6);
        else
            v->cursor = 0;
        {
            unsigned short *count = &v->rowCount;
            *count = (unsigned short)rows;
        }
        float iconH = kPromptIconSize.y;
        extra = iconH;
        v->top = v->top - 32.0f - (krBoxGap + kPromptIconSize.y) * 2.0f;
        for (int i = 0; i < 3; i++) {
            if (!v->icons[i])
                v->icons[i] = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
            PlaceIcon(i, 320.0f, false);
        }
    } else {
        extra = g_k3A7964;
        v->top = v->top - 32.0f - ((float)rows - 1.0f) * 32.0f;
        for (int i = 0; i < rows; i++) {
            if (!v->labels[i])
                v->labels[i] = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
            float rowY;
            if (v->mode == 8)
                rowY = (float)i * krMenuGapY;
            else
                rowY = (kPromptIconSize.y + 2.0f) * (float)i;
            CVec4 pts;                  // {pivot, anchor}: one 16-byte local in the game
            pts.x = 0.5f;
            pts.y = 0.5f;
            pts.z = 320.0f;
            pts.w = rowY + v->top;
            CVec2 *pivot = (CVec2 *)&pts.x;
            CVec2 *rowPos = (CVec2 *)&pts.z;
            CFeSpriteDef *spr = v->labels[i];
            spr->SetupFontText(g_k3A7964, g_graphicsManager.m_font, rowPos, pivot, &g_feFade.colour, v->rows[i].text, DrawFeMenuText);
            CVec2 ts(1.0f / spr->size.x, 1.0f / spr->size.y);
            spr->textScale = *(CFeTextScale *)&ts;
            spr->m_2C = -1.0f;
        }
    }
    if (v->mode == 0 || v->mode == 1)
        extra = 0.0f;
    v->bar = 0;
    if (rows > 0) {
        v->bar = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
        MoveBar(0.0f);
    }
    CVec4 title;                        // {pos, pivot}: one 16-byte local in the game
    title.z = 0.5f;
    title.w = 0.5f;
    title.x = boxC[0];
    title.y = (v->top - extra * 0.5f - boxA[1]) * 0.5f + boxA[1];
    v->textBox->SetupTextBox(krMessageTotalWidth, (CVec2 *)&title.x, (CVec2 *)&title.z, &g_feFade, text,
                             v->textBuf, 0x67, 0);
}

// .data floats the original builds at start-up (0x570D04 / 0x570CD4 / 0x570C88). g1: the row window was guessed as 0.4;
// the game's initialisers 0x2AA3E0 / 0x2AA400 load .rdata 0x3B22B0 and store its inverse.

// esc683: the two cues through inline candidates. Slot0 is an aligned frame; its direct calls took FindSound
// 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.
static __forceinline void RowSelectCue()
{
    g_sfx.Func_141440();
}
static __forceinline void RowMoveCue()
{
    g_sfx.Func_141400();
}

// The chosen label's pulse: `timer` counts up to 0.4 s; -1 switches it off.
static __forceinline float HoldFlash(float timer)
{
    return timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
}

// What is left (1..0) of a row's slide at clamped time c, for a window that starts at lo.
static __forceinline float RowSlideLeft(float c, float lo)
{
    float u = (c - lo) * krInvItemWindow;
    return 1.0f - u;
}

#define PROMPT_MODE Raw<char>(0x94)
#define ROW_SPRITE(i) \
    (PROMPT_MODE == 8 ? Raw<CFeSpriteDef *>(0x28 + (i) * 4) : Raw<CFeSpriteDef *>(0x20 + (i) * 4))

// FUNCTION: 0x000cc440 ?Slot0@C_vt_003AB5A0@@UAEXH@Z
// h15w MATCH 146 -> 0: the held row's icon is placed by its own PlaceIcon call. PlaceIcon does not read its third argument,
// so the two calls merge and only the game's `cmp esi,eax` without a branch is left (0xCC85F); that one compare also puts
// n and hold in the game's stack slots. History:
// h9w 515 -> 146 (~550 builds over hand-written alternatives): the row count is computed with n = 0 as its third
// value and tested once (VC threads the known arms: the game's `n = 3` block behind the dispatch, and `this` moves to
// EDI); one function-scope CVec2 for the row writes; the colours through a pointer and the held flash through the
// draw data; `held` named before the mode test in the first 3/4 loop. Left: the slots of n and of t / hold are
// exchanged (+0x14 / +0x18), `dt` is the second operand of the pulse's addss.
// w52b (515 unchanged, note only): the diff is mostly a global ESI/EDI swap: the game homes `this` in EDI (push ebx; push
// esi; push edi; mov edi,ecx at entry) and the CVec4/row-pointer webs in ESI, ours the reverse with `push edi` late
// (regwebs.py: every web swapped, weights equal: this w=63, 16+5L). Conventions of all callees agree (conv verdict), no
// call-site audit row; w16a rule 1 (most uses -> ESI) puts `this` in ESI, so the game's `this` must rank below the
// block-local webs: a lever would lower this's counted uses (re-reads of +0x94 through a local are CSE'd) or raise the
// first-defined local; not tried (budget).
// NONMATCHING: w33b 1723 -> 515 (insns 668 -> 587, game 583; skeleton diff 899 -> 52). What moved it, in order:
// (1) no `mode` local: the game re-reads [this+0x94] at every use (PROMPT_MODE) and picks the row sprite with a
// BRANCH `mode == 8 ? icons[i] : labels[i]` (ROW_SPRITE; a sete/lea offset form was the old draft): 1723 -> 1351;
// (2) the clamp is core/maths.h ClampF (the game's maxss/minss through [esp+0x18..0x24]); (3) `CVec2 p = s->pos;
// p.x = ..; s->pos = p;` (the game copies y through EDX); (4) the cases in SOURCE order 2, 5, 3/4 (the game's
// block order; ours had 3/4 before 5): 1320 -> 515; (5) the alpha store is written once per mode arm (the
// game has two colour temporaries, [esp+0x30] / [esp+0x40]). Left: this in EDI / n spilled to [esp+0x14] (ours this
// ESI, n kept in EBX), frame 0x44 vs 0x34 (the game does not overlap the two colour temporaries with the
// case-2 ClampF slots), the `n = 3` arm of the prologue sits after the switch in the game (ours inline: `n = 3`
// first / `else if` forms made it worse, 523), the held label's m_2C store is `add ecx,0x20; [ecx+0xc]` (a
// pointer to the +0x20 sub-object, then +0xC) with the compare after the load, `u` goes through a stack slot in the
// game ([esp+0x28]: store + reload between the multiply and `1 - u`, not ClampF), loop-pointer idiom. The
// kRowWindow/kRowWindowInv/kHoldInv values are inferred, not read from the XCU snapshot.
// w59d (515 unchanged): tried the prologue as `if (first == 0xF) { mode != 8 -> return; n = 3 } else { n = word; n == 0 -> return }`
// (526) and `int n = 3` first with `else if (mode != 8) return` (523); both keep the else arm between the then arm and the
// switch dispatch, the game puts it AFTER the dispatch (then arm falls into `mov edx,[phase]`, the n = 3 arm ends in `jmp` back);
// no source form found. regwebs: in the game the colour-copy / counter webs (esi, 12 sites `mov esi,ecx`, w=32) rank above `this`,
// ours ranks `this` first; no lever moved it.
// Per-frame update of the button prompt: phase 2 slides the rows in with a stagger, phases 3 and 4 fade them
// out, phase 5 moves the cursor (re-placing the old and new rows) and pulses the chosen row's label.
// w33b: the game re-reads the mode byte [this+0x94] at every use (the float / dword stores in between may alias
// it), so there is no `mode` local; the row sprite is a branch between the label array (+0x20) and the icon
// array (+0x28).
void C_vt_003AB5A0::Slot0(int arg)
{
    CVec2 tmp;          // the one position temporary the row writes share
    int n = 0;
    if (g_promptButtons[PROMPT_MODE].first != 0xF)
        n = Raw<unsigned short>(0x0E);
    else if (PROMPT_MODE == 8)
        n = 3;
    if (n == 0)
        return;
    switch (g_feFade.m_phase) {
    case 2: {
        float step = 0.9f / (float)n;
        float t = g_feFade.m_progress;
        for (int i = 0; i < n; i++) {
            float lo = (float)i * step;
            float c = ClampF(t, lo, krRowLength + lo);
            float w = RowSlideLeft(c, lo);
            CFeSpriteDef *s = ROW_SPRITE(i);
            tmp = s->pos;
            tmp.x = 320.0f - w * 320.0f - s->size.x * 0.5f;
            s->pos = tmp;
        }
        MoveBar(t);
        return;
    }
    case 5: {
        if ((int)Raw<unsigned short>(0x0C) != Raw<int>(0x48)) {
            int cur = Raw<int>(0x48);
            if (cur < 0) {
                for (int i = 0; i < n; i++) {
                    CFeSpriteDef *s = ROW_SPRITE(i);
                    tmp = s->pos;
                    tmp.x = 320.0f - s->size.x * 0.5f;
                    s->pos = tmp;
                }
            } else if (PROMPT_MODE == 8) {
                PlaceIcon(cur, 320.0f, false);
            } else {
                PlaceLabel(cur, 320.0f, false);
            }
            RowMoveCue();
            Raw<int>(0x48) = Raw<unsigned short>(0x0C);
            if (PROMPT_MODE == 8)
                PlaceIcon(Raw<int>(0x48), 320.0f, true);
            else
                PlaceLabel(Raw<int>(0x48), 320.0f, true);
            MoveBar(1.0f);
        }
        if (Raw<float>(0x5C) < 0.0f)
            return;
        if (PROMPT_MODE == 8)
            return;
        // The timer +0x5C is the second half of a pair at +0x58: stepped through the pair, dt is loaded first (0xCC7C2).
        CVec2 *pulse = &Raw<CVec2>(0x58);
        pulse->y = *(float *)&arg + pulse->y;
        Raw<CFeSpriteDef *>(0x20 + Raw<int>(0x48) * 4)->m_2C = HoldFlash(pulse->y);
        return;
    }
    case 3:
    case 4: {
        float t0 = g_feFade.m_progress;
        int hold = g_feFade.m_phase == 3 ? (int)Raw<unsigned short>(0x0C) : -1;
        if (Raw<int>(0x48) >= 0) {
            Raw<int>(0x48) = -1;
            RowSelectCue();
            for (int i = 0; i < n; i++) {
                if (PROMPT_MODE == 8) {
                    if (i == hold)
                        PlaceIcon(i, 320.0f, true);
                    else
                        PlaceIcon(i, 320.0f, false);
                } else if (i == hold) {
                    PlaceLabel(i, 320.0f, true);
                    Raw<CFeSpriteDef *>(0x20 + i * 4)->m_2C = -1.0f;
                } else {
                    PlaceLabel(i, 320.0f, false);
                }
            }
        }
        float alpha, holdv;
        if (t0 < 0.5f) {
            alpha = t0 * 2.0f;
            holdv = 1.0f - alpha;
        } else {
            holdv = -1.0f;
            alpha = 1.0f;
        }
        for (int i = 0; i < n; i++) {
            if (i == hold) {
                if (PROMPT_MODE != 8) {
                    // The flash value +0x2C, through the label's draw data (+0x20), as the game (0xCC928).
                    float *drawData = (float *)&Raw<CFeSpriteDef *>(0x20 + i * 4)->invSize;
                    if (holdv < 0.0f)
                        drawData[3] = -1.0f;
                    else
                        drawData[3] = holdv + 2.0f;
                }
            } else if (PROMPT_MODE == 8) {
                CVec4 *colour = &Raw<CFeSpriteDef *>(0x28 + i * 4)->colour;
                CVec4 col = *colour;
                col.w = alpha;
                *colour = col;
            } else {
                CVec4 *colour = &Raw<CFeSpriteDef *>(0x20 + i * 4)->colour;
                CVec4 col = *colour;
                col.w = alpha;
                *colour = col;
            }
        }
        MoveBar(t0);
        return;
    }
    }
}

// The body of CB3PromptsComponent::Func_D5DA0 (0xD5DA0), expanded in Func_CCC90.
static __forceinline void ReopenPrompts(CB3PromptsComponent *w, unsigned __int64 flags, int c)
{
    if (w->m_active)
        ((CFeWidget *)w)->Release();
    w->Func_D4700(flags, c);
}

// CFeTexDict::FreeInline for Func_CCC90, with the null passed in (`nil` is always 0).
static __forceinline void FreePromptSprite(CFeTexDict &dict, void *mem, int layer, int nil)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &dict.m_layers[layer].blocks;
    if ((int)block->next != nil)
        block->next->prev = block->prev;
    if ((int)block->prev != nil) {
        block->prev->next = block->next;
        block->prev = (CFeBlock *)nil;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if ((int)block->next != nil)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000ccc90 ?Func_CCC90@C_vt_003AB5A0@@QAEXXZ
// (MATCH m10w 131 -> 0, 54 builds: (1) the null is a memset local, which VC does not see as the constant 0: it gets a register of its own (EDI)
// and the byte store and byte tests stay out of it (131 -> 76); (2) the slot tests of both loops read the slot in equal arms on `v`, which
// puts `this` above the null (ESI, 76 -> 7); (3) the driver calls it directly from an unaligned function, as the game's callers do (7 -> 0:
// `mov ecx` in front of the pops). Older, all with the constant 0: h1j 154 -> 131:the re-open arm is Func_D5DA0's body inlined with the saved flags / count read in the argument list (ReopenPrompts), so the pair is tested in EAX:ECX and copied to EDI:hi in the arm; the freed slots as two unrolled loops (no effect). Left: only the zero register (EBX, the game EDI). Lab: any single byte use (the m_active store, the flag60 test or one m_active test) puts the zero in EBX; with none at all it goes to EBP; getters, casts, an early return: 131. History: f43b 159 -> 154: the saved count is tested in memory and read into `c` only in the re-open arm, as the game (`cmp [esi+0x90],edi`, then `mov esi,[esi+0x90]` at the arm's head); the zero register is unchanged (with it in EDI the game keeps the flags pair in EAX:ECX for the test and copies it to EDI:EBX in the arm); the flags re-read in each place 172, direct byte tests 161. w20d 159: root cause is the register of the constant zero, not the statements: the game's zero web sits in EDI (xor edi,edi just before the first pointer test) because it has NO byte use (m_active = 0 is `mov byte [esi+0xa],0`, the 0x60 and overlay tests are `mov al,[m]; test al,al`, the same default form as 0xD5DA0), so its temp is EBX and nothing is saved in EBP; ours has byte uses of the zero (`mov [esi+0xa],bl`, `cmp byte,bl`) which restrict the web to EBX and push the tail's three values into EBP; the matched twins 0xD1440/0xB8A10 do use bl for the same byte store (the zero web is shared with the pointer zero there); w20d tried (all 159, tail-form identical): `bool`/`unsigned char` 0x60 test in place of the char local, overlay.m_active tested directly, Func_D5DA0 for the else arm (177); open question: what source makes the byte stores/tests leave the pointer-zero web; the game keeps the null in EDI (ours EBX, hoisted so the m_active store uses bl), stores m_active as an immediate, tests the overlay byte with `mov al,[x]; test al,al` and tail-jumps direct to 0xD5AD0 while we emit a vcall/ebp save; tried: qualified CB3PromptsComponent::Release(), bool/char locals for the 0x60 and m_active tests, volatile m_active store (any byte use of the zero forces EBX), layer+1 fix)
// Release (vtable slot 1): frees the layout sprites and heap blocks, then re-opens the overlay
// widget with the saved parameters (or releases it when they are all zero).
void C_vt_003AB5A0::Func_CCC90()
{
    SPromptBarView *v = (SPromptBarView *)this;
    m_active = false;
    g_feFade.m_texDict.Free(m_layer, v->setup);
    g_feFade.m_texDict.Free(m_layer + 1, v->textBox);
    int nil;                                // always 0
    memset(&nil, 0, sizeof(nil));           // matching: a null the compiler does not see as a constant
    if ((int)v->bar != nil) {
        g_feFade.m_texDict.Free(m_layer + 1, v->bar);
        v->bar = (CFeSpriteDef *)nil;
    }
    // matching: the equal arms raise `this` above the null (no instruction)
    for (int i = 0; i < 2; i++) {
        if ((int)((int)v > 0 ? v->labels[i] : v->labels[i]) != nil) {
            FreePromptSprite(g_feFade.m_texDict, v->labels[i], m_layer + 1, nil);
            v->labels[i] = (CFeSpriteDef *)nil;
        }
    }
    for (int j = 0; j < 3; j++) {
        if ((int)((int)v > 0 ? v->icons[j] : v->icons[j]) != nil) {
            FreePromptSprite(g_feFade.m_texDict, v->icons[j], m_layer + 1, nil);
            v->icons[j] = (CFeSpriteDef *)nil;
        }
    }
    v->setup = (CFeSpriteSetup *)nil;
    v->textBox = (CFeSpriteDef *)nil;
    if (!v->flag60 && g_feFade.m_phase == 5) {
        CB3PromptsComponent &overlay = g_widgetMgr.m_w0D80;
        if (Raw<unsigned __int64>(0x88) == 0 && Raw<int>(0x90) == nil) {
            if (overlay.m_active)
                overlay.CB3PromptsComponent::Release();
        } else {
            ReopenPrompts(&overlay, Raw<unsigned __int64>(0x88), Raw<int>(0x90));
        }
    }
}

// FUNCTION: 0x000ccf00
// Row `index`'s label: font text at (x, row y), 40 high and bold when flag, else 30.
void C_vt_003AB5A0::PlaceLabel(int index, float x, bool flag)
{
    float y;
    if (Raw<char>(0x94) == 8)
        y = (float)index * 40.0f + Raw<float>(0x50);
    else
        y = (kPromptIconSize.y + 2.0f) * (float)index + Raw<float>(0x50);
    float height;
    int style;
    if (flag) {
        style = 1;
        Raw<float>(0x5C) = 0.0f;
        height = 40.0f;
    } else {
        height = g_k3A7964;
        style = 0;
    }
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x20 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style], Raw<const unsigned short *>(0x10 + index * 8), DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000ccff0
// Row `index`'s icon: a g_promptIconSize (w x h) image of the row's texture.
void C_vt_003AB5A0::PlaceIcon(int index, float x, bool held)
{
    float y;
    if (Raw<char>(0x94) == 8)
        y = (float)index * 40.0f + Raw<float>(0x50);
    else
        y = (kPromptIconSize.y + 2.0f) * (float)index + Raw<float>(0x50);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, y);
    Raw<CFeSprite *>(0x28 + index * 4)->SetImage(&pos, &pivot, &kPromptIconSize,
                                                 &g_feFade.m_white,
                                                 g_promptIconTex[index], &uv0, &uv1, 0);
}

// FUNCTION: 0x000cd0a0
// Slides the highlight bar to the cursor row (t = 0..1 between the bar's edge and the row's width).
void C_vt_003AB5A0::MoveBar(float t)
{
    int row = Raw<unsigned short>(0x0C);
    char mode = Raw<char>(0x94);
    float half = 0.0f;
    CFeSpriteDef *spr;
    float top;
    if (mode == 8) {
        spr = Raw<CFeSpriteDef *>(0x28 + row * 4);
        top = spr->size.x + krBarExtraWidthInPixels;
    } else {
        spr = Raw<CFeSpriteDef *>(0x20 + row * 4);
        top = spr->size.x + krBarExtraWidthInPixels;
        half = krBarExtraWidthInPixels * 0.5f;
    }
    t = (top - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y;
    if (mode == 8)
        y = (float)row * 40.0f + Raw<float>(0x50);
    else
        y = (kPromptIconSize.y + 2.0f) * (float)row + Raw<float>(0x50);
    CVec2 anchor(0.0f, y);
    Raw<CFeSpriteSetup *>(0x44)->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - t) + half) * 0.5f, t, &g_feFade.m_white);
}

// FUNCTION: 0x000cd190 ?Func_CD190@C_vt_003AB5A0@@QAEXPBG@Z
// Re-lays the prompt's title text box (this=EAX, text=EDX): centred in the gap above the rows.
void C_vt_003AB5A0::Func_CD190(const unsigned short *text)
{
    float h = 0.0f;
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x84);
    if (!spr)
        return;
    char mode = Raw<char>(0x94);
    if (mode == 8)
        h = kPromptIconSize.y;
    else if (mode != 0 && mode != 1)
        h = g_k3A7964;
    if (Raw<bool>(0x95)) {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(kTallPromptBox[2].x, (Raw<float>(0x50) - h * 0.5f - kTallPromptBox[0].y) * 0.5f + kTallPromptBox[0].y);
        spr->SetupTextBox(krMessageTotalWidth, &pos, &pivot, &g_feFade, text, &Raw<char>(0x68), 3, 0);
    } else {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(kPromptBox[2].x, (Raw<float>(0x50) - h * 0.5f - kPromptBox[0].y) * 0.5f + kPromptBox[0].y);
        spr->SetupTextBox(krMessageTotalWidth, &pos, &pivot, &g_feFade, text, &Raw<char>(0x68), 3, 0);
    }
}

// FUNCTION: 0x000cd2a0
// Moves the cursor with up/down and returns the chosen prompt's result (15 = nothing).
int C_vt_003AB5A0::Poll(char player, bool accept)
{
    CONV_STACK(player);
    if (!m_active)
        return 15;
    if (g_game.input.MenuUp(player) && Raw<unsigned short>(0x0C) != 0) {
        Raw<unsigned short>(0x0C) = Raw<unsigned short>(0x0C) - 1;
        return 15;
    }
    if (g_game.input.MenuDown(player) && Raw<unsigned short>(0x0C) + 1 < Raw<unsigned short>(0x0E)) {
        Raw<unsigned short>(0x0C) = Raw<unsigned short>(0x0C) + 1;
        return 15;
    }
    bool pressed;
    if (!accept)
        pressed = g_game.input.MenuSelect(player);
    else
        pressed = g_game.input.MenuAccept(player);
    if (!pressed)
        return 15;
    char mode = Raw<char>(0x94);
    if (mode != 8)
        return (&g_promptButtons[mode].first)[Raw<unsigned short>(0x0C)];
    return Raw<unsigned short>(0x0C) + 6;
}

#ifdef B3_WHOLE_PROGRAM
// p5x: vtable 0x3AB5A0 slot 1 is 0xCCC90 itself: one function under two names (as CB3TableComponent's, widgets_007.cpp).
#pragma comment(linker, "/alternatename:?Release@C_vt_003AB5A0@@UAEXXZ=?Func_CCC90@C_vt_003AB5A0@@QAEXXZ")
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
