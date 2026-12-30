// The HUD's time widget of a Burning Lap: the running lap time, and in a bar above it the next medal's time or the best time.
// At the end the HUD manager's one-time set-up.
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
#include <stdio.h>
#include "cg1/unicode.h"
#include "hud/timewidget.h"
#include "cg1/twod.h"
#include <float.h>
#include "audio/sfxplayer.h"
#include "game/racers.h"
#include "game/savegame.h"
#include "profile/records.h"
#include "assets/events.h"
#include "core/maths.h"
#include "core/textbank.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename or move them alone.
const float krTimeBarWidth    = 200.0f;
const float krTimeRowGap      = 4.0f;
const float krTimeTextInset   = 112.0f;
const float krTimeTextScale   = 1.25f;
const float krTimeMedalSize   = 40.0f;
const int kTimeIcons[3] = { 6, 5, 4 };
const float krTimeHoldSeconds = 5.0f;

const float krTimeWidgetLetterHeight = krOverscanMarginY - 2.0f;        // 0x0054F8D0 25
const float krFirstTimeY = krSafeMarginHeight + krTimeRowGap * 4.0f;    // 0x0054F8CC 43
const float krTimeRowTop = krFirstTimeY + 15.0f;                        // 0x0054F8B4 58
const float krTimePanelBottom = krFirstTimeY + 47.0f;                   // 0x0054F8A8 90

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Where the code below has the same values, it must keep them as numbers.
inline float UnplacedConstants108(float r) { return r * krTimeBarWidth + r * krHudPanelGap; }

void HudResetSigns();                   // 0x0004DA90 (hudcomponent.cpp)

#define NO_TIME 3.40282347e+38f

void __stdcall UpdateRaceTimeView(CTimeWidget *w);      // 0x521F0 (below)

void __stdcall ShowRaceTime(CTimeWidget *w, float time);

