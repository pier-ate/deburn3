// CB3HUDCrashStyle: "CRASHBREAKER in <n>", how many more cars have to crash before the player gets the crashbreaker; at 0
// "CRASHBREAKER" with the B button, and the whole widget pulses.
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
#include "hud/crashbreakerwidget.h"
#include "vehicle/vehiclesim.h"
#include "core/conv.h"
#include "core/byval.h"

#include <float.h>

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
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


// FUNCTION: 0x0004f020
// Makes the four sprites: label, count, icon and the bar behind them.
bool CB3HUDCrashStyle::Init(int player, int anchor, int flags)
{
    CONV_STACK_THIS();
    CB3HUDComponent::Init(2, player, 4, 0, anchor, flags);
    if (m_owner->layoutMode == 2)           // split screen
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    int frontPool = pool + 1;           // must stay a local, next to pool
    m_progress = &g_raceState.racerPool[player].progress;
    m_localPlayer = player;
    m_buttonTex = g_hudTextures->Find("B_Button");
    m_iconTex = g_hudTextures->Find("HUD_crash_breaker");
    m_shown = 0;
    m_label = view->AllocSprite(pool, m_root);
    m_counter = view->AllocSprite(frontPool, m_root);
    m_bar = view->AllocSprite(pool, m_root);
    m_icon = view->AllocSprite(frontPool, m_root);

    SetLabel(false);                    // beside the icon, whose place is only set by the next line: surely a slip of the game
    SetIcon();
    SetCount();

    float width = m_counter->size.x + m_counter->pos.x + 30.0f;
    CVec2 size(width, krHudPanelGap);
    // A right end in its own shape and none at the left, where the bar touches the edge of the screen (DrawSplitBar).
    float texScale = 19.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    CHudSprite *bar = m_bar;
    bar->u = 0.0f;
    bar->v = texScale / width * 27.0f;
    bar->pos = CVec2(-30.0f, krBreakerRowY) - size * CVec2(0.0f, krBreakerPivotY);
    bar->size = size;
    bar->colour = g_hudManager.barColour;
    bar->draw = DrawSplitBar;
    return true;
}

// Must stay a wrapper: direct calls from SetCount and Update change how CarsCrashedBy 0x17DEB0 (called by
// CrashBreakerVehiclesRemaining 0x17E030) takes its arguments.
static __forceinline int HudBreakersLeft(int slot)
{
    return CrashBreakerVehiclesRemaining(slot, &g_breakerState);
}

// FUNCTION: 0x0004f220
// Shows how many cars the crashbreaker still needs; a new number starts large and shrinks. At 0 the widget shows the button
// and pulses. Once the player has set the crashbreaker off, the sprites are freed.
// Must stay: `grow` read through Get(), and m_counter read again at each use.
void CB3HUDCrashStyle::Update(float dt)
{
    CRacer *racer = m_progress->racer;
    int slot = racer->progress.slot;
    const CVehicle *car = (const CVehicle *)g_racerSlots[slot].m_object;
    int count = HudBreakersLeft(slot);

    if (count == 0 && !car->m_crashbreakerReady && car->m_crashed) {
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
        // The whole widget swells and shrinks again about the middle of its width, once in krBreakerPulseTime. m_time is
        // the time at which the pulse began (else it is the time left for a new number to shrink).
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
        scale = m_time * 6.6666665f + 1.0f;     // from twice its size; 6.67 = 1 / krBreakerGrowTime
        m_time -= dt;
    }
    CVec2 size = m_size * scale;
    m_counter->size = size;
    m_counter->pos = m_centre - size * 0.5f;
}

// FUNCTION: 0x0004f520
// Writes the label to the right of the icon: "CRASHBREAKER IN", or CRASHBREAKER once it is ready.
void CB3HUDCrashStyle::SetLabel(bool ready)
{
    float x = m_icon->size.x + m_icon->pos.x + krHudGap;
    CVec4 colour;
    colour = g_hudManager.colourLo;
    CVec4 colour2 = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
    CVec2 pivot(0.0f, krBreakerPivotY);
    CVec2 pos(x, krBreakerRowY);
    m_label->SetText(&pos, &pivot, &colour, &colour2, 27.0f, krBreakerTextScale, g_textBank->strings[ready ? TEXT_CRASHBREAKER : TEXT_CRASHBREAKER_IN], FETEXT_OUTLINE, FLT_MAX);
}

// Must stay a wrapper: a direct call from SetCount changes how IntToWStr takes its arguments.
static __forceinline void CrashCountDigits(wchar_t *text, int count)
{
    IntToWStr(text, count, 1, 0);
}

// FUNCTION: 0x0004f630
// Writes the number of cars to the right of the label, and keeps its size and centre for Update.
void CB3HUDCrashStyle::SetCount()
{
    CONV_STACK_THIS();
    float x = m_label->size.x + m_label->pos.x + 5.0f;
    int slot = m_progress->racer->progress.slot;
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
    ((CFeSprite *)m_counter)->SetText(&pos, &pivot, &colour, &colour2, krBreakerCountHeight, krBreakerTextScale, m_text, FETEXT_OUTLINE | FETEXT_NARROW, FLT_MAX);
    CHudSprite *counter = m_counter;
    m_size = counter->size;
    CVec2 half = m_size * 0.5f;
    m_centre = half + counter->pos;
}

// FUNCTION: 0x0004f7f0
// Shows the crashbreaker's picture at the left end.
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
// Turns the number's sprite into a picture of the B button, which sets the crashbreaker off.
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
