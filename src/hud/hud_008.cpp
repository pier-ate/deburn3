// HUD TU 98+ (config/tu_split.csv, 0x51c70-0x52ab0): the race-time widget. Only the small pieces are decompiled so far.
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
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

void HudResetSigns();                   // 0x0004DA90 (hudsigns.cpp)

#define NO_TIME 3.40282347e+38f

// 0x520D0: show a time (the widget on the stack, the time in XMM0; not decompiled).
void __stdcall ShowRaceTime(CTimeWidget *w, float time);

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
        cs = (int)((rest - (float) secs) * 100.0f) % 100;
    }
    _snprintf(buf, 31, "%02d:%02d:%02d", mins, secs, cs);
    Utf8ToUnicode(buf, dst, 32);
}

// FUNCTION: 0x00051fe0 ?Update@CTimeWidget@@UAEXM@Z (NONMATCHING same un-CSE'd t/60 conversion as 0x52620 (game recomputes it; constants held in XMM3/XMM4); field layout and tail jmp match; tried: the 0x52620 variants only)
void CTimeWidget::Update(float dt)
{
    CTimeRacer *r = m_racer;
    float t = r->time;
    if (t != NO_TIME && t != 0.0f) {
        int   mins = (int)(t * (1.0f / 60.0f));
        float rest = t - (float)mins * 60.0f;
        int   secs = (int)rest;
        int   cs = (int)((rest - (float)secs) * 100.0f) % 100;
        t = (float)cs * 0.01f + ((float)((int)(t * (1.0f / 60.0f))) * 60.0f + (float)secs);
    }
    if (t < 5.0f && m_shown > t)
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

extern float g_hudSmall;                // 0x0054F898
extern float g_hudHeight;               // 0x0054F8D8

// FUNCTION: 0x000521f0 (NONMATCHING best-effort reconstruction: the control flow (countdown mark search, sound cue, best-time lookup, time formatting, text/icon set-up) follows the original, but the argument slots of the two SetText calls and the SetImage call are approximated; compiles and links, harness differs; tried: one draft only)
// Refreshes the time widget: plays the countdown cues as the shown time passes its marks and
// formats the best time next to the label (a clock icon when no time is shown).
void __stdcall UpdateRaceTimeView(SRaceTimeView *w)
{
    SRaceTimeRacer *r = w->racer;
    w->m_d4 = *(int *)r->marks;
    int state = 2;
    if (r->marks && w->shown != NO_TIME) {
        state = r->mode;
        for (int i = 2; i >= 0; i--) {
            if (r->marks[i] >= w->shown && (i > state || state == 4)) {
                w->markValue = ((int *)r->marks)[i];
                state = i;
                g_sfx.PlayCountdownTick5(r->marks[i] - w->shown);
                break;
            }
        }
        int *busy = (int *)((char *)&g_sfx + 0x74);
        if (state >= *busy || (state == 4 && *busy == 0)) {
            if (state < *busy || (state == 4 && *busy == 0)) {
                *busy = state;
                g_sfx.Play(g_sfx.m_channelA, 0x5370d087C0000000ULL, 1.0f, 1.0f, false, 0.0f);
                if (state == 4)
                    state = 0;
            }
        }
    }
    r = w->racer;
    bool showText;
    float time;
    if (r->marks && state != 4 && r->mode != 2) {
        time = *(float *)&w->markValue;
        showText = false;
    } else {
        float best = NO_TIME;
        CgsID id = ((unsigned __int64)(unsigned)g_raceState.f10 << 32) | (unsigned)g_raceState.f0c;
        char *rec = (char *)&g_progress + FindTrackIndex(id) * 0x230;
        if (rec)
            best = *(float *)(rec + 0x18);
        float lap = r->best;
        if (lap != NO_TIME && lap != 0.0f) {
            int   mins = (int)(lap * (1.0f / 60.0f));
            float rest = lap - (float)mins * 60.0f;
            int   secs = (int)rest;
            int   cs = (int)((rest - (float)secs) * 100.0f) % 100;
            lap = (float)cs * 0.01f + ((float)((int)(lap * (1.0f / 60.0f))) * 60.0f + (float)secs);
        }
        time = MinF(lap, best);
        showText = true;
    }
    FormatRaceTime(time, w->text);
    float x = w->m_30->size.x + w->m_30->pos.x - 112.0f;
    CVec4 colour = Lerp(g_hudColourLo, g_hudColourHi, 0.75f);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(x, g_hudSmall - 22.0f);
    w->m_2c->SetText(&pos, &g_hudColourLo, &colour, 30.0f, 1.25f, 0x61, FLT_MAX, &pivot, w->text);
    if (showText) {
        CVec2 p2(0.0f, 0.0f);
        CVec2 pv(0.0f, 0.5f);
        w->m_28->SetText(&p2, &g_hudWhite, &g_hudWhite, g_hudHeight, 1.0f, 0x49, x - 2.0f, &pv,
                         g_textBank->strings[0x7E7]);
    } else {
        CVec2 pos2(0.0f, 0.0f);
        CVec2 pivot2(0.5f, 0.5f);
        CVec2 size(40.0f, 40.0f);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec4 white;
        white.x = white.y = white.z = white.w = 1.0f;
        w->m_28->SetImage(&pos2, &pivot2, &size, &white, (CTexture *)w->icons[state], &uv0, &uv1, 0);
    }
}

extern SHudWidgetHdr g_hudWidget3FD4A0;      // 0x003FD4A0
extern SHudWidgetHdr g_hudWidget3FD4F8;      // 0x003FD4F8
extern SHudWidgetHdr g_hudWidget3FD550;      // 0x003FD550
extern SHudWidgetHdr g_hudWidget3FDC00;      // 0x003FDC00
extern SHudWidgetHdr g_hudWidget3FDD48;      // 0x003FDD48
extern SHudWidgetHdr g_hudWidget3FDD98;      // 0x003FDD98
extern SHudWidgetHdr g_hudWidget3FDE70;      // 0x003FDE70
extern SHudWidgetHdr g_hudWidget3FDF10;      // 0x003FDF10
extern SHudWidgetHdr g_hudWidget3FDF70;      // 0x003FDF70
extern SHudWidgetHdr g_hudWidget3FDFA8;      // 0x003FDFA8
extern SHudWidgetHdr g_hudWidget3FDFF0;      // 0x003FDFF0
extern SHudWidgetHdr g_hudWidget3FE268;      // 0x003FE268
extern SHudWidgetHdr g_hudWidget3FE410;      // 0x003FE410
extern SHudWidgetHdr g_hudWidget3FE460;      // 0x003FE460
extern SHudWidgetHdr g_hudWidget3FE4B8;      // 0x003FE4B8
extern SHudWidgetHdr g_hudWidget3FE5F0;      // 0x003FE5F0
extern SHudWidgetHdr g_hudWidget3FE648;      // 0x003FE648
extern SHudWidgetHdr g_hudWidget3FE6A0;      // 0x003FE6A0
extern SHudWidgetHdr g_hudWidget3FED50;      // 0x003FED50
extern SHudWidgetHdr g_hudWidget3FEE98;      // 0x003FEE98
extern SHudWidgetHdr g_hudWidget3FEEE8;      // 0x003FEEE8
extern SHudWidgetHdr g_hudWidget3FEF88;      // 0x003FEF88
extern SHudWidgetHdr g_hudWidget3FEFE8;      // 0x003FEFE8
extern SHudWidgetHdr g_hudWidget3FF190;      // 0x003FF190
extern SHudWidgetHdr g_hudWidget3FF2C8;      // 0x003FF2C8
extern SHudWidgetHdr g_hudWidget3FF338;      // 0x003FF338
extern SHudWidgetHdr g_hudWidget3FF304;      // 0x003FF304

// 0x003EAF28: the two sprite views' memory blocks (one per local player).
extern void *g_hudViewMem[2];

// The palette as the original builds it: byte-valued components scaled by 1/255.
// FUNCTION: 0x000526c0 ?Construct@CHud@@QAEXXZ (NONMATCHING palette code and widget-store sequence match; the game keeps the zero in EBX (loop counter spilled to [esp+0xc], this in EDI, running pointer ESI, rectMin zero stores from XMM2) while ours rematerialises zero in EAX, this in ESI and the counter in EBX; tried: layoutMode/m_174 order, CVec2 temp vs per-float rect stores x2, volatile counter)
void CHud::Construct()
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
        players[i].m_64 = 0;
        players[i].widgets = 0;
        InitSpriteView(0x1880, 0x2F, (CSpriteView *)&players[i].view, 0x12, 0x12, g_hudViewMem[i]);
        players[i].rectMin.x = 0.0f;
        players[i].rectMin.y = 0.0f;
        players[i].rectMin.x = 0.0f;
        players[i].rectMin.y = 0.0f;
        i++;
    } while (i < 2);
    CVec4 v;
    float s;
    v.x = 255.0f; v.y = 255.0f; v.z = 220.0f; v.w = 255.0f;
    s = 1.0f / 255.0f;
    *(CVec4 *)((char *)this + 0xF0) = v * s;
    v.x = 249.0f; v.y = 249.0f; v.z = 128.0f; v.w = 255.0f;
    s = 1.0f / 255.0f;
    *(CVec4 *)((char *)this + 0x110) = v * s;
    v.x = 240.0f; v.y = 120.0f; v.z = 0.0f; v.w = 255.0f;
    s = 1.0f / 255.0f;
    *(CVec4 *)((char *)this + 0x120) = v * s;
    v.x = 0.0f; v.y = 0.0f; v.z = 0.0f; v.w = 0.75f;
    *(CVec4 *)((char *)this + 0x160) = v;
    v.x = 1.0f; v.y = 1.0f; v.z = 1.0f; v.w = 1.0f;
    *(CVec4 *)((char *)this + 0x100) = v;
    v.x = 141.0f; v.y = 185.0f; v.z = 255.0f; v.w = 255.0f;
    s = 1.0f / 255.0f;
    *(CVec4 *)((char *)this + 0x130) = v * s;
    v.x = 194.0f; v.y = 41.0f; v.z = 35.0f; v.w = 255.0f;
    s = 1.0f / 255.0f;
    *(CVec4 *)((char *)this + 0x140) = v * s;
    v.x = 249.0f; v.y = 240.0f; v.z = 40.0f; v.w = 255.0f;
    s = 1.0f / 255.0f;
    *(CVec4 *)((char *)this + 0x150) = v * s;
    HudResetSigns();
    m_178 = 1;
}
