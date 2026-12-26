// HUD TU 98+ (config/tu_split.csv, 0x51c70-0x52ab0): the race-time widget. Only the small pieces are decompiled so far.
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
#include <stdio.h>
#include "cg1/unicode.h"
#include "hud/timewidget.h"
#include "cg1/twod.h"
#include <float.h>
#include "audio/sfxplayer.h"
#include "game/racers.h"
#include "game/savegame.h"
#include "assets/events.h"
#include "core/maths.h"
#include "core/textbank.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order (row 108 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants108(float r) { return r * krTimeBarWidth + r * krHudPanelGap; }

void HudResetSigns();                   // 0x0004DA90 (hudsigns.cpp)

#define NO_TIME 3.40282347e+38f

struct SRaceTimeView;
void __stdcall UpdateRaceTimeView(SRaceTimeView *w);    // 0x521F0 (below)

extern int g_strikePipLayers[];         // 0x004608F0 (the HUD's icon textures, filled at run time)
void __stdcall ShowRaceTime(CTimeWidget *w, float time);

// FUNCTION: 0x00051c70 ?Init@CTimeWidget@@QAE_NHHH_N0@Z
// esc373 (204 -> MATCH): each bar is placed with the header CHudSprite::Place in hud_004/hud_007's form
// (size/pos/pivot CVec2 locals by reference, `uv[1] = k19 / (grid * 32) * (27.0f / 200.0f)`): Place's by-ref
// size goes through memory, so 200/27 are no longer hoisted into XMM6; 19.0 stays a local (a literal folds the
// 0.135 multiply away); the icon table loop is `int i = 0; do ... while (++i < 3);` (a for loop is unrolled and
// the table folded; a pointer loop compares unsigned, jb vs the game's jl); the t/60 block is Update 0x51FE0's
// (tmp2 copy, separate result local, `else t = raw`).
// Creates the race-time widget: the time text, and with hasBar a label, an icon and the bar behind them.
bool CTimeWidget::Init(int player, int anchor, int flags, bool hasBar, bool b)
{
    CB3HUDComponent::Init(2, player, 5, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    int pool2 = pool + 1;
    float k19 = 19.0f;
    m_racer = (CTimeRacer *)&g_raceState.racerPool[player].progress;
    m_cc = hasBar;
    m_cd = b;
    m_d0 = 14.0f;
    m_20 = view->AllocSprite(pool, m_root);
    m_24 = view->AllocSprite(pool, m_root);
    if (m_cc) {
        m_28 = view->AllocSprite(pool2, m_root);
        m_2c = view->AllocSprite(pool2, m_root);
        CHudSprite *bar = view->AllocSprite(pool2, m_root);
        m_30 = bar;
        CVec2 size(200.0f, 27.0f);
        CVec2 pos(-krPromptMargin, m_d0);
        CVec2 pivot(0.0f, 0.5f);
        float *uv = &bar->u;
        uv[0] = 0.0f;
        uv[1] = k19 / ((g_hudGridBottom - g_hudGridTop) * 32.0f) * (27.0f / 200.0f);
        bar->Place(pos, pivot, size, g_hudManager.barColour, DrawSplitBar);
        m_d0 += 31.0f;
    } else {
        m_28 = 0;
        m_2c = 0;
        m_30 = 0;
    }
    int i = 0;
    do {
        m_icons[i] = g_strikePipLayers[kTimeIcons[i]];
    } while (++i < 3);

    CHudSprite *bar2 = m_24;
    CVec2 size2(200.0f, 27.0f);
    CVec2 pos2(-30.0f, m_d0);
    CVec2 pivot2(0.0f, 0.5f);
    float *uv2 = &bar2->u;
    uv2[0] = 0.0f;
    uv2[1] = k19 / ((g_hudGridBottom - g_hudGridTop) * 32.0f) * (27.0f / 200.0f);
    bar2->Place(pos2, pivot2, size2, g_hudManager.barColour, DrawSplitBar);

    float raw = m_racer->time;
    float t;
    if (raw == NO_TIME || raw == 0.0f) {
        t = raw;
    } else {
        float tmp2 = raw;
        float rest = raw - ((int)(raw * (1.0f / 60.0f)) * 60.0f);
        int   secs = (int)rest;
        int   cs = (int)((rest - (float)secs) * g_k3A2928) % 100;
        t = (float)cs * 0.01f + ((float)((int)(tmp2 * (1.0f / 60.0f))) * 60.0f + (float)secs);
    }
    ShowRaceTime(this, t);
    return true;
}
void __stdcall ShowRaceTime(CTimeWidget *w, float time);

// FUNCTION: 0x00051fe0 ?Update@CTimeWidget@@UAEXM@Z (esc674 MATCH 26 -> 0, harness only: the driver called this vtable-only function directly; reached through a volatile object pointer (virtual dispatch) EDI is saved around the idiv as in the game; history: esc599: the tight EDI push/pop around the idiv did not follow a forceinline Round/Centi helper (local struct), a block around the % 100 or FormatRaceTime's mins-first form (all 26); same un-CSE'd t/60 conversion as 0x52620 (game recomputes it; constants held in XMM3/XMM4); field layout and tail jmp match; tried: the 0x52620 variants only; esc371: 82 -> 49 with FormatRaceTime's `float tmp2 = t` copy for the second (int)(t/60) (un-CSEs it, 1/60 and 60 hoisted into XMM3/XMM4), 49 -> 26 with a separate result `t` (raw stays in XMM1, `else t = raw;` = the game's jmp over movaps xmm0,xmm1); left: EDI saved at entry for the whole function where the game pushes/pops it around the idiv only (as FormatRaceTime does); `||` test with the arms swapped: no change)
void CTimeWidget::Update(float dt)
{
    CTimeRacer *r = m_racer;
    float raw = r->time;
    float t;
    if (raw == NO_TIME || raw == 0.0f) {
        t = raw;
    } else {
        float tmp2 = raw;
        float rest = raw - ((int)(raw * (1.0f / 60.0f)) * 60.0f);
        int   secs = (int)rest;
        int   cs = (int)((rest - (float)secs) * g_k3A2928) % 100;
        t = (float)cs * 0.01f + ((float)((int)(tmp2 * (1.0f / 60.0f))) * 60.0f + (float)secs);
    }
    if (t < krTimeHoldSeconds && m_shown > t)
        t = m_shown;
    if (m_shown != t || (m_cc && m_d4 != r->m_7c))
        ShowRaceTime(this, t);
}

// The race-time widget's racer and widget seen through the fields 0x521F0 reads (placeholder views).
struct SRaceTimeRacer
{
    char   pad00[0x3C];
    float  best;                        // +0x3C
    char   pad40[0x70 - 0x40];
    int    mode;                        // +0x70
    char   pad74[0x7C - 0x74];
    float *marks;                       // +0x7C three thresholds (also read as ints)
};
struct SRaceTimeView
{
    char            pad00[0x28];
    CHudSprite     *m_28;               // +0x28
    CHudSprite     *m_2c;               // +0x2C
    CHudSprite     *m_30;               // +0x30
    SRaceTimeRacer *racer;              // +0x34
    float           shown;              // +0x38
    int             markValue;          // +0x3C
    char            pad40[0x80 - 0x40];
    UTF16           text[32];           // +0x80
    int             icons[5];           // +0xC0 (overlaps text's tail in this view; only read)
    int             m_d4;               // +0xD4
};


// FUNCTION: 0x000520d0 ?ShowRaceTime@@YGXPAVCTimeWidget@@M@Z
// M33: the "schedule" difference was the harness SetText stand-in: it left text/pivot on the stack (pushed early, before the
// colour copy). With text=EAX and pivot=ECX (first statement `(int)text << (int)pivot`) the function MATCHes.
// Shows a time (the widget on the stack, the time in XMM0): formats it into the widget's text at +0x40, lays
// that text out in the first sprite beside the bar and, with a bar, refreshes the countdown cues.
// (A real function with its own prologue; tools/falsestarts.py had folded it into CTimeWidget::Update 0x51FE0.)
void __stdcall ShowRaceTime(CTimeWidget *w, float time)
{
    w->m_shown = time;
    FormatRaceTime(time, (UTF16 *)((char *)w + 0x40));
    CHudSprite *bar = w->m_24;
    float bx = bar->pos.x, bw = bar->size.x, by = bar->pos.y;
    CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
    {
        CVec2 pivot(0.0f, 0.5f);
        {
            CVec2 pos(bw + bx - krTimeTextInset, krHudTextTop + by - krBottomMargin);
            w->m_20->SetText(&pos, &pivot, &colour, &g_hudManager.colourHi, 30.0f, krTimeTextScale, (const wchar_t *)((char *)w + 0x40), 0x61, FLT_MAX);
        }
    }
    if (w->m_cc)
        UpdateRaceTimeView((SRaceTimeView *)w);
}

// esc683: the two cues through inline candidates. UpdateRaceTimeView is an aligned frame; its direct calls took
// FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.
static __forceinline void RaceTimeMarkTick(float left)
{
    g_sfx.PlayCountdownTick5(left);
}
static __forceinline void RaceTimeMarkCue()
{
    g_sfx.Play(g_sfx.m_channelA, 0x5370d087C0000000ULL, 1.0f, 1.0f, false, 0.0f);
}
void __stdcall FormatRaceTime(float time, UTF16 *dst);

// FUNCTION: 0x000521f0 (NONMATCHING h5h 144 -> 14: `mins` is an int local and the time is rebuilt in steps (`lap = mins; lap *= 60; lap += secs;
// lap += cs * 0.01`), which also ends a scratch-register rotation through three later calls; `uv0` declared right after `uv1`
// (the 0.5 / 1.0 loads), pos.y between two statements. 0 in a scratch build with the SetText 0xF68E0 parameter order of
// docs/research/batches/h5h (merge item). Older: best-effort reconstruction: the control flow (countdown mark search, sound cue, best-time lookup, time formatting, text/icon set-up) follows the original, but the argument slots of the two SetText calls and the SetImage call are approximated; compiles and links, harness differs; tried: one draft only; esc520 266 -> 191: m_d4 stores the marks POINTER (behaviour fix), `int i = 3; while (i--)` mark loop, busy test flattened to `if (state < busy || ..) {..} if (state == 4) state = 0;`, the CgsID read as one 64-bit field, FormatRaceTime's tmp2 form; entry to +0x101 matches. Left: frame 0x74 vs 0x54 (the SetText/SetImage locals share slots in the game), the lap sum order (source order of the final add made no difference), `pos.x - 2.0f` for x: 208; f13c 191 -> 144: the tail re-read from the game (BEHAVIOUR FIXES: the label's pos is (0, y) with the time text's y, not (0, 0); the icon's pos is (0, 13.5) and its pivot (0, 0.5), not (0, 0) / (0.5, 0.5)); colour/pivot/pos in blocks so the SetImage arm's locals share their slots (frame 0x54 as the game: uv1 on pos, size on pivot, the icon pivot on colour, white on the Lerp temporary), y kept in a local (the game spills it at +0x30 and re-stores pos.y from it), white stored x..w. Left: (a) the lap sum: the game truncates the minutes (`mulss xmm1,xmm3; cvttss2si edx`) and converts them back BEFORE the idiv and accumulates in XMM1; ours after it via XMM0; six forms all compile to the same code (int mins / float mins / `whole` local before or after cs, `lap = ..; lap += cs * 0.01f`, the tmp2 copy on the other conversion, cs inline); (b) one EAX/ECX/EDX rotation through all three calls (game: lea -> EAX, sprite -> EDX, state -> ECX; ours ECX / EAX / EDX), unchanged by direct ((CFeSprite *)spr) calls; (c) store order of y / pos.x and of the SetImage arm's zeros (game: one XMM1 zero stored last). Argument-list temporaries (TempVec2, esc535) 196: the frame grows again)
// Refreshes the time widget: plays the countdown cues as the shown time passes its marks and
// formats the best time next to the label (a clock icon when no time is shown).
void __stdcall UpdateRaceTimeView(SRaceTimeView *w)
{
    SRaceTimeRacer *r = w->racer;
    w->m_d4 = (int)r->marks;            // the marks pointer itself (Update 0x51FE0 compares it with racer+0x7C)
    int state = 2;
    if (r->marks && w->shown != NO_TIME) {
        state = r->mode;
        int i = 3;
        while (i--) {
            if (r->marks[i] >= w->shown && (i > state || state == 4)) {
                w->markValue = ((int *)r->marks)[i];
                state = i;
                RaceTimeMarkTick(r->marks[i] - w->shown);
                break;
            }
        }
        int *busy = (int *)((char *)&g_sfx + 0x74);
        if (state < *busy || (state == 4 && *busy == 0)) {
            *busy = state;
            RaceTimeMarkCue();
        }
        if (state == 4)
            state = 0;
    }
    r = w->racer;
    bool showText;
    float time;
    if (r->marks && state != 4 && r->mode != 2) {
        time = *(float *)&w->markValue;
        showText = false;
    } else {
        float best = NO_TIME;
        // f0c/f10 are the track's CgsID, read as one 64-bit value (pushed hi, lo).
        char *rec = (char *)&g_progress + FindTrackIndex(*(CgsID *)&g_raceState.f0c) * 0x230;
        if (rec)
            best = *(float *)(rec + 0x18);
        float lap = r->best;
        if (lap != NO_TIME && lap != 0.0f) {
            // FormatRaceTime's form (0x51FE0): the copy un-CSEs the second (int)(lap / 60).
            float tmp2 = lap;
            float rest = lap - ((int)(lap * (1.0f / 60.0f)) * 60.0f);
            int   secs = (int)rest;
            int   mins = (int)(tmp2 * (1.0f / 60.0f));
            int   cs = (int)((rest - (float)secs) * g_k3A2928) % 100;
            lap = (float)mins;
            lap *= 60.0f;
            lap += (float)secs;
            lap += (float)cs * 0.01f;
        }
        time = MinF(lap, best);
        showText = true;
    }
    FormatRaceTime(time, w->text);
    float x = w->m_30->size.x + w->m_30->pos.x - krTimeTextInset;
    float y;
    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
        CVec2 pivot(0.0f, 0.5f);
        {
            CVec2 pos;
            pos.x = x;
            y = krHudTextTop - krBottomMargin;
            pos.y = y;
            w->m_2c->SetText(&pos, &pivot, &g_hudManager.colourLo, &colour, 30.0f, krTimeTextScale, w->text, 0x61, FLT_MAX);
        }
    }
    if (showText) {
        // The label: left edge, the time's line, clipped 2 short of the time text.
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(0.0f, y);
        w->m_28->SetText(&pos, &pivot, &g_hudManager.white, &g_hudManager.white, krOverscanMarginY, 1.0f, g_textBank->strings[0x7E7], 0x49, x - 2.0f);
    } else {
        // The countdown icon: 40 x 40, left edge, centred on y = 13.5.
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
        w->m_28->SetImage(&pos, &pivot, &size, &white, (CTexture *)w->icons[state], &uv0, &uv1, 0);
    }
}

