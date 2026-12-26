// Front-end widget C_vt_003AB5C8 (config/tu_split.csv tu 311, 0xD2C40-0xD3AF0, .CRT$XCU segment
// 296: headers H1 H2 H3 H5 H4 H6): a 3 x 3 grid of labelled settings. (W4D)
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite
#include "frontend/C_vt_003AB5C8.h"
#include "net/fesprites.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "frontend/feicons.h"           // g_graphicsManager.m_font, CFeSpriteDef::SetupFontText
#include "frontend/febar.h"             // CFeBarSprite::Setup
#include "hud/awardswidget.h"           // g_hudFontTextDraw
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// This TU's own layout statics (0x571130-0x571174; .CRT$XCU initialisers).
static float kPanelWidth  = 368.0f;     // 0x571154
static float kPanelHeight = 240.0f;     // 0x571130
static float kPanelX      = 240.0f;     // 0x57119C
static float kPanelY      = 96.0f;      // 0x571170
static CVec2 s_titlePos(610.0f, 76.0f); // 0x407D60 (x: initialiser 0x2ACB40)

struct CTexture;
#define g_feSettingsTexture IN_OBJECT(g_carSlots, 0x5e8, struct CTexture **)  // 0x00464600


// The medal counts of the profile (g_calculatedData.m_medals, m_medalsByKind).
// The panel's column 0 is the region's sum, columns 1 and 2 its race and its crash events.
#include "profile/calculateddata.h"

// One number of the (row, column) cell; 0 outside the grid. Each row's column switch yields one value, so
// the arms load into one register and merge before the result is taken.
#define SEL_A(cell) (cell).byLevel[1]
#define SEL_B(cell) (cell).byLevel[2]
#define SEL_C(cell) (cell).byLevel[3]
#define SEL_D(cell) (cell).total
#define SEL_REST(cell) ((cell).total - (cell).byLevel[1] - (cell).byLevel[2] - (cell).byLevel[3])
// o5x: the crash cell by value: as a reference 0xD2D50 loads its first number in front of the region's (two registers exchanged, 16).
#define DEFINE_CELL_GETTER_ROW(NAME, SEL) \
static __forceinline int NAME##Row(const SRegionCount &race, SRegionCount crash, const SRegionCount &all, int col) \
{ \
    int r; \
    switch (col) { \
    case 1:  r = SEL(race); break; \
    case 2:  r = SEL(crash); break; \
    default: r = SEL(all); break; \
    } \
    return r; \
} \
static __forceinline int NAME(int row, int col) \
{ \
    int v; \
    switch (row) { \
    case 0:  v = NAME##Row(g_calculatedData.m_medalsByKind[0], g_calculatedData.m_medalsByKind[1], g_calculatedData.m_medals[0], col); break; \
    case 1:  v = NAME##Row(g_calculatedData.m_medalsByKind[2], g_calculatedData.m_medalsByKind[3], g_calculatedData.m_medals[1], col); break; \
    case 2:  v = NAME##Row(g_calculatedData.m_medalsByKind[4], g_calculatedData.m_medalsByKind[5], g_calculatedData.m_medals[2], col); break; \
    default: v = 0; break; \
    } \
    return v; \
}
DEFINE_CELL_GETTER_ROW(CellAm, SEL_A)
DEFINE_CELL_GETTER_ROW(CellBm, SEL_B)
DEFINE_CELL_GETTER_ROW(CellCm, SEL_C)
DEFINE_CELL_GETTER_ROW(CellDm, SEL_D)
DEFINE_CELL_GETTER_ROW(CellRestm, SEL_REST)


extern float g_meterPosY[3];                    // 0x005711FC
extern float g_meterPosX[3];                    // 0x00571208

// Appends src to dst (WStrCat expanded inline) and returns the new terminator.
static __forceinline UTF16 *CatEnd(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
    return dst;
}

// Bump allocator for screen texts (UTF-16 units).
static __forceinline UTF16 *AllocText(int units)
{
    UTF16 *r = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += units;
    return r;
}

