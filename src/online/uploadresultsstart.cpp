// The start of the screen that sends the results to the rankings (CB3OnlineUploadResultsPage, uploadresults.cpp).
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
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/helpbar.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"
#include "gamemodes/onlinemodeglobals.h"
#include "frontend/barsprites.h"
#include "core/textbank.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krMessageTextHeight = 32.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants275(float r) { return r * krPopupHeight + r * krPopupWidth; }

static CVec2 s_textAnchor = CVec2(krMenuTotalWidth * 0.5f, 168.0f);     // 0x4060F0 (x: initialiser 0x29F860)
static CVec2 s_textPivot  = CVec2(0.5f, 0.5f);          // 0x4060F8
static CVec2 s_panelAnchor = CVec2(64.0f, 112.0f);      // 0x406100
static CVec2 s_panelSize  = CVec2(513.0f, 113.0f);      // 0x406108
CFeHelpText g_feHelp;                                   // 0x0046889C (one help line)
extern CVec2 g_uploadResultsPanelPivot;                               // 0x004A3140 (pivot (0, 0))

// CFeSpriteDef::SetupStyledTextB (0x1C4EE0) as the game expands it here: the text, then textScale = scale / size.
static __forceinline void SetupStyledTextInline(CFeSpriteDef *sprite, float height, int style, const unsigned short *text,
                                                const CVec2 &scale, const CVec2 *anchor, const CVec2 *pivot,
                                                const CVec4 *colour, CFont *font)
{
    sprite->SetupFontText(height, font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale.x / sprite->size.x, scale.y / sprite->size.y);
    sprite->textScale = *(CFeTextScale *)&ts;
}

// The caption arm (both of its switches off) of CB3TextComponent::BuildText and ShowTextPanel (frontend/textpanel.h):
// a line of text over a panel sprite. Each of the two functions must read the texture id itself.
static __forceinline void BuildCaption(CB3TextComponent *w, const CVec2 *textPos, const CVec2 *textPivot,
                                       const unsigned short *text, float height)
{
    w->m_active = true;
    w->m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    w->m_text = g_frontEndShared.m_spritePool.Alloc(root, w->m_layer + 1);
    SetupStyledTextInline(w->m_text, height, 1, text, CVec2(2.0f, 2.0f), textPos, textPivot,
                          &g_frontEndShared.colour, g_graphicsManager.m_font);
    w->m_panel = 0;
}

static __forceinline void ShowCaptionPanel(CB3TextComponent *w, int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                           const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                           const unsigned short *text, float height)
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    BuildCaption(w, textPos, textPivot, text, height);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, w->m_layer);
    w->m_panel = (CFeSpriteDef *)panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
}

// FUNCTION: 0x000b4770
// Makes the screen current: the title "update rankings", one help line and the same text over a panel. It first waits for the
// request that is under way.
bool __stdcall FeUploadResultsStart(void *screen)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_UPDATE_RANKINGS]);
    const unsigned short *help = g_textBank->strings[TEXT_UPDATING_YOUR_RANKINGS];
    g_feHelp.list.pos = 0;
    g_feHelp.text = help;
    g_feHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_feHelp, krPopupTop, &g_feHelp.list, 1);
    ShowCaptionPanel(&g_widgetMgr.m_text, 3, &s_textAnchor, &s_textPivot, &s_panelAnchor, &g_uploadResultsPanelPivot, &s_panelSize,
                     g_textBank->strings[TEXT_UPDATE_RANKINGS], krMessageTextHeight);
    g_menuFlow.m_onlineLoginToLobby.m_uploadResults = false;
    ((CB3OnlineUploadResultsPage *)screen)->State() = CB3OnlineUploadResultsPage::STATE_LOBBY_BUSY;
    return true;
}

// ==== data this file owns (values and order from the XBE) ====
CVec2 g_uploadResultsPanelPivot(0.0f, 0.0f);                           // 0x004A3140
// ==== end of data ====