// FUNCTION: 0x00052620 ?FormatRaceTime@@YGXMPAG@Z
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
        cs = (int)((rest - (float) secs) * g_k3A2928) % 100;
    }
    _snprintf(buf, 31, "%02d:%02d:%02d", mins, secs, cs);
    Utf8ToUnicode(buf, dst, 32);
}

extern class CB3HUDPos g_positionWidget0;  // 0x003FD4A0
#define g_hudWidget3FD4A0 IN_OBJECT(g_positionWidget0, 0, SHudWidgetHdr *)  // 0x003FD4A0
extern class CB3HUDLapTimer g_lapWidget0;  // 0x003FD4F8
#define g_hudWidget3FD4F8 IN_OBJECT(g_lapWidget0, 0, SHudWidgetHdr *)  // 0x003FD4F8
extern class CB3HUDBoostBar g_boostWidget0;  // 0x003FD550
#define g_hudWidget3FD550 IN_OBJECT(g_boostWidget0, 0, SHudWidgetHdr *)  // 0x003FD550
extern class CB3HUDScore g_barWidget0;  // 0x003FDC00
#define g_hudWidget3FDC00 IN_OBJECT(g_barWidget0, 0, SHudWidgetHdr *)  // 0x003FDC00
extern class CB3HUDSpeedo g_speedWidget0;  // 0x003FDD48
#define g_hudWidget3FDD48 IN_OBJECT(g_speedWidget0, 0, SHudWidgetHdr *)  // 0x003FDD48
extern class CTimeWidget g_timeWidget;  // 0x003FDD98
#define g_hudWidget3FDD98 IN_OBJECT(g_timeWidget, 0, SHudWidgetHdr *)  // 0x003FDD98
extern class CB3HUDTakedowns g_awardsWidget0;  // 0x003FDE70
#define g_hudWidget3FDE70 IN_OBJECT(g_awardsWidget0, 0, SHudWidgetHdr *)  // 0x003FDE70
extern class CB3HUDCrashStyle g_crashBreaker0;  // 0x003FDF10
#define g_hudWidget3FDF10 IN_OBJECT(g_crashBreaker0, 0, SHudWidgetHdr *)  // 0x003FDF10
extern class CB3HUDCrashTimer g_countdownWidget;  // 0x003FDF70
#define g_hudWidget3FDF70 IN_OBJECT(g_countdownWidget, 0, SHudWidgetHdr *)  // 0x003FDF70
extern class CB3HUDTimer g_timerWidget;  // 0x003FDFA8
#define g_hudWidget3FDFA8 IN_OBJECT(g_timerWidget, 0, SHudWidgetHdr *)  // 0x003FDFA8
extern class CB3HUDScoreList g_hudWidget3AB3C8;  // 0x003FDFF0
#define g_hudWidget3FDFF0 IN_OBJECT(g_hudWidget3AB3C8, 0, SHudWidgetHdr *)  // 0x003FDFF0
extern class CB3HUDPrimaryMessage g_strikeWidget0;  // 0x003FE268
#define g_hudWidget3FE268 IN_OBJECT(g_strikeWidget0, 0, SHudWidgetHdr *)  // 0x003FE268
extern class CB3HUDEscapeDistance g_distanceWidget;  // 0x003FE410
#define g_hudWidget3FE410 IN_OBJECT(g_distanceWidget, 0, SHudWidgetHdr *)  // 0x003FE410
extern class CBlankWidget g_blankWidget;  // 0x003FE460
#define g_hudWidget3FE460 IN_OBJECT(g_blankWidget, 0, SHudWidgetHdr *)  // 0x003FE460
extern class CMessageWidget g_messageWidget0;  // 0x003FE4B8
#define g_hudWidget3FE4B8 IN_OBJECT(g_messageWidget0, 0, SHudWidgetHdr *)  // 0x003FE4B8
extern class CB3HUDPos g_positionWidget1;  // 0x003FE5F0
#define g_hudWidget3FE5F0 IN_OBJECT(g_positionWidget1, 0, SHudWidgetHdr *)  // 0x003FE5F0
extern class CB3HUDLapTimer g_lapWidget1;  // 0x003FE648
#define g_hudWidget3FE648 IN_OBJECT(g_lapWidget1, 0, SHudWidgetHdr *)  // 0x003FE648
extern class CB3HUDBoostBar g_boostWidget1;  // 0x003FE6A0
#define g_hudWidget3FE6A0 IN_OBJECT(g_boostWidget1, 0, SHudWidgetHdr *)  // 0x003FE6A0
extern class CB3HUDScore g_barWidget1;  // 0x003FED50
#define g_hudWidget3FED50 IN_OBJECT(g_barWidget1, 0, SHudWidgetHdr *)  // 0x003FED50
extern class CB3HUDSpeedo g_speedWidget1;  // 0x003FEE98
#define g_hudWidget3FEE98 IN_OBJECT(g_speedWidget1, 0, SHudWidgetHdr *)  // 0x003FEE98
extern class CB3HUDTakedowns g_awardsWidget1;  // 0x003FEEE8
#define g_hudWidget3FEEE8 IN_OBJECT(g_awardsWidget1, 0, SHudWidgetHdr *)  // 0x003FEEE8
extern class CB3HUDCrashStyle g_crashBreaker1;  // 0x003FEF88
#define g_hudWidget3FEF88 IN_OBJECT(g_crashBreaker1, 0, SHudWidgetHdr *)  // 0x003FEF88
extern class CB3HUDPrimaryMessage g_strikeWidget1;  // 0x003FEFE8
#define g_hudWidget3FEFE8 IN_OBJECT(g_strikeWidget1, 0, SHudWidgetHdr *)  // 0x003FEFE8
extern class CMessageWidget g_messageWidget1;  // 0x003FF190
#define g_hudWidget3FF190 IN_OBJECT(g_messageWidget1, 0, SHudWidgetHdr *)  // 0x003FF190
extern class CLetterboxWidget g_letterbox;  // 0x003FF2C8
#define g_hudWidget3FF2C8 IN_OBJECT(g_letterbox, 0, SHudWidgetHdr *)  // 0x003FF2C8
extern class CB3HUDCrashCombo g_popupBarWidget;  // 0x003FF338
#define g_hudWidget3FF338 IN_OBJECT(g_popupBarWidget, 0, SHudWidgetHdr *)  // 0x003FF338
extern class CB3HUDLap g_buttonWidget;  // 0x003FF304
#define g_hudWidget3FF304 IN_OBJECT(g_buttonWidget, 0, SHudWidgetHdr *)  // 0x003FF304