// Writes a signed number, with the minus sign in front when negative.
static __forceinline void WriteSigned(UTF16 *p, int v)
{
    if (v < 0) {
        *p++ = g_minusSign;
        v = -v;
    }
    IntToWStr(p, v, 1, 0);
}
// Open's form: the value is negated before the sign is written.
static __forceinline void WriteSignedN(UTF16 *p, int v)
{
    if (v < 0) {
        v = -v;
        *p++ = g_minusSign;
    }
    IntToWStr(p, v, 1, 0);
}

// FUNCTION: 0x000d2c40
// Builds the settings panel: a textured background sprite with a right-aligned title text above it.
// esc122: the title text is read in the argument list (a `text` local loads it before the pushes, into ECX),
// and the SetText stand-in reads *pivot (without that, the tpivot stores were scheduled before the pushes).
void C_vt_003AB5C8::BuildPanel()
{
    int root = g_feFade.m_texDict.m_textureId;
    CTexture *texture = g_feSettingsTexture;
    CFeSprite *panel = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer);
    m_panel = panel;
    {
    CVec2 size(kPanelWidth, kPanelHeight);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(kPanelX, kPanelY);
    panel->SetImage(&pos, &pivot, &size, &g_feFade.m_white, texture, &uv0, &uv1, 0);
    }
    CFeSprite *title = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 2);
    m_title = title;
    {
    CVec2 titlePivot(1.0f, 0.0f);
    title->SetText(&s_titlePos, &titlePivot, &g_feFade.m_text, &g_feFade.m_text2, 26.0f, 1.5f, g_textBank->strings[0x9AB], 0x21, 3.4028235e38f);
    }
}

// FUNCTION: 0x000d3860
// Releases the three rows of sprites back to the frontend texture dictionary and clears the pointers.
void C_vt_003AB5C8::FreeSprites()
{
    for (int row = 0; row < 3; row++) {
        if (m_a[row]) {
            g_feFade.m_texDict.FreeInline(m_a[row], m_layer + 1);
            m_a[row] = 0;
        }
        if (m_b[row]) {
            g_feFade.m_texDict.FreeInline(m_b[row], m_layer + 1);
            m_b[row] = 0;
        }
        if (m_c[row]) {
            g_feFade.m_texDict.FreeInline(m_c[row], m_layer + 1);
            m_c[row] = 0;
        }
        if (m_d[row]) {
            g_feFade.m_texDict.FreeInline(m_d[row], m_layer + 2);
            m_d[row] = 0;
        }
        if (m_f[row]) {
            g_feFade.m_texDict.FreeInline(m_f[row], m_layer + 2);
            m_f[row] = 0;
        }
        if (m_g[row]) {
            g_feFade.m_texDict.FreeInline(m_g[row], m_layer + 2);
            m_g[row] = 0;
        }
    }
}

// FUNCTION: 0x000d3a80
void C_vt_003AB5C8::Release()
{
    m_active = false;
    if (m_panel) {
        g_feFade.m_texDict.Free(m_layer, m_panel);
        m_panel = 0;
    }
    if (m_title) {
        g_feFade.m_texDict.Free(m_layer + 2, m_title);
        m_title = 0;
    }
    FreeSprites();
}

// FUNCTION: 0x000d3ad0
void C_vt_003AB5C8::SetValue(int v)
{
    FreeSprites();
    m_current = v;
    Layout();
}

extern float g_fe_571174, g_fe_571164;          // 0x571174, 0x571164
#include "core/vec4init.h"
extern CVec4 g_feBarCentreB;  // 0x004A33F0 (all zero)
extern SVec4Init g_feBarOuterBData;  // 0x00407D50
#define g_feBarOuterB ((CVec4 &)g_feBarOuterBData)
extern SVec4Init g_feBarOuterAData;  // 0x00407D40
#define g_feBarOuterA ((CVec4 &)g_feBarOuterAData)
extern SVec4Init g_feBarCentreAData;  // 0x00407D30
#define g_feBarCentreA ((CVec4 &)g_feBarCentreAData)
extern float g_settingsRowX[3];                 // 0x00571214
extern float g_settingsRowY[3];                 // 0x00571220

