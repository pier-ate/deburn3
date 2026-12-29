// CB3HUDTakedowns: the number of takedowns in the race, and with m_showNext the number the next medal needs.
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
#include "hud/takedownswidget.h"

#include <float.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"               // WStrCopy 0x1B2DF0
#include "core/conv.h"
#include "core/rdataconst.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText 0x1C1B20
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
#include "core/vec4init.h"
const float krTakedownCountGap       = 8.0f;
const float krTakedownNextRowGap     = 20.0f;
const float krTakedownNextInset      = 10.0f;
const float krTakedownBarWidth       = 188.0f;
const float krTakedownNarrowBarWidth = 64.0f;
extern const int g_awardNames[3] = { TEXT_BRONZE, TEXT_SILVER, TEXT_GOLD };

const float krTakedownCountHeight = krHudIconHeight;                    // 0x0054FD08 56
const CVec4F kBronzeColour(0.85f, 0.52f, 0.27f, 1.0f);                  // 0x003FF7D0
const CVec4F kSilverColour(0.6f, 0.6f, 0.6f, 1.0f);                     // 0x003FF7E0
const CVec4F kGoldColour(1.0f, 0.8f, 0.14f, 1.0f);                      // 0x003FF7F0
const CVec4F kMedalTints[3] = { kBronzeColour, kSilverColour, kGoldColour }; // 0x0054FD10 0.85 0.52 0.27 1 0.6 0.6 0.6 1 1 0.8 0.14 1

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants116(float r) { return r * krTakedownNextRowGap + r * krTakedownNextInset + r * krHudShade; }


// FUNCTION: 0x00059d20
// Makes the sprites: label, count, the bar behind them and, with m_showNext (which is never set), the line of the next medal.
// The two blocks below must stay blocks.
bool CB3HUDTakedowns::Init(int player, int anchor, int flags, bool alt)
{
    CB3HUDComponent::Init(2, player, 5, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    int frontPool = pool + 1;           // must stay a local, next to pool
    m_pulse = 0.0f;
    m_progress = &g_raceState.racerPool[player].progress;
    m_showNext = false;
    m_alt = alt;
    m_shownThresholds = 0;
    m_label = view->AllocSprite(pool, m_root);
    m_count = view->AllocSprite(pool, m_root);
    if (m_showNext) {
        m_next = view->AllocSprite(frontPool, m_root);
        m_nextCount = view->AllocSprite(frontPool, m_root);
    } else {
        m_next = 0;
        m_nextCount = 0;
    }
    m_bar = view->AllocSprite(pool, m_root);

    float width;
    int text;
    if (g_graphicsManager.m_splitSideBySide) {
        width = krTakedownNarrowBarWidth;
        text = TEXT_HUD_TD;
    } else {
        width = krTakedownBarWidth;
        text = TEXT_HUD_TAKEDOWNS;
    }
    {
        CHudSprite *bar = m_bar;
        CVec2 size(width, krHudPanelGap);
        float texScale = 19.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
        float *uv = &bar->u;
        uv[0] = 0.0f;
        uv[1] = texScale / size.x * size.y;
        bar->pos = CVec2(-30.0f, 14.0f) - size * CVec2(0.0f, 0.5f);
        bar->size = size;
        bar->colour = g_hudManager.white;
        bar->draw = DrawSplitBar;
    }
    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(0.0f, krHudTextTop - 22.0f);
        m_label->SetText(&pos, &pivot, &g_hudManager.lightBlue, &g_hudManager.lightBlue, krOverscanMarginY, 1.0f, g_textBank->strings[text], 9, FLT_MAX);
    }
    Refresh();
    return true;
}