// 0x003EAF28: the two sprite views' memory blocks (one per local player).
extern void *g_hudViewMem[2];
extern char  g_hudViewBlock0[0x1880], g_hudViewBlock1[0x1880];      // (b7x) defined at the end of this file

// g21 (esc44 wrapper): Construct holds CVec4 locals (`and esp,-16`, as the game), which takes EBX away as a
// parameter register from everything it calls directly; the game's CPool::Init 0x1BEF30 below InitSpriteView
// keeps EBX, so the call was not made from the aligned body itself.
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
// h17d: 12 in the whole-program link (`xor eax,eax; push esi` before the +0x170 / +0x174 stores), cause open: not
// reproduced by ~19 stand-in variants nor by the real InitSpriteView / InitPoolView2D / CPool::Init bodies.
// (h14d 16 -> MATCH: every colour through an inlined by-value colour function. Before: esc420 191 -> 31: the game keeps BOTH rectMin store pairs; two identical member pairs folded into one, which freed a register and moved this/zero/counter homes; one pair through a CVec2 pointer keeps both (this=EDI, zero EBX, counter spilled, as the game). Left: the loop pointer is based at this+0x10 (player) where the game bases it at +0x4C (rectMin.y); r declared at the loop top, pairs swapped, a float* to .y, widgets/m_64 order: all 31; and the s=1/255 slot store scheduled before v.z in the white/colourMid blocks. tried before: layoutMode/m_174 order, CVec2 temp vs per-float rect stores x2, volatile counter; f5c 31 -> 16: the two pairs are two `rectMin.Set(0, 0)` calls (CVec2::Set keeps both pairs AND bases the loop pointer at rectMin.y; two CVec2* locals to rectMin do the same; `= CVec2(0, 0)` twice 173, i++ between the pairs 196). Left (16): only the operator* scale slot store in the white / colourMid blocks, scheduled before v.z / v.w in the game; insensitive to source order: s before v, s between y and z, `v * (1.0f / 255.0f)` all 16; `v *= s; white = v` 36, `white = v; white *= s` 33, w..x store order 17; f38j: only the white and colourMid blocks differ, colourLo already has the game's w, s, x, y, z order; s assigned once / dropped per block / before the vector, and a Colour255(r, g, b, a) inline helper: all 16; all 23 other component orders of each of the two blocks 15-18+ (white with w first or second 15), w first in all six 33)
void CB3HUDManager::Construct()
{
    layoutMode = 0;
    m_174 = 0;
    g_hudWidget3FD4A0.owner = this;
    g_hudWidget3FD4A0.next = 0;
    g_hudWidget3FD4F8.owner = this;
    g_hudWidget3FD4F8.next = 0;
    g_hudWidget3FD550.owner = this;
    g_hudWidget3FD550.next = 0;
    g_hudWidget3FDC00.owner = this;
    g_hudWidget3FDC00.next = 0;
    g_hudWidget3FDD48.owner = this;
    g_hudWidget3FDD48.next = 0;
    g_hudWidget3FDD98.owner = this;
    g_hudWidget3FDD98.next = 0;
    g_hudWidget3FDE70.owner = this;
    g_hudWidget3FDE70.next = 0;
    g_hudWidget3FDF10.owner = this;
    g_hudWidget3FDF10.next = 0;
    g_hudWidget3FDF70.owner = this;
    g_hudWidget3FDF70.next = 0;
    g_hudWidget3FDFA8.owner = this;
    g_hudWidget3FDFA8.next = 0;
    g_hudWidget3FDFF0.owner = this;
    g_hudWidget3FDFF0.next = 0;
    g_hudWidget3FE268.owner = this;
    g_hudWidget3FE268.next = 0;
    g_hudWidget3FE410.owner = this;
    g_hudWidget3FE410.next = 0;
    g_hudWidget3FE460.owner = this;
    g_hudWidget3FE460.next = 0;
    g_hudWidget3FE4B8.owner = this;
    g_hudWidget3FE4B8.next = 0;
    g_hudWidget3FE5F0.owner = this;
    g_hudWidget3FE5F0.next = 0;
    g_hudWidget3FE648.owner = this;
    g_hudWidget3FE648.next = 0;
    g_hudWidget3FE6A0.owner = this;
    g_hudWidget3FE6A0.next = 0;
    g_hudWidget3FED50.owner = this;
    g_hudWidget3FED50.next = 0;
    g_hudWidget3FEE98.owner = this;
    g_hudWidget3FEE98.next = 0;
    g_hudWidget3FEEE8.owner = this;
    g_hudWidget3FEEE8.next = 0;
    g_hudWidget3FEF88.owner = this;
    g_hudWidget3FEF88.next = 0;
    g_hudWidget3FEFE8.owner = this;
    g_hudWidget3FEFE8.next = 0;
    g_hudWidget3FF190.owner = this;
    g_hudWidget3FF190.next = 0;
    g_hudWidget3FF2C8.owner = this;
    g_hudWidget3FF2C8.next = 0;
    g_hudWidget3FF338.owner = this;
    g_hudWidget3FF338.next = 0;
    g_hudWidget3FF304.owner = this;
    g_hudWidget3FF304.next = 0;
    int i = 0;
    do {
        players[i].player = i;
        players[i].widgets = 0;
        players[i].m_64 = 0;
        InitHudSpriteView((CSpriteView *)&players[i].view, g_hudViewMem[i]);
        // The game stores rectMin twice and never sets rectMax (two CVec2::Set calls keep both store
        // pairs and base the loop pointer at rectMin.y, as the game; plain member pairs fold into one).
        players[i].rectMin.Set(0.0f, 0.0f);
        players[i].rectMin.Set(0.0f, 0.0f);
        i++;
    } while (i < 2);
    colourF0 = HudByteColour(255.0f, 255.0f, 220.0f, 255.0f);
    textColour = HudByteColour(249.0f, 249.0f, 128.0f, 255.0f);
    colourHi = HudByteColour(240.0f, 120.0f, 0.0f, 255.0f);
    colour160 = HudColour(0.0f, 0.0f, 0.0f, 0.75f);
    barColour = HudColour(1.0f, 1.0f, 1.0f, 1.0f);
    white = HudByteColour(141.0f, 185.0f, 255.0f, 255.0f);
    colourMid = HudByteColour(194.0f, 41.0f, 35.0f, 255.0f);
    colourLo = HudByteColour(249.0f, 240.0f, 40.0f, 255.0f);
    HudResetSigns();
    m_178 = 1;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const float g_k388E90 = 112.0f;                   // 0x00388E90   // q6x: until rdataconst.h read krTimeTextInset
extern const float g_k388F08 = 22.0f;                    // 0x00388F08 krBottomMargin of row 109 (q9x: kept for C_vt_003AB500.cpp only)
extern const float g_k3A2928 = 100.0f;                   // 0x003A2928
void *g_hudViewMem[2] = { g_hudViewBlock0, g_hudViewBlock1 }; // 0x003EAF28
char g_hudViewBlock1[0x1880];                            // 0x00460950
char g_hudViewBlock0[0x1880];                            // 0x004621D0
// ==== end of data ====
