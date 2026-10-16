// Front-end widget C_vt_003AB5C8 (config/tu_split.csv tu 311, 0xD2C40-0xD3AF0, .CRT$XCU segment
// 296: headers H1 H2 H3 H5 H4 H6): a 3 x 3 grid of labelled settings. (W4D)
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
#include "frontend/feicons.h"           // g_font, CFeSpriteDef::SetupFontText
#include "frontend/febar.h"             // CFeBarSprite::Setup
#include "hud/awardswidget.h"           // g_hudFontTextDraw

// This TU's own layout statics (0x571130-0x571174; .CRT$XCU initialisers).
static float kPanelWidth  = 368.0f;     // 0x571154
static float kPanelHeight = 240.0f;     // 0x571130
static float kPanelX      = 240.0f;     // 0x57119C
static float kPanelY      = 96.0f;      // 0x571170
static CVec2 s_titlePos(0.0f, 76.0f);   // 0x407D60

extern struct CTexture *g_feSettingsTexture;    // 0x00464600

extern unsigned short *g_feTextHeap;            // 0x00559278 (screens_C_vt_003ABF04.h)

// Settings tables (0x44D170-0x44D244; zero in the image, filled at run time): 3 x 3 cells of five
// ints. Column 0 lives in g_settingsCol0[row] (stride 0x14), columns 1 and 2 are interleaved
// per row in g_settingsCol12[row][col - 1] (row stride 0x28). Placeholder names.
struct CSettingCell { int a, b, c, d, e; };
extern CSettingCell g_settingsCol0[3];          // 0x0044D170
extern CSettingCell g_settingsCol12[3][2];      // 0x0044D1C8

// One field of the (row, column) cell; 0 outside the grid.
#define DEFINE_CELL_GETTER(NAME, SEL)                                         static __forceinline int NAME(int row, int col)                                 {                                                                                   switch (row) {                                                                  case 0:                                                                             switch (col) {                                                              case 1:  return SEL(g_settingsCol12[0][0]);                                case 2:  return SEL(g_settingsCol12[0][1]);                                default: return SEL(g_settingsCol0[0]);                                    }                                                                       case 1:                                                                             switch (col) {                                                              case 1:  return SEL(g_settingsCol12[1][0]);                                case 2:  return SEL(g_settingsCol12[1][1]);                                default: return SEL(g_settingsCol0[1]);                                    }                                                                       case 2:                                                                             switch (col) {                                                              case 1:  return SEL(g_settingsCol12[2][0]);                                case 2:  return SEL(g_settingsCol12[2][1]);                                default: return SEL(g_settingsCol0[2]);                                    }                                                                       }                                                                               return 0;                                                                   }
#define SEL_A(cell) (cell).a
#define SEL_B(cell) (cell).b
#define SEL_C(cell) (cell).c
#define SEL_D(cell) (cell).d
#define SEL_REST(cell) ((cell).d - (cell).a - (cell).b - (cell).c)
DEFINE_CELL_GETTER(CellA, SEL_A)
DEFINE_CELL_GETTER(CellB, SEL_B)
DEFINE_CELL_GETTER(CellC, SEL_C)
DEFINE_CELL_GETTER(CellD, SEL_D)
DEFINE_CELL_GETTER(CellRest, SEL_REST)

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
    UTF16 *r = g_feTextHeap;
    g_feTextHeap += units;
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

// FUNCTION: 0x000d2c40 (NONMATCHING only the title SetText set-up differs: the game loads the string straight into EAX after `push eax`, ours via ECX with a text local and the colour2 push moves; tried: decl-order permutations, pivot reuse, text/strings locals, compound literal pivot; suspect: text expression placement or SetText stand-in; best score 15)
void C_vt_003AB5C8::BuildPanel()
{
    int root = g_feTexDict.m_textureId;
    CTexture *texture = g_feSettingsTexture;
    CFeSprite *panel = (CFeSprite *)g_feTexDict.Alloc(root, m_layer);
    m_panel = panel;
    {
    CVec2 size(kPanelWidth, kPanelHeight);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(kPanelX, kPanelY);
    panel->SetImage(&pos, &pivot, &size, &g_feWhite, texture, &uv0, &uv1, 0);
    }
    CFeSprite *title = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 2);
    m_title = title;
    {
    const unsigned short *text = g_textBank->strings[0x9AB];
    CVec2 tpivot(1.0f, 0.0f);
    title->SetText(&s_titlePos, &g_feTextColour, &g_feTextColour2, 26.0f, 1.5f, 0x21, 3.4028235e38f,
                   &tpivot, text);
    }
}

