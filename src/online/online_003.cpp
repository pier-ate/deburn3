// Online stats record keys (config/tu_split.csv tu 277, 0xB4770-0xB4930): the stats screen's
// start function. Placeholder names.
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
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 275 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krStatsTextHeight = 32.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants275(float r) { return r * krPopupHeight + r * krPopupWidth; }

static CVec2 s_textAnchor = CVec2(krMenuTotalWidth * 0.5f, 168.0f);     // 0x4060F0 (x: initialiser 0x29F860)
static CVec2 s_textPivot  = CVec2(0.5f, 0.5f);          // 0x4060F8
static CVec2 s_panelAnchor = CVec2(64.0f, 112.0f);      // 0x406100
static CVec2 s_panelSize  = CVec2(513.0f, 113.0f);      // 0x406108
CFeHelpText g_feHelp;                                   // 0x0046889C (one help line)
extern CVec2 g_fe_4A3140;                               // 0x004A3140 (pivot (0, 0))

// CFeSpriteDef::SetupStyledTextB (0x1C4EE0) as the game expands it here: the text, then textScale = scale / size.
static __forceinline void SetupStyledTextInline(CFeSpriteDef *sprite, float height, int style, const unsigned short *text,
                                                const CVec2 &scale, const CVec2 *anchor, const CVec2 *pivot,
                                                const CVec4 *colour, CFont *font)
{
    sprite->SetupFontText(height, font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale.x / sprite->size.x, scale.y / sprite->size.y);
    sprite->textScale = *(CFeTextScale *)&ts;
}

// The caption arm (mode and a10 false) of C_vt_003AB550::BuildText and ShowTextPanel (frontend/textpanel.h): a line of
// text over a panel sprite. The two levels each read the texture id: that puts it in a stack slot, as in the game.
static __forceinline void BuildCaption(C_vt_003AB550 *w, const CVec2 *textPos, const CVec2 *textPivot,
                                       const unsigned short *text, float height)
{
    w->m_active = true;
    w->m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    w->Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, w->m_layer + 1);
    SetupStyledTextInline(w->Raw<CFeSpriteDef *>(0x30), height, 1, text, CVec2(2.0f, 2.0f), textPos, textPivot,
                          &g_feFade.colour, g_graphicsManager.m_font);
    w->Raw<void *>(0x34) = 0;
}

static __forceinline void ShowCaptionPanel(C_vt_003AB550 *w, int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                           const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                           const unsigned short *text, float height)
{
    int root = g_feFade.m_texDict.m_textureId;
    BuildCaption(w, textPos, textPivot, text, height);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, w->m_layer);
    w->Raw<CFeSpriteSetup *>(0x34) = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
}

// FUNCTION: 0x000b4770
// (i9s 36 -> MATCH, also in the whole-program link: the text and its panel are the caption arm of the inline ShowTextPanel,
// text sprite re-read from its member for the scale; the last 8 were the driver's Alloc stand-in, now the real body)
// Makes the stats screen current: the title, one help line and the caption text sprite over a panel.
bool __stdcall FeStatsScreenStart(void *screen)
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x4DB]);
    const unsigned short *help = g_textBank->strings[0x4DC];
    g_feHelp.list.pos = 0;
    g_feHelp.text = help;
    g_feHelp.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_feHelp, krPopupTop, &g_feHelp.list, 1);
    ShowCaptionPanel(&g_widgetMgr.m_w4A30, 3, &s_textAnchor, &s_textPivot, &s_panelAnchor, &g_fe_4A3140, &s_panelSize,
                     g_textBank->strings[0x4DB], krStatsTextHeight);
    *((bool *)&g_menuFlow + 0x6B1) = false;
    *(int *)((char *)screen + 0xCC) = 0;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_fe_4A3140;                                       // 0x004A3140
// ==== end of data ====
