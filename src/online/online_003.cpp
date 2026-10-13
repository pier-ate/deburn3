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

// FUNCTION: 0x000b4770 (NONMATCHING compared after the driver was fixed (render/eatrax.h include, g_menuFlow as alternatename storage, DrawFePanelEx/g_feWhite stand-ins): the game builds an EBP frame with 0x10 bytes of locals (aligned temporaries for the CVec2 panel/text set-up) that this build keeps in registers; body order otherwise similar)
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
    g_feHelp.text = g_textBank->strings[0x4DC];
    g_feHelp.list.pos = 0;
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
    caption->textScale.x = 1.0f / caption->size.x;
    caption->textScale.y = 1.0f / caption->size.y;
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
    panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A3140, &s_panelSize, 0x1B, 0);
    *((bool *)&g_menuFlow + 0x6B1) = false;
    *(int *)((char *)screen + 0xCC) = 0;
    return true;
}