// FUNCTION: 0x000d3860
// Frees the entry sprites.
void C_vt_003AB5C8::FreeSprites()
{
    for (int i = 0; i < 3; i++) {
        if (m_a[i]) {
            g_feTexDict.FreeInline(m_a[i], m_layer + 1);
            m_a[i] = 0;
        }
        if (m_b[i]) {
            g_feTexDict.FreeInline(m_b[i], m_layer + 1);
            m_b[i] = 0;
        }
        if (m_c[i]) {
            g_feTexDict.FreeInline(m_c[i], m_layer + 1);
            m_c[i] = 0;
        }
        if (m_d[i]) {
            g_feTexDict.FreeInline(m_d[i], m_layer + 2);
            m_d[i] = 0;
        }
        if (m_f[i]) {
            g_feTexDict.FreeInline(m_f[i], m_layer + 2);
            m_f[i] = 0;
        }
        if (m_g[i]) {
            g_feTexDict.FreeInline(m_g[i], m_layer + 2);
            m_g[i] = 0;
        }
    }
}

// FUNCTION: 0x000d3a80
void C_vt_003AB5C8::Release()
{
    m_active = false;
    if (m_panel) {
        g_feTexDict.Free(m_layer, m_panel);
        m_panel = 0;
    }
    if (m_title) {
        g_feTexDict.Free(m_layer + 2, m_title);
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

extern CVec4 g_feColourSelected;                // 0x00557890
extern float g_fe_571174, g_fe_571164;          // 0x571174, 0x571164
extern CVec4 g_feBarCentreA, g_feBarOuterA, g_feBarCentreB, g_feBarOuterB;  // 0x407D30, 0x407D40, 0x4A33F0, 0x407D50

// FUNCTION: 0x000d3060 (NONMATCHING first draft, 1 compile (harness stand-ins for SetFontText/Setup are new, the Layout stand-in is gone); the game keeps ~25 locals in the frame (0xD0) with the three CVec2 per bar built in the prologue, we have not matched the frame or the XMM homes; logic follows the disassembly: per row five Allocs (m_b, m_c, m_a at layer + 1, m_f, m_g at + 2), three CFeBarSprite::Setup bars under the meter, then label/value text laid out twice (left aligned, then centred as a pair); not tried: register homes, local CVec2 scopes, the bar locals shared between calls)
// Lays out the rows of the settings box: for each of the three rows the meter bars and the label /
// value text pair (this on the stack).
void C_vt_003AB5C8::Layout()
{
    int root = g_feTexDict.m_textureId;
    LayoutMeters();
    const float *mp = g_meterPosX;      // +3: column x (0x571214), +6: row y (0x571220)
    CVec2 barSize(95.0f, 2.0f);
    CVec2 zero(0.0f, 0.0f);
    for (int row = 0; row < 3; row++) {
        m_b[row] = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 1);
        m_c[row] = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 1);
        m_a[row] = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 1);
        m_f[row] = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 2);
        m_g[row] = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 2);
        CFeSprite *meter = m_d[row];
        float top = meter->size.y + meter->pos.y - meter->pos.y;
        float y2 = top + 12.0f + 30.0f;
        float x1 = mp[row + 3];
        float y1 = mp[row + 6];
        CVec2 anchor1(x1, y1);
        ((CFeBarSprite *)m_b[row])->Setup(&anchor1, &zero, &barSize, &g_feBarCentreA, 0.0f, &g_feBarOuterA);
        CVec2 anchor2(x1, y1 + y2 + 2.0f);
        ((CFeBarSprite *)m_c[row])->Setup(&anchor2, &zero, &barSize, &g_feBarCentreA, 0.0f, &g_feBarOuterA);
        CVec2 size3(95.0f, y2);
        CVec2 anchor3(x1, y1 + 2.0f);
        ((CFeBarSprite *)m_a[row])->Setup(&anchor3, &zero, &size3, &g_feBarCentreB, 0.0f, &g_feBarOuterB);
        CFeSpriteDef *label = (CFeSpriteDef *)m_f[row];
        CFeSpriteDef *value = (CFeSpriteDef *)m_g[row];
        const unsigned short *labelText = m_label[row * 3 + m_current];
        const unsigned short *valueText = m_value[row * 3 + m_current];
        float x0 = g_fe_571174 + x1;
        CVec2 anchorL(x0, y1 + top + 14.0f);
        label->SetupFontText(g_font, &anchorL, &zero, &g_feColourSelected, labelText,
                             (PFN_FeSpriteDraw)g_hudFontTextDraw, g_fe_571164);
        *(CVec2 *)&label->textScale = CVec2(2.0f / label->size.x, 2.0f / label->size.y);
        CVec2 anchorV(label->size.x + x0 + 0.0f, y1 + top + 14.0f + label->size.y * 0.4f);
        value->SetupFontText(g_font, &anchorV, &zero, &g_feFade.colour, valueText,
                             (PFN_FeSpriteDraw)g_hudFontTextDraw, 24.0f);
        *(CVec2 *)&value->textScale = CVec2(2.0f / value->size.x, 2.0f / value->size.y);
        float centred = x0 - (value->size.x + label->size.x + 6.0f) * 0.5f;
        CVec2 anchorL2(centred, m_c[row]->size.y + m_c[row]->pos.y - 4.0f);
        label->SetupFontText(g_font, &anchorL2, &zero, &g_feColourSelected, labelText,
                             (PFN_FeSpriteDraw)g_hudFontTextDraw, g_fe_571164);
        *(CVec2 *)&label->textScale = CVec2(2.0f / label->size.x, 2.0f / label->size.y);
        CVec2 anchorV2(label->size.x + centred + 3.0f, anchorL2.y);
        value->SetupFontText(g_font, &anchorV2, &zero, &g_feFade.colour, valueText,
                             (PFN_FeSpriteDraw)g_hudFontTextDraw, 24.0f);
        *(CVec2 *)&value->textScale = CVec2(2.0f / value->size.x, 2.0f / value->size.y);
    }
}

