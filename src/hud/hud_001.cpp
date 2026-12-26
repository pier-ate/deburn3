// Crash Breaker widget (provisional; config/tu_split.csv tu 93, 0x4F020-0x4F990, .CRT$XCU seg 87).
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
#include "core/consts/oldnames.h"
#include "hud/crashbreakerwidget.h"
#include "core/conv.h"
#include "core/byval.h"

#include <float.h>

// The file's own constants, in the game's order (row 100 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krBreakerWidth       = 330.0f;
const float krBreakerIconX       = -8.0f;
const float krBreakerRowY        = -10.0f;
const float krBreakerIconSize    = 65.0f;
const float krBreakerCountHeight = 45.0f;
const float krBreakerButtonSize  = 45.0f;
const float krBreakerPivotY      = 0.6f;
const float krBreakerTextScale   = 1.25f;
const float krBreakerGrowTime    = 0.15f;
const float krBreakerPulseTime   = 0.35f;
const float krBreakerPulseHalves = 2.0f;
const float krBreakerPulseSize   = 0.4f;

const float krBreakerPulsePeak = krBreakerPulseTime / krBreakerPulseHalves; // 0x0054F5E4 0.175
const CVec4F kBreakerWhite(1.0f, 1.0f, 1.0f, 1.0f);                     // 0x003FCDE0


