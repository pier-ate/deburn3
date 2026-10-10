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

// FUNCTION: 0x000d2c40 (NONMATCHING the game's frame is `push ebp; mov ebp,esp` with no `and esp,-8` (its only caller, 0xD3590, is not decompiled so the harness can't give it an aligned caller); the body order also differs: texture is loaded with the root before the first Alloc; tried: CVec2f locals, aligned dummy callers)
// Builds the panel (a textured quad) and the title above it.
void C_vt_003AB5C8::BuildPanel()
{
    int root = g_feTextureId;
    CTexture *texture = g_feSettingsTexture;
    CFeSprite *panel = (CFeSprite *)g_feTexDict.Alloc(root, m_layer);
    CVec2 size(kPanelWidth, kPanelHeight);
    CVec2 pos(kPanelX, kPanelY);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 pivot(0.0f, 0.0f);
    m_panel = panel;
    panel->SetImage(&pos, &pivot, &size, &g_feWhite, texture, &uv0, &uv1, 0);
    CFeSprite *title = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 2);
    m_title = title;
    pivot = CVec2(1.0f, 0.0f);
    title->SetText(&s_titlePos, &g_feTextColour, &g_feTextColour2, 26.0f, 1.5f, 0x21, 3.4028235e38f,
                   &pivot, g_textBank->strings[0x9AB]);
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
        g_feTexDict.Free(m_panel, m_layer);
        m_panel = 0;
    }
    if (m_title) {
        g_feTexDict.Free(m_title, m_layer + 2);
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
    int root = g_feTextureId;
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