// FUNCTION: 0x000d3590 ?Open@C_vt_003AB5C8@@ (NONMATCHING convention/frame/body shape agree; differs: the game copies the bump-allocator pointer eax->ecx->edi and enters the row loop with `jmp` over an alignment pad (ours loads straight into edi and falls into a `lea esp,[esp]` pad); rest of the diff was offset-shifted so not verified line by line; tried: += 0x80 vs AllocText inline, base/buf copy, do/while loops, CONV_STACK_THIS)
// 
// Builds the nine label / "/value" text pairs from the settings tables, then the panel and the
// entry sprites.
bool C_vt_003AB5C8::Open(int v)
{
    CONV_STACK_THIS();
    m_current = v;
    m_active = true;
    m_0B = false;
    UTF16 *buf = AllocText(0x80);
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            int c = CellC(row, col);
            int a = CellA(row, col);
            int b = CellB(row, col);
            WriteSigned(buf, a + b + c);
            m_label[row * 3 + col] = buf;
            buf += WStrLen(buf) + 1;
            int d = CellD(row, col);
            UTF16 *end = CatEnd(buf, L"/");
            WriteSigned(end, d);
            m_value[row * 3 + col] = buf;
            buf += WStrLen(buf) + 1;
        }
    }
    BuildPanel();
    Layout();
    return true;
}

// FUNCTION: 0x000d2d50 ?LayoutMeters@C_vt_003AB5C8@@ (NONMATCHING the game spills the row counter [ebp-0x14] and keeps 0 in ECX, frame 0x30; ours keeps the counter in EBX (frame 0x28), and SetupMeter d is passed on the stack (ret 0x10) in our build instead of EBX: alignment context of the harness (R7d); tried: scalar-only getters, separate rest getter (d-a-b-c loaded in its own switch like the game), root escaped, ALIGN_PROVIDER helper vs plain caller)
// // Builds the three meter sprites (one per row): each shows the cell's c, b, a and d - a - b - c.
void C_vt_003AB5C8::LayoutMeters()
{
    int root = g_feTexDict.m_textureId;
    CVec2 pivot(0.0f, 0.0f);
    for (int i = 0; i < 3; i++) {
        int cur = m_current;
        int c = CellC(i, cur);
        int b = CellB(i, cur);
        int a = CellA(i, cur);
        int d = CellRest(i, cur);
        CFeSpriteSetup *s = (CFeSpriteSetup *)g_feTexDict.Alloc(root, m_layer + 2);
        m_d[i] = (CFeSprite *)s;
        CVec2 anchor(g_meterPosX[i], g_meterPosY[i]);
        s->SetupMeter(&anchor, &pivot, c, b, a, d);
    }
}
