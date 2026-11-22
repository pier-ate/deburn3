// Online stats record keys (config/tu_split.csv tu 277, 0xB4770-0xB4930): the stats screen's
// start function. Placeholder names.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "gamemodes/modec.h"
#include "net/fesprites.h"
#include "core/textbank.h"

static CVec2 s_textAnchor = CVec2(0.0f, 168.0f);        // 0x4060F0
static CVec2 s_textPivot  = CVec2(0.5f, 0.5f);          // 0x4060F8
static CVec2 s_panelAnchor = CVec2(64.0f, 112.0f);      // 0x406100
static CVec2 s_panelSize  = CVec2(513.0f, 113.0f);      // 0x406108
CFeHelpText g_feHelp;                                   // 0x0046889C (one help line)
extern CVec2 g_fe_4A3140;                               // 0x004A3140 (pivot (0, 0))

// esc188: the textScale CVec2 temporary sits in an inlined helper: in the function's own body the 8-aligned
// object re-homes SetHelp's help=EBX onto the stack (esc57/esc73), which costs the game's split EBX zero web.
static __forceinline void FeSetInverseTextScale(CFeSpriteDef *sprite)
{
    *(CVec2 *)&sprite->textScale = CVec2(2.0f / sprite->size.x, 2.0f / sprite->size.y);
}

// FUNCTION: 0x000b4770 (NONMATCHING w56c 45 -> 36: the driver now has a plain `HarnessPanelAligned` caller of SetupPanelEx (another game caller writes a CVec2 in its own body, so the game's SetupPanelEx takes `this` on the stack: the missing `push eax` before the call, as C_vt_003ABE54.help.cpp / C_vt_003ABE7C.enter.cpp); left as below (caption in ESI + EDI copy and texture spilled to [ebp-0xC]: caption re-read through the stored field 44, worse); esc351 70 -> 45: the driver's SetupFontText stand-in took text in EBX (game: stack +0x10), fixed with CONV_STACK(text); left: the game keeps caption in EDI across SetupFontText (`mov edi,esi` before the call) and spills texture to [ebp-0xC] (frame 0x10, ours 8; ours texture=EDI, caption=ESI) and the epilogue store order; esc188 76 -> 70: the CVec2 temporary moved into the __forceinline FeSetInverseTextScale above, so SetHelp gets help=EBX and the head's split EBX zero web is the game's; left: text/texture spilled to [ebp-4]/[ebp-0xC] in the game (frame 0x10, ours 8, ours EBX/EDI); a 4-aligned CFeTextScale temporary lost the EBP frame (133), +CONV_ALIGN_NEED the same. esc143 118 -> 76: the textScale store is a CVec2 temporary (the game's [ebp-8]/[ebp-4] float-to-int copies; frame now 8 of the game's 0x10), the help text read into a local before the pos store (esc141), SS_CA090_HELPEBX stand-in; left: SetHelp still takes help on the stack in this harness (game: EBX direct, so the game re-zeroes EBX after the call and per entry arm), the texture id spilled to [ebp-0xC] in the game (ours EDI); tried: HarnessEntry without ALIGN_PROVIDER 98, no SS_R7B 76, a second plain SetHelp caller 76; hk4_20: help text stored first 75, no texture local 71, both 90; textScale constant corrected to 2.0f (game 0xb4770 reads 0x3b1688 = 2.0), score unchanged since the masked literal; the caption/panel Alloc parent is g_feRootNode = g_feTexDict.m_textureId (same address 0x557A34))
// Makes the stats screen current: the title, one help line and the caption text sprite over a panel.
bool __stdcall FeStatsScreenStart(void *screen)
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x4DB]);
    const unsigned short *help = g_textBank->strings[0x4DC];
    g_feHelp.list.pos = 0;
    g_feHelp.text = help;
    g_feHelp.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_feHelp, 80.0f, &g_feHelp.list, 1);
    const unsigned short *text = g_textBank->strings[0x4DB];
    int texture = g_feTexDict.m_textureId;
    g_widgetMgr.m_w4A30.m_active = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    CFeSpriteDef *caption = g_feTexDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer + 1);
    g_widgetMgr.m_w4A30.Raw<void *>(0x30) = caption;
    caption->SetupFontText(g_font, &s_textAnchor, &s_textPivot, &g_feFade.colour, text,
                           g_2dTextDrawB[1], 32.0f);
    FeSetInverseTextScale(caption);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
    panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A3140, &s_panelSize, 0x1B, 0);
    *((bool *)&g_menuFlow + 0x6B1) = false;
    *(int *)((char *)screen + 0xCC) = 0;
    return true;
}