// Writes the numbers anew when they have changed, and in every frame while the line of the next medal still pulses. In the game both arms
// of the test of m_alt read the same count.
// FUNCTION: 0x00059f80
void CB3HUDTakedowns::Update(float dt)
{
    int awards = m_alt ? m_progress->takedowns : m_progress->takedowns;
    CRaceProgress *progress = m_progress;
    if (m_showNext && m_shownLevel != progress->takedownMedal) {
        if (progress->time > 0.0f)
            m_pulse = kTenth;
        Refresh();
        return;
    }
    if (m_pulse > 0.0f) {
        m_pulse -= dt;
        Refresh();
        return;
    }
    if (m_shownAwards != awards || m_shownThresholds != progress->takedownTargets)
        Refresh();
}

// FUNCTION: 0x0005a010
// Writes the count, and with m_showNext the line "<medal> AWARDED AT <number>" for the next medal. The order of the statements
// must stay.

void CB3HUDTakedowns::Refresh()
{
    CONV_STACK_THIS();
    int awards = m_alt ? m_progress->takedowns : m_progress->takedowns;
    m_shownAwards = awards;
    FormatInt(m_countText, awards);
    m_shownThresholds = m_progress->takedownTargets;
    float lx = m_label->pos.x;
    float lw = m_label->size.x;
    {
        CVec4 colour = Lerp(g_hudManager.yellow, g_hudManager.orange, 0.75f);
        CVec2 pivot(0.0f, g_graphicsManager.m_font->baseline);
        CVec2 pos(lw + lx + krTakedownCountGap, krHudPanelHeight);
        m_count->SetText(&pos, &pivot, &g_hudManager.yellow, &colour, krTakedownCountHeight, krHudScaleA, m_countText, 1, FLT_MAX);
    }
    if (!m_showNext)
        return;

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId + 1;
    int level = m_progress->takedownMedal;      // MEDAL_, as `next`: 0 to 2 bronze to gold, 4 none
    int next;
    if (level == 4)
        next = 0;
    else if (level == 2)
        next = 4;
    else
        next = level + 1;
    m_shownLevel = level;
    if (next == 4 || !m_shownThresholds) {
        ((CHudPoolRec *)view->pools)[pool].flags |= 1;
        return;
    }

    const wchar_t *name = g_textBank->strings[g_awardNames[next]];
    int threshold = m_progress->takedownTargets[next];
    float height = m_pulse * kTen;                      // 30 falling to 20 pixels in 0.1 s; must stay two statements, or the compiler joins the two factors
    height = height * kTen + kTwenty;
    char at[13] = " AWARDED AT ";
    wchar_t wideAt[16];
    Utf8ToUnicode(at, wideAt, 15);
    wchar_t *end = (wchar_t *)WStrCopy((UTF16 *)m_nextText, (const UTF16 *)wideAt);
    FormatInt(end, threshold);

    float y = m_label->size.y + m_label->pos.y + 2.0f;
    CHudSprite *spr = m_next;
    // 0x1C1B20: the 2D library's SetupFontText (CHudSprite is the same sprite as CFeSpriteDef).
    {
        CVec2 zero(0.0f, 0.0f);
        CVec2 pos(0.0f, y);
        ((CFeSpriteDef *)spr)->SetupFontText(height, (CFont *)g_graphicsManager.m_font, &pos, &zero, &g_hudManager.textColour, (const unsigned short *)name, (PFN_FeSpriteDraw)g_hudFontTextDraw);
    }
    CVec2 *textScale = &spr->textScale;
    *textScale = CVec2(2.0f / spr->size.x, 2.0f / spr->size.y);
    CHudSprite *label = m_next;
    float nx = (float)(int)(label->size.x + label->pos.x);
    spr = m_nextCount;
    {
        CVec2 zero(0.0f, 0.0f);
        CVec2 pos(nx, y);
        ((CFeSpriteDef *)spr)->SetupFontText(height, (CFont *)g_graphicsManager.m_font, &pos, &zero, &g_hudManager.textColour, (const unsigned short *)m_nextText, (PFN_FeSpriteDraw)g_hudFontTextDraw);
    }
    spr->textScale = CVec2(2.0f / spr->size.x, 2.0f / spr->size.y);
    ((CHudPoolRec *)view->pools)[pool].flags &= ~1;
}