// FUNCTION: 0x00051c70 ?Init@CTimeWidget@@QAE_NHHH_N0@Z
// Must stay: k19 as a local (as a number it is folded away), the icon loop as do / while (a for loop is unrolled), and tmp2,
// a copy that makes the compiler work out raw / 60 twice, as in the game.
// Creates the race-time widget: the time text and its bar, and with hasTarget a second bar above, for the medal's time or the best.
bool CTimeWidget::Init(int player, int anchor, int flags, bool hasTarget, bool inSeries)
{
    CB3HUDComponent::Init(2, player, 5, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    int pool2 = pool + 1;
    float k19 = 19.0f;                  // the width of a bar's right end in the texture (DrawSplitBar)
    m_racer = &g_raceState.racerPool[player].progress;
    m_hasTarget = hasTarget;
    m_inSeries = inSeries;
    m_barY = 14.0f;
    m_timeText = view->AllocSprite(pool, m_root);
    m_timeBar = view->AllocSprite(pool, m_root);
    if (m_hasTarget) {
        m_label = view->AllocSprite(pool2, m_root);
        m_targetText = view->AllocSprite(pool2, m_root);
        CHudSprite *bar = view->AllocSprite(pool2, m_root);
        m_targetBar = bar;
        CVec2 size(200.0f, 27.0f);
        CVec2 pos(-krPromptMargin, m_barY);
        CVec2 pivot(0.0f, 0.5f);
        float *uv = &bar->u;
        uv[0] = 0.0f;
        uv[1] = k19 / ((g_hudGridBottom - g_hudGridTop) * 32.0f) * (27.0f / 200.0f);
        bar->Place(pos, pivot, size, g_hudManager.white, DrawSplitBar);
        m_barY += 31.0f;
    } else {
        m_label = 0;
        m_targetText = 0;
        m_targetBar = 0;
    }
    int i = 0;
    do {
        m_icons[i] = CB3HUDComponent::IconTextures()[kTimeIcons[i]];
    } while (++i < 3);

    CHudSprite *bar2 = m_timeBar;
    CVec2 size2(200.0f, 27.0f);
    CVec2 pos2(-30.0f, m_barY);
    CVec2 pivot2(0.0f, 0.5f);
    float *uv2 = &bar2->u;
    uv2[0] = 0.0f;
    uv2[1] = k19 / ((g_hudGridBottom - g_hudGridTop) * 32.0f) * (27.0f / 200.0f);
    bar2->Place(pos2, pivot2, size2, g_hudManager.white, DrawSplitBar);

    float raw = m_racer->lapTime;           // cut to hundredths, as in Update
    float t;
    if (raw == NO_TIME || raw == 0.0f) {
        t = raw;
    } else {
        float tmp2 = raw;
        float rest = raw - ((int)(raw * (1.0f / 60.0f)) * 60.0f);
        int   secs = (int)rest;
        int   cs = (int)((rest - (float)secs) * kHundred) % 100;
        t = (float)cs * 0.01f + ((float)((int)(tmp2 * (1.0f / 60.0f))) * 60.0f + (float)secs);
    }
    ShowRaceTime(this, t);
    return true;
}
void __stdcall ShowRaceTime(CTimeWidget *w, float time);

// FUNCTION: 0x00051fe0 ?Update@CTimeWidget@@UAEXM@Z
// Shows the racer's lap time, cut to hundredths, when it has changed. After a new lap has begun the time of the last one stays
// for krTimeHoldSeconds.
void CTimeWidget::Update(float dt)
{
    CRaceProgress *r = m_racer;
    float raw = r->lapTime;
    float t;
    if (raw == NO_TIME || raw == 0.0f) {
        t = raw;
    } else {
        float tmp2 = raw;
        float rest = raw - ((int)(raw * (1.0f / 60.0f)) * 60.0f);
        int   secs = (int)rest;
        int   cs = (int)((rest - (float)secs) * kHundred) % 100;
        t = (float)cs * 0.01f + ((float)((int)(tmp2 * (1.0f / 60.0f))) * 60.0f + (float)secs);
    }
    if (t < krTimeHoldSeconds && m_shown > t)
        t = m_shown;
    if (m_shown != t || (m_hasTarget && m_shownTargets != r->lapTimeTargets))
        ShowRaceTime(this, t);
}

// FUNCTION: 0x000520d0 ?ShowRaceTime@@YGXPAVCTimeWidget@@M@Z
// Shows a time: formats it into the widget's text at +0x40, lays that text out in the first sprite beside the bar and, with
// a second bar, refreshes that one.
void __stdcall ShowRaceTime(CTimeWidget *w, float time)
{
    w->m_shown = time;
    FormatRaceTime(time, (UTF16 *)w->m_text);
    CHudSprite *bar = w->m_timeBar;
    float bx = bar->pos.x, bw = bar->size.x, by = bar->pos.y;
    CVec4 colour = Lerp(g_hudManager.yellow, g_hudManager.orange, 0.25f);
    {
        CVec2 pivot(0.0f, 0.5f);
        {
            CVec2 pos(bw + bx - krTimeTextInset, krHudTextTop + by - krBottomMargin);
            w->m_timeText->SetText(&pos, &pivot, &colour, &g_hudManager.orange, 30.0f, krTimeTextScale, (const wchar_t *)w->m_text,
                                   FETEXT_OUTLINE | FETEXT_NARROW | FETEXT_KEEP_OFFSET, FLT_MAX);
        }
    }
    if (w->m_hasTarget)
        UpdateRaceTimeView(w);
}

// The two sounds. Must stay wrappers: direct calls from UpdateRaceTimeView change how FindSound 0x1C9E50 takes its argument.
static __forceinline void RaceTimeMarkTick(float left)
{
    g_sfx.PlayCountdownTick5(left);
}
static __forceinline void RaceTimeMarkCue()
{
    g_sfx.Play(g_sfx.m_gameBank, SOUND_BAD, 1.0f, 1.0f, false, 0.0f);
}
void __stdcall FormatRaceTime(float time, UTF16 *dst);

// FUNCTION: 0x000521f0
// Refreshes the upper bar. While the shown time can still reach one of the three medal times, it shows that time with the
// medal and plays the sounds as the time comes near and passes it; otherwise the best time with its label.
// Must stay: the blocks around the locals (they share stack slots), the target copied as an int, and the lap time put
// together in four steps.
void __stdcall UpdateRaceTimeView(CTimeWidget *w)
{
    CRaceProgress *r = w->m_racer;
    w->m_shownTargets = r->lapTimeTargets;    // Update compares the pointers
    int state = MEDAL_GOLD;                   // the medal that the time still reaches, a target's index
    if (r->lapTimeTargets && w->m_shown != NO_TIME) {
        state = r->lapTimeMedal;
        int i = 3;
        while (i--) {
            if (r->lapTimeTargets[i] >= w->m_shown && (i > state || state == MEDAL_NONE)) {
                *(int *)&w->m_target = ((const int *)r->lapTimeTargets)[i];
                state = i;
                RaceTimeMarkTick(r->lapTimeTargets[i] - w->m_shown);
                break;
            }
        }
        int *busy = &g_sfx.m_timeMark;
        if (state < *busy || (state == MEDAL_NONE && *busy == MEDAL_BRONZE)) {
            *busy = state;
            RaceTimeMarkCue();
        }
        if (state == MEDAL_NONE)
            state = MEDAL_BRONZE;
    }
    r = w->m_racer;
    bool showText;
    float time;
    // What the bar shows: the target, or once gold is won, and where there are no medals, the best time (this race's or the
    // track's record).
    if (r->lapTimeTargets && state != MEDAL_NONE && r->lapTimeMedal != MEDAL_GOLD) {
        time = w->m_target;
        showText = false;
    } else {
        float best = NO_TIME;
        // The track's CgsID, read as one 64-bit value.
        const STrackRecords *rec = &((const SRecords *)&g_progress)->tracks[FindTrackIndex(*(CgsID *)&g_raceState.trackIdLo)];
        if (rec)
            best = *(const float *)&rec->tables[RECORDTABLE_LAP_TIME].rows[0].value;
        float lap = r->bestLapTime;
        if (lap != NO_TIME && lap != 0.0f) {
            // Cut to hundredths, as in Update; tmp2 must stay.
            float tmp2 = lap;
            float rest = lap - ((int)(lap * (1.0f / 60.0f)) * 60.0f);
            int   secs = (int)rest;
            int   mins = (int)(tmp2 * (1.0f / 60.0f));
            int   cs = (int)((rest - (float)secs) * kHundred) % 100;
            lap = (float)mins;
            lap *= 60.0f;
            lap += (float)secs;
            lap += (float)cs * 0.01f;
        }
        time = MinF(lap, best);
        showText = true;
    }
    FormatRaceTime(time, w->m_upperText);
    float x = w->m_targetBar->size.x + w->m_targetBar->pos.x - krTimeTextInset;
    float y;
    {
        CVec4 colour = Lerp(g_hudManager.yellow, g_hudManager.orange, 0.75f);
        CVec2 pivot(0.0f, 0.5f);
        {
            CVec2 pos;
            pos.x = x;
            y = krHudTextTop - krBottomMargin;
            pos.y = y;
            w->m_targetText->SetText(&pos, &pivot, &g_hudManager.yellow, &colour, 30.0f, krTimeTextScale, w->m_upperText,
                                     FETEXT_OUTLINE | FETEXT_NARROW | FETEXT_KEEP_OFFSET, FLT_MAX);
        }
    }
    if (showText) {
        // The label: left edge, the time's line, clipped 2 short of the time text.
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(0.0f, y);
        w->m_label->SetText(&pos, &pivot, &g_hudManager.lightBlue, &g_hudManager.lightBlue, krOverscanMarginY, 1.0f, g_textBank->strings[TEXT_BEST],
                            FETEXT_OUTLINE | FETEXT_ONE_COLOUR | FETEXT_KEEP_OFFSET, x - 2.0f);
    } else {
        // The medal: 40 x 40, left edge, centred on y = 13.5.
        CVec2 uv1(1.0f, 1.0f);
        CVec2 uv0(0.0f, 0.0f);
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        CVec2 size(krTimeMedalSize, krTimeMedalSize);
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(0.0f, 13.5f);
        w->m_label->SetImage(&pos, &pivot, &size, &white, w->m_icons[state], &uv0, &uv1, 0);
    }
}

// FUNCTION: 0x00052620 ?FormatRaceTime@@YGXMPAG@Z
// "mm:ss:hh"; zeros when there is no time. tmp2 must stay, see Init.
void __stdcall FormatRaceTime(float time, UTF16 *dst)
{
    char buf[32];
    int mins, secs, cs;
    if (time == NO_TIME) {
        secs = mins = 0;
        cs = 0;
    } else {
        mins = (1.0f / 60.0f) * time;
        float tmp2 = time;
        float rest = time - ((int)(tmp2 * (1.0f / 60.0f)) * 60.0f);
        secs = (int) rest;
        cs = (int)((rest - (float) secs) * kHundred) % 100;
    }
    _snprintf(buf, 31, "%02d:%02d:%02d", mins, secs, cs);
    Utf8ToUnicode(buf, dst, 32);
}

extern class CB3HUDPos g_positionWidget0;  // 0x003FD4A0
#define g_positionWidgetHdr0 IN_OBJECT(g_positionWidget0, 0, SHudWidgetHdr *)  // 0x003FD4A0
extern class CB3HUDLapTimer g_lapWidget0;  // 0x003FD4F8
#define g_lapWidgetHdr0 IN_OBJECT(g_lapWidget0, 0, SHudWidgetHdr *)  // 0x003FD4F8
extern class CB3HUDBoostBar g_boostWidget0;  // 0x003FD550
#define g_boostWidgetHdr0 IN_OBJECT(g_boostWidget0, 0, SHudWidgetHdr *)  // 0x003FD550
extern class CB3HUDScore g_scoreWidget0;  // 0x003FDC00
#define g_scoreWidgetHdr0 IN_OBJECT(g_scoreWidget0, 0, SHudWidgetHdr *)  // 0x003FDC00
extern class CB3HUDSpeedo g_speedWidget0;  // 0x003FDD48
#define g_speedWidgetHdr0 IN_OBJECT(g_speedWidget0, 0, SHudWidgetHdr *)  // 0x003FDD48
extern class CTimeWidget g_timeWidget;  // 0x003FDD98
#define g_timeWidgetHdr IN_OBJECT(g_timeWidget, 0, SHudWidgetHdr *)  // 0x003FDD98
extern class CB3HUDTakedowns g_takedownsWidget0;  // 0x003FDE70
#define g_takedownsWidgetHdr0 IN_OBJECT(g_takedownsWidget0, 0, SHudWidgetHdr *)  // 0x003FDE70
extern class CB3HUDCrashStyle g_crashBreaker0;  // 0x003FDF10
#define g_crashBreakerHdr0 IN_OBJECT(g_crashBreaker0, 0, SHudWidgetHdr *)  // 0x003FDF10
extern class CB3HUDCrashTimer g_countdownWidget;  // 0x003FDF70
#define g_countdownWidgetHdr IN_OBJECT(g_countdownWidget, 0, SHudWidgetHdr *)  // 0x003FDF70
extern class CB3HUDTimer g_timerWidget;  // 0x003FDFA8
#define g_timerWidgetHdr IN_OBJECT(g_timerWidget, 0, SHudWidgetHdr *)  // 0x003FDFA8
extern class CB3HUDScoreList g_scoreListWidget;  // 0x003FDFF0
#define g_scoreListWidgetHdr IN_OBJECT(g_scoreListWidget, 0, SHudWidgetHdr *)  // 0x003FDFF0
extern class CB3HUDPrimaryMessage g_primaryMessage0;  // 0x003FE268
#define g_primaryMessageHdr0 IN_OBJECT(g_primaryMessage0, 0, SHudWidgetHdr *)  // 0x003FE268
extern class CB3HUDEscapeDistance g_distanceWidget;  // 0x003FE410
#define g_distanceWidgetHdr IN_OBJECT(g_distanceWidget, 0, SHudWidgetHdr *)  // 0x003FE410
extern class CBlankWidget g_blankWidget;  // 0x003FE460
#define g_blankWidgetHdr IN_OBJECT(g_blankWidget, 0, SHudWidgetHdr *)  // 0x003FE460
extern class CMessageWidget g_messageWidget0;  // 0x003FE4B8
#define g_messageWidgetHdr0 IN_OBJECT(g_messageWidget0, 0, SHudWidgetHdr *)  // 0x003FE4B8
extern class CB3HUDPos g_positionWidget1;  // 0x003FE5F0
#define g_positionWidgetHdr1 IN_OBJECT(g_positionWidget1, 0, SHudWidgetHdr *)  // 0x003FE5F0
extern class CB3HUDLapTimer g_lapWidget1;  // 0x003FE648
#define g_lapWidgetHdr1 IN_OBJECT(g_lapWidget1, 0, SHudWidgetHdr *)  // 0x003FE648
extern class CB3HUDBoostBar g_boostWidget1;  // 0x003FE6A0
#define g_boostWidgetHdr1 IN_OBJECT(g_boostWidget1, 0, SHudWidgetHdr *)  // 0x003FE6A0
extern class CB3HUDScore g_scoreWidget1;  // 0x003FED50
#define g_scoreWidgetHdr1 IN_OBJECT(g_scoreWidget1, 0, SHudWidgetHdr *)  // 0x003FED50
extern class CB3HUDSpeedo g_speedWidget1;  // 0x003FEE98
#define g_speedWidgetHdr1 IN_OBJECT(g_speedWidget1, 0, SHudWidgetHdr *)  // 0x003FEE98
extern class CB3HUDTakedowns g_takedownsWidget1;  // 0x003FEEE8
#define g_takedownsWidgetHdr1 IN_OBJECT(g_takedownsWidget1, 0, SHudWidgetHdr *)  // 0x003FEEE8
extern class CB3HUDCrashStyle g_crashBreaker1;  // 0x003FEF88
#define g_crashBreakerHdr1 IN_OBJECT(g_crashBreaker1, 0, SHudWidgetHdr *)  // 0x003FEF88
extern class CB3HUDPrimaryMessage g_primaryMessage1;  // 0x003FEFE8
#define g_primaryMessageHdr1 IN_OBJECT(g_primaryMessage1, 0, SHudWidgetHdr *)  // 0x003FEFE8
extern class CMessageWidget g_messageWidget1;  // 0x003FF190
#define g_messageWidgetHdr1 IN_OBJECT(g_messageWidget1, 0, SHudWidgetHdr *)  // 0x003FF190
extern class CLetterboxWidget g_letterbox;  // 0x003FF2C8
#define g_letterboxHdr IN_OBJECT(g_letterbox, 0, SHudWidgetHdr *)  // 0x003FF2C8
extern class CB3HUDCrashCombo g_crashComboWidget;  // 0x003FF338
#define g_crashComboWidgetHdr IN_OBJECT(g_crashComboWidget, 0, SHudWidgetHdr *)  // 0x003FF338
extern class CB3HUDImpactTime g_impactTimeWidget;  // 0x003FF304
#define g_buttonWidgetHdr IN_OBJECT(g_impactTimeWidget, 0, SHudWidgetHdr *)  // 0x003FF304

// 0x003EAF28: the two sprite views' memory blocks (one per local player).
extern void *g_hudViewMem[2];
// Defined at the end of this file. The first declaration must have the alignment: the compiler ignores it at the definition alone.
extern __declspec(align(16)) char _gau8SceneBuffer1[0x1880], _gau8SceneBuffer2[0x1880];

// A player's HUD has room for 47 sprites in 18 pools, and for 18 frames (the widgets' root nodes) beside the root.
// Must stay a wrapper: a direct call from Construct changes how CPool::Init 0x1BEF30 takes its arguments.
static __forceinline void InitHudSpriteView(CSpriteView *view, void *mem)
{
    InitSpriteView(0x2F, 0x1880, view, 0x12, 0x12, mem);
}

// The palette as the original builds it: byte-valued components scaled by 1/255.
static __forceinline CVec4 HudByteColour(float x, float y, float z, float w)
{
    CVec4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v * (1.0f / 255.0f);
}
static __forceinline CVec4 HudColour(float x, float y, float z, float w)
{
    CVec4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

// FUNCTION: 0x000526c0 ?Construct@CB3HUDManager@@QAEXXZ
// Sets the manager up once, at the start of the game: every widget gets its owner, both players their sprite views, and the
// HUD its colours.
void CB3HUDManager::Construct()
{
    numViews = 0;
    hudLayout = HUDTYPE_NONE;
    g_positionWidgetHdr0.owner = this;
    g_positionWidgetHdr0.next = 0;
    g_lapWidgetHdr0.owner = this;
    g_lapWidgetHdr0.next = 0;
    g_boostWidgetHdr0.owner = this;
    g_boostWidgetHdr0.next = 0;
    g_scoreWidgetHdr0.owner = this;
    g_scoreWidgetHdr0.next = 0;
    g_speedWidgetHdr0.owner = this;
    g_speedWidgetHdr0.next = 0;
    g_timeWidgetHdr.owner = this;
    g_timeWidgetHdr.next = 0;
    g_takedownsWidgetHdr0.owner = this;
    g_takedownsWidgetHdr0.next = 0;
    g_crashBreakerHdr0.owner = this;
    g_crashBreakerHdr0.next = 0;
    g_countdownWidgetHdr.owner = this;
    g_countdownWidgetHdr.next = 0;
    g_timerWidgetHdr.owner = this;
    g_timerWidgetHdr.next = 0;
    g_scoreListWidgetHdr.owner = this;
    g_scoreListWidgetHdr.next = 0;
    g_primaryMessageHdr0.owner = this;
    g_primaryMessageHdr0.next = 0;
    g_distanceWidgetHdr.owner = this;
    g_distanceWidgetHdr.next = 0;
    g_blankWidgetHdr.owner = this;
    g_blankWidgetHdr.next = 0;
    g_messageWidgetHdr0.owner = this;
    g_messageWidgetHdr0.next = 0;
    g_positionWidgetHdr1.owner = this;
    g_positionWidgetHdr1.next = 0;
    g_lapWidgetHdr1.owner = this;
    g_lapWidgetHdr1.next = 0;
    g_boostWidgetHdr1.owner = this;
    g_boostWidgetHdr1.next = 0;
    g_scoreWidgetHdr1.owner = this;
    g_scoreWidgetHdr1.next = 0;
    g_speedWidgetHdr1.owner = this;
    g_speedWidgetHdr1.next = 0;
    g_takedownsWidgetHdr1.owner = this;
    g_takedownsWidgetHdr1.next = 0;
    g_crashBreakerHdr1.owner = this;
    g_crashBreakerHdr1.next = 0;
    g_primaryMessageHdr1.owner = this;
    g_primaryMessageHdr1.next = 0;
    g_messageWidgetHdr1.owner = this;
    g_messageWidgetHdr1.next = 0;
    g_letterboxHdr.owner = this;
    g_letterboxHdr.next = 0;
    g_crashComboWidgetHdr.owner = this;
    g_crashComboWidgetHdr.next = 0;
    g_buttonWidgetHdr.owner = this;
    g_buttonWidgetHdr.next = 0;
    int i = 0;
    do {
        players[i].player = i;
        players[i].widgets = 0;
        players[i].rootFrame = 0;
        InitHudSpriteView((CSpriteView *)&players[i].view, g_hudViewMem[i]);
        // The game sets rectMin twice and never rectMax: surely a slip.
        players[i].rectMin.Set(0.0f, 0.0f);
        players[i].rectMin.Set(0.0f, 0.0f);
        i++;
    } while (i < 2);
    cream = HudByteColour(255.0f, 255.0f, 220.0f, 255.0f);
    textColour = HudByteColour(249.0f, 249.0f, 128.0f, 255.0f);
    orange = HudByteColour(240.0f, 120.0f, 0.0f, 255.0f);
    shadowColour = HudColour(0.0f, 0.0f, 0.0f, 0.75f);
    white = HudColour(1.0f, 1.0f, 1.0f, 1.0f);
    lightBlue = HudByteColour(141.0f, 185.0f, 255.0f, 255.0f);
    red = HudByteColour(194.0f, 41.0f, 35.0f, 255.0f);
    yellow = HudByteColour(249.0f, 240.0f, 40.0f, 255.0f);
    HudResetSigns();
    setupStage = 1;                         // LOADSTEP_BEGIN: Setup has not run yet
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
void *g_hudViewMem[2] = { _gau8SceneBuffer1, _gau8SceneBuffer2 }; // 0x003EAF28
__declspec(align(16)) char _gau8SceneBuffer2[0x1880];      // 0x00460950
__declspec(align(16)) char _gau8SceneBuffer1[0x1880];      // 0x004621D0
// ==== end of data ====