// FUNCTION: 0x000d3060 (m26w MATCH 6 -> 0: the columns through their own member arrays, `value` named before `label`: the order of the references picks the array VC bases the loop pointer on. History: m15w 6 unchanged, 32 builds: `cell = &m_b[row]` inside the loop puts the lea in the game's place but bases it on m_f (31-33). m8w 6 unchanged, 10 forms: BLOCK_BORDERs and equal arms 11-127. h18w 15 -> 6: the value text's end point named. Left: `lea ebx,[esi+0x1c]` (cell)
// stands one row early, in front of the store of row * 3's zero; 40 loop / declaration-order forms, an explicit
// row * 3 counter 65-87, a do-while 139. h16w 26 -> 15: SetupFontText takes the height first; h6w 114 -> 26: the driver escapes g_graphicsManager.m_font / g_hudFontTextDraw (100), one walking pointer on m_b's row for all columns, stepped before `row` (73), the value text's position as a sum of two CVec2 temporaries, the indent first (26). Left: `lea ebx` one row early and which XMM register takes the y sum. Tried: 45 forms of that sum and of the scale stores. Before: w32e 114 unchanged; the value text's position as three statements `y = rowY + top + 14; x = size.x + g571174 + rowX; k = size.y * 0.4f; pos = (k + x, y + k)` gives equal instruction counts (307 = 307) but 147: VC still loads rowY after x and the sum order differs; the textScale pair store order (game x then y in every block, ours y then x in blocks 2 and 3 only) and the base register (m_b vs m_f) are the real remaining differences; w25c 114 -> 114 (frame 0xD0, conventions and every call set-up agree; written through the named m_a..m_g arrays now, same code as the `&m_b[row]` pointer walk): the game's loop base register is `lea ebx,[esi+0x1c]` = &m_b[0] (Allocs at [ebx], +0xc, -0xc, +0x30, +0x3c) where ours takes &m_f[0] (esi+0x4c), which shifts every [ebx+..] displacement (about 20 operand rows); the base follows neither the first access, the access order, nor the label/value references (direct m_f[row]/m_g[row] reads: 196); the value text's `k` and pos sums are scheduled differently (game: rowY, size.x, size.y*0.4 loaded first into xmm0/1/2; k inlined twice: 354) and the textScale stores of blocks 2 and 3 are x-last in ours (game x first); esc571 132 -> 114: the four textScale stores through a named `CVec2 *` local (esc569's punned-store form; the first alone: 124). Before: first draft, 1 compile (harness stand-ins for SetFontText/Setup are new, the Layout stand-in is gone); the game keeps ~25 locals in the frame (0xD0) with the three CVec2 per bar built in the prologue, we have not matched the frame or the XMM homes; logic follows the disassembly: per row five Allocs (m_b, m_c, m_a at layer + 1, m_f, m_g at + 2), three CFeBarSprite::Setup bars under the meter, then label/value text laid out twice (left aligned, then centred as a pair); not tried: register homes, local CVec2 scopes, the bar locals shared between calls)
// Lays out the rows of the settings box: for each of the three rows the meter bars and the label /
// value text pair (this on the stack).
void C_vt_003AB5C8::Layout()
{
    int root = g_feFade.m_texDict.m_textureId;
    LayoutMeters();
    CVec2 size1(95.0f, 2.0f);
    CVec2 zero1(0.0f, 0.0f);
    CVec2 size2(95.0f, 2.0f);
    CVec2 zero2(0.0f, 0.0f);
    CVec2 size3;
    size3.x = 95.0f;
    CVec2 zero3(0.0f, 0.0f);
    CVec2 pivot1(0.5f, 0.0f);
    CVec2 pivot2(0.5f, 0.0f);
    CVec2 pivot3(0.0f, 1.0f);
    CVec2 pivot4(0.0f, 1.0f);
    for (int row = 0; row < 3; row++) {
        // The row's five sprites: three bars (m_b, m_c, m_a) and the label / value text (m_f, m_g).
        m_b[row] = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 1);
        m_c[row] = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 1);
        m_a[row] = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 1);
        m_f[row] = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 2);
        m_g[row] = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 2);
        CFeSprite *meter = m_d[row];
        float top = meter->size.y + meter->pos.y - meter->pos.y;
        float y2 = top + 12.0f;
        y2 += g_k3A7964;
        {
            CVec2 pos(g_settingsRowX[row], g_settingsRowY[row]);
            ((CFeBarSprite *)m_b[row])->Setup(&pos, &zero1, &size1, &g_feBarOuterA, 0.0f, &g_feBarCentreA);
        }
        {
            CVec2 pos(g_settingsRowX[row], g_settingsRowY[row] + y2 + 2.0f);
            ((CFeBarSprite *)m_c[row])->Setup(&pos, &zero2, &size2, &g_feBarOuterA, 0.0f, &g_feBarCentreA);
        }
        {
            size3.y = y2;
            CVec2 pos(g_settingsRowX[row], g_settingsRowY[row] + 2.0f);
            ((CFeBarSprite *)m_a[row])->Setup(&pos, &zero3, &size3, &g_feBarOuterB, 0.0f, &g_feBarCentreB);
        }
        // m26w: matching: `value` before `label` puts the loop's pointer on m_b's row, as in the game (label first: m_f)
        CFeSpriteDef *&value = (CFeSpriteDef *&)m_g[row];
        CFeSpriteDef *&label = (CFeSpriteDef *&)m_f[row];
        CFeSprite *&bar = m_c[row];
        {
            CFeSpriteDef *s = label;
            CVec2 pos(g_fe_571174 + g_settingsRowX[row], g_settingsRowY[row] + top + 14.0f);
            s->SetupFontText(g_fe_571164, g_graphicsManager.m_font, &pos, &pivot1, &g_feFade.m_selected, m_label[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;
            *scale = inv;
        }
        {
            // the label's end plus an indent of 0.4 of its height each way
            // h18w: a named end point, its x before the indent and its y after it (15 -> 6)
            CFeSpriteDef *l = label;
            CVec2 end;
            end.x = l->size.x + g_fe_571174 + g_settingsRowX[row];
            float indent = l->size.y * 0.4f;
            end.y = g_settingsRowY[row] + top + 14.0f;
            CVec2 pos;
            pos = CVec2(indent + end.x, end.y + indent);
            CFeSpriteDef *s = value;
            s->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &pos, &pivot2, &g_feFade.colour, m_value[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;
            *scale = inv;
        }
        float centred;
        {
            CFeSpriteDef *s = label;
            centred = g_fe_571174 + g_settingsRowX[row] - (value->size.x + s->size.x + 6.0f) * 0.5f;
            CVec2 pos(centred, bar->size.y + bar->pos.y - 4.0f);
            s->SetupFontText(g_fe_571164, g_graphicsManager.m_font, &pos, &pivot3, &g_feFade.m_selected, m_label[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;
            *scale = inv;
        }
        {
            CVec2 pos(label->size.x + centred + 3.0f, bar->size.y + bar->pos.y - 4.0f);
            CFeSpriteDef *s = value;
            s->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &pos, &pivot4, &g_feFade.colour, m_value[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;
            *scale = inv;
        }
    }
}

// FUNCTION: 0x000d3590 ?Open@C_vt_003AB5C8@@
// ddc: matches with the per-row merged getters (CellAm..CellDm) and the negate-first WriteSignedN.
// Opens the panel on the given entry: builds the nine label and "/value" text pairs
// (3x3 grid) from the settings tables, then the panel and the entry sprites.
bool C_vt_003AB5C8::Open(int currentEntry)
{
    CONV_STACK_THIS();
    m_current = currentEntry;
    m_active = true;
    m_0B = false;
    UTF16 *text = AllocText(0x80);
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            int cm = CellCm(row, col);
            int bm = CellBm(row, col);
            int am = CellAm(row, col);
            WriteSignedN(text, am + bm + cm);
            m_label[row * 3 + col] = text;
            text += WStrLen(text) + 1;
            WriteSignedN(CatEnd(text, L"/"), CellDm(row, col));
            m_value[row * 3 + col] = text;
            text += WStrLen(text) + 1;
        }
    }
    BuildPanel();
    Layout();
    return true;
}

// esc692: SetupMeter 0xFA4E0 (one argument in EBX in the game) through an inline candidate: LayoutMeters is
// reached from the aligned Show 0x80290 / Slot0 0x804D0 of C_vt_003ABF44 through SetValue and Layout (esc568).
static __forceinline void MeterSetup(CFeSpriteSetup *s, const CVec2 *anchor, const CVec2 *pivot, int a, int b,
                                     int c, int d)
{
    s->SetupMeter(anchor, pivot, a, b, c, d);
}

// FUNCTION: 0x000d2d50
// h10w 63 -> 0 (MATCH): the cells are SRegionCount {byLevel[4], total}, so the first number read sits at +4 of its
// table and not at the table's own address. VC sorts the terms of `total - a - b - c` by symbol and offset: with a at
// offset 0 of the symbol two of the nine arms subtracted a last and the shared tail broke up. History: (f43f 70 -> 63: the counter is declared and zeroed BEFORE the pivot (`int i = 0; CVec2 pivot(..); for (; i < 3; i++)`: the game stores i at [ebp-0x14] in front of the two pivot stores). The rest getter again: all nine game arms leave b in EDX and c in ECX and share `sub eax,edx; sub eax,ecx` (0xD2FE9), ours shares only `sub eax,ecx`; tried: one switch copying the whole CSettingCell to a local and `d - a - b - c` behind it (289), a rest getter whose arms set r = d - a and two out-values b, c with `return v - b - c` and `default: return 0` (228; both change the registers of the whole function); kept CellRestm. Before: w50c 350 -> 70:the four getters are Open's per-row merged forms (CellCm / CellBm / CellAm / CellRestm: each row's column switch yields one value, the arms jump to one store), not the per-arm-return CellC..CellRest; frame 0x30, counter spill, conv (SetupMeter d in EBX) and every row up to the d - a - b - c getter now agree (the earlier note's "d on the stack" was the old getters' frame). Left: the rest getter's row-0 arms. The game's 9 arms all load d, a, b, c, subtract a in the arm (row 0 reuses the a the a-getter preloaded into EBX/EDX/ECX) and share one tail `sub eax,edx; sub eax,ecx` (b in EDX, c in ECX in every arm); ours folds b as a memory operand / swaps ECX and EDX in the row-0 arms, so the tail is only `sub eax,ecx` and those arms subtract everything themselves (+8 instructions, 5 regalloc rows); tried: plain per-arm-return CellRest for d (320), d - a / b / c as three merged out-values x - y - z (420, VC folds the nine arms to 222 instructions), SEL_REST as Restm (70, kept))
// // Builds the three meter sprites (one per row): each shows the cell's c, b, a and d - a - b - c.
void C_vt_003AB5C8::LayoutMeters()
{
    int root = g_feFade.m_texDict.m_textureId;
    int i = 0;
    CVec2 pivot(0.0f, 0.0f);
    for (; i < 3; i++) {
        int c = CellCm(i, m_current);
        int b = CellBm(i, m_current);
        int a = CellAm(i, m_current);
        int d = CellRestm(i, m_current);
        CFeSpriteSetup *s = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer + 2);
        m_d[i] = (CFeSprite *)s;
        CVec2 anchor(g_meterPosX[i], g_meterPosY[i]);
        MeterSetup(s, &anchor, &pivot, c, b, a, d);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
SVec4Init g_feBarCentreAData = { 0.25882354f, 0.37254903f, 0.5568628f, 1.0f }; // 0x00407D30
SVec4Init g_feBarOuterAData = { 0.36862746f, 0.53333336f, 0.7921569f, 1.0f }; // 0x00407D40
SVec4Init g_feBarOuterBData = { 0.0f, 0.0f, 0.0f, 0.6f }; // 0x00407D50
CVec4 g_feBarCentreB;                                    // 0x004A33F0
float g_fe_571174 = StartValue(47.5f);                   // 0x00571174
float g_settingsRowX[3] = { StartValue(280.0f), StartValue(384.0f), StartValue(496.0f) }; // 0x00571214
float g_settingsRowY[3] = { StartValue(160.0f), StartValue(144.0f), StartValue(155.2f) }; // 0x00571220
float g_meterPosX[3] = { StartValue(294.5f), StartValue(398.5f), StartValue(510.5f) }; // 0x00571208
float g_meterPosY[3] = { StartValue(168.0f), StartValue(152.0f), StartValue(163.2f) }; // 0x005711FC
float g_fe_571164 = StartValue(36.0f);                   // 0x00571164
// ==== end of data ====