// FUNCTION: 0x0004f020  (k1p 8 -> MATCH: `pool + 1` in a local of its own, set next to `pool`. Older: esc583 22 -> 8: g_hudTextures' address escapes (hud_001.standins.cpp), which keeps the m_progress/m_localPlayer stores above its load; left: the game stores m_label before reloading m_root for the second AllocSprite (ours loads m_root first); permuter 600 s no gain. esc539 115 -> 22: the bar's size is a named `CVec2 size(width, 27.0f)` used for the pivot product and the size store (the game's extra 0x10 of locals at +0x28, 27*0.6 folded), and the harness's _stricmp is opaque (hud_001.stricmp.nogl.cpp: the game reloads g_hudTextures after each Find). Left: the game stores m_progress before m_localPlayer and the g_hudTextures load, and reloads m_root after each m_label/m_counter store (ours hoists both); tried esc539: no pool local (worse), m_progress before view/pool (no change), a CTexDict local (no change), a second Init call site with the other widget 0x3FEF88 (no change). Older: pool+1 local, root local per AllocSprite)
bool CB3HUDCrashStyle::Init(int player, int anchor, int flags)
{
    CONV_STACK_THIS();
    CB3HUDComponent::Init(2, player, 4, 0, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    int frontPool = pool + 1;           // named next to pool, not written at each use (8 -> MATCH)
    m_progress = &g_raceState.racerPool[player].progress;
    m_localPlayer = player;
    m_buttonTex = g_hudTextures->Find("B_Button");
    m_iconTex = g_hudTextures->Find("HUD_crash_breaker");
    m_shown = 0;
    m_label = view->AllocSprite(pool, m_root);
    m_counter = view->AllocSprite(frontPool, m_root);
    m_bar = view->AllocSprite(pool, m_root);
    m_icon = view->AllocSprite(frontPool, m_root);

    SetLabel(false);
    SetIcon();
    SetCount();

    float width = m_counter->size.x + m_counter->pos.x + 30.0f;
    CVec2 size(width, krHudPanelGap);
    float texScale = 19.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    CHudSprite *bar = m_bar;
    bar->u = 0.0f;
    bar->v = texScale / width * 27.0f;
    bar->pos = CVec2(-30.0f, krBreakerRowY) - size * CVec2(0.0f, krBreakerPivotY);
    bar->size = size;
    bar->colour = g_hudManager.barColour;
    bar->draw = DrawSplitBar;
    return true;
}

// esc66 (esc44 wrapper): called straight from the aligned bodies of SetCount and Update, CrashBreakersLeft
// 0x17E030's callee BreakerPlayedCount 0x17DEB0 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline int HudBreakersLeft(int slot)
{
    return CrashBreakersLeft(slot, &g_breakerState);
}

// FUNCTION: 0x0004f220
// i2p MATCH (14 -> 0): `grow` read through the by-value Get() in the pulse's offset (core/byval.h; named locals 14, a member accessor 30). History: (h17d 14 unchanged, 20 forms of grow / size / pos (sum helpers by reference, component sums, an offset local): 14 at best. esc506 113 -> 14: the closing counter update keeps the scaled size in a local and writes through m_counter at each use (the game reloads it after the size store; one shared `counter` let VC cross-jump the pulse arm's root->pos store into this tail, 113 -> 22), and the driver escapes g_padTime (the game reloads it after the m_size/m_centre stores, 22 -> 14). Left: one instruction: the game adds m_size.x as a memory operand (`movaps xmm1,xmm0; addss xmm1,[edi+0x50]`), ours loads it early; tried esc506: m_size + grow, member-wise sums in all four operand orders (19-28), m_root re-read in the copy arm (18). Older: g_padTime volatile vs plain, per-branch multiply. esc515: the game's x sum is grow.x + [m_size.x] (memory form) and its y sum m_size.y + grow.y; pos temp first (30), a size local, `*&m_size` (14), an off local (25), m_size + grow, a base copy (33): none moved it. Permuter candidate.)
void CB3HUDCrashStyle::Update(float dt)
{
    CRacer *racer = ProgressRacer(m_progress);
    int slot = racer->progress.slot;
    const CRacerSlotObject *car = g_racerSlots[slot].m_object;
    int count = HudBreakersLeft(slot);

    if (count == 0 && !CarFlag4AC6(car) && CarFlag210(car)) {
        if (m_label) {
            CHudView *view = &m_owner->players[m_player].view;
            view->FreeSprite(m_poolId, m_label);
            view->FreeSprite(m_poolId, m_bar);
            view->FreeSprite(m_poolId + 1, m_counter);
            view->FreeSprite(m_poolId + 1, m_icon);
            m_label = 0;
            m_bar = 0;
            m_counter = 0;
            m_icon = 0;
        }
        return;
    }

    if (m_shown != count) {
        m_time = krBreakerGrowTime;
        if (count > 0) {
            SetCount();
        } else {
            SetLabel(true);
            SetButton();
            CHudSprite *root = m_root;
            m_size = root->size;
            m_centre = root->pos;
            m_time = g_padTime;
        }
        m_shown = count;
    }

    float scale = 1.0f;
    if (m_shown == 0) {
        CHudSprite *root = m_root;
        float t = g_padTime - m_time;
        if (t > krBreakerPulseTime) {
            m_time = g_padTime;
            return;
        }
        float s;
        if (t > krBreakerPulsePeak)
            s = (krBreakerPulsePeak - (t - krBreakerPulsePeak)) * krBreakerPulseSize;
        else
            s = t * krBreakerPulseSize;
        CVec2 grow = m_size * s;
        root->size = grow + m_size;
        root->pos = CVec2(Get(grow.x) * (krBreakerWidth * -0.5f), Get(grow.y) * -0.5f) + m_centre;
        return;
    }
    if (m_time > 0.0f) {
        scale = m_time * 6.6666665f + 1.0f;
        m_time -= dt;
    }
    CVec2 size = m_size * scale;
    m_counter->size = size;
    m_counter->pos = m_centre - size * 0.5f;
}

// FUNCTION: 0x0004f520
// esc337: the Lerp result is the second colour (the game pushes its copy first, like SetCount's colourHi copy)
// and colourLo the first; text id as `bonus ? 0x8A5 : 0x8A4`; pivot declared before pos. esc689: the last
// residue (the colour2 copy's store order, 11) was the harness: g_hudManager / g_textBank were not escaped.
void CB3HUDCrashStyle::SetLabel(bool bonus)
{
    float x = m_icon->size.x + m_icon->pos.x + krHudGap;
    CVec4 colour;
    colour = g_hudManager.colourLo;
    CVec4 colour2 = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
    CVec2 pivot(0.0f, krBreakerPivotY);
    CVec2 pos(x, krBreakerRowY);
    m_label->SetText(&pos, &pivot, &colour, &colour2, 27.0f, krBreakerTextScale, g_textBank->strings[bonus ? 0x8A5 : 0x8A4], 1, FLT_MAX);
}

// esc682 (esc568 wrapper): SetCount holds CVec4 locals; its direct IntToWStr call took the hub's dst=EAX away in
// the whole-program link (single-object culprit scan, build/agent_esc682/scan1.py).
static __forceinline void CrashCountDigits(wchar_t *text, int count)
{
    IntToWStr(text, count, 1, 0);
}

// FUNCTION: 0x0004f630
void CB3HUDCrashStyle::SetCount()
{
    CONV_STACK_THIS();
    float x = m_label->size.x + m_label->pos.x + 5.0f;
    int slot = ProgressRacer(m_progress)->progress.slot;
    int count = HudBreakersLeft(slot);
    wchar_t *text = m_text;
    if (count < 0) {
        count = -count;
        *text++ = g_minusSign;
    }
    CrashCountDigits(text, count);

    CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
    CVec4 colour2;
    colour2 = g_hudManager.colourHi;
    CVec2 pivot(0.0f, krBreakerPivotY);
    CVec2 pos(x, krBreakerRowY);
    ((CFeSprite *)m_counter)->SetText(&pos, &pivot, &colour, &colour2, krBreakerCountHeight, krBreakerTextScale, m_text, 0x21, FLT_MAX);
    CHudSprite *counter = m_counter;
    m_size = counter->size;
    CVec2 half = m_size * 0.5f;
    m_centre = half + counter->pos;
}


// FUNCTION: 0x0004f7f0
void CB3HUDCrashStyle::SetIcon()
{
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 size(krBreakerIconSize, krBreakerIconSize);
    CVec2 pivot(0.0f, krBreakerPivotY);
    CVec2 pos(krBreakerIconX, krBreakerRowY);
    m_icon->SetImage(&pos, &pivot, &size, &kBreakerWhite, m_iconTex, &uv0, &uv1, 0);
}

// FUNCTION: 0x0004f880
void CB3HUDCrashStyle::SetButton()
{
    {
        CVec2 uv1(1.0f, 1.0f);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 size(krBreakerButtonSize, krBreakerButtonSize);
        CVec2 pivot(0.0f, krBreakerPivotY);
        CVec2 pos(m_label->size.x + m_label->pos.x + 5.0f, krBreakerRowY);
        ((CFeSprite *)m_counter)->SetImage(&pos, &pivot, &size, &kBreakerWhite, m_buttonTex, &uv0, &uv1, 0);
    }
    m_size = m_counter->size;
    CVec2 half = m_size * 0.5f;
    m_centre = half + m_counter->pos;
}
