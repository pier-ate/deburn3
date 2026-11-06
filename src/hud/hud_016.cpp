// Start-timer widget and title-text formatting (provisional; config/tu_split.csv tu 111,
// 0x5A3F0-0x5AA60, .CRT$XCU seg 105).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/timerwidget.h"

#include <float.h>
#include <stdio.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/conv.h"

// FUNCTION: 0x0005a3f0
// esc136: the bar's v/u are stored through a float* view of the pair (v first), which keeps both stores and
// the texel scale above Place's position temporaries as in the game; member stores (bar->v, bar->u) gave 51.

bool CB3HUDTimer::Init(int player, int anchor, int flags, bool blink)
{
    CB3HUDComponent::Init(1, player, 3, 1, anchor, flags);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = &g_raceState.racerPool[player].progress;
    m_blink = blink;
    for (int i = 0; i < NUM_SPRITES; i++) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }

    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(0.0f, kHudTop - 22.0f);
    ((CFeSprite *)m_sprites[LABEL])->SetText(&pos, &g_hudManager.white, &g_hudManager.white, 27.0f, 1.0f, 9, FLT_MAX, &pivot,
                              g_textBank->strings[TEXT_TIMER_LABEL]);

    CHudSprite *label = m_sprites[LABEL];
    CVec2 size(174.0f, 27.0f);
    CVec2 right(label->size.x + label->pos.x + 30.0f, 14.0f);
    CHudSprite *bar = m_sprites[BAR];
    float *uv = &bar->u;                // u, v
    uv[1] = 0.0f;
    // esc199: the game divides 38 (0x399654) and then multiplies by the folded 27/174 (0x3B2094 = 0.155172408)
    uv[0] = 38.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f) * (27.0f / 174.0f);
    bar->Place(right, pivot, size, g_hudManager.barColour, HudDrawBar);
    Refresh();
    return true;
}

// FUNCTION: 0x0005a5d0
// (formerly not matching: formerly not matching: only through the tail jump into Refresh, which differs)
void CB3HUDTimer::Update(float dt)
{
    if (m_progress->finished) {
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (!racer->progress.finished) {
                m_progress = &racer->progress;
                break;
            }
        }
    }
    if (m_shown != m_progress->startTimer - m_progress->time)
        Refresh();
}

// FUNCTION: 0x0005a640  (NONMATCHING: one store scheduled early: the game stores m_shown after the seconds subtraction; tried: m_shown store before/after a secs local, int/float secs locals, store after _snprintf (worse 18), args read through m_shown, /60 vs *1/60 swapped, mins local, ternary clamps, CRaceProgress copy local, text[] declared first, 60*x commuted, m_shown as the clamp variable (worse), permuter 200 s/940 variants; all score 6 = source order insensitive; esc569: `*(float *)&m_shown = t`, a wchar_t * text local, a CRaceProgress * local (all 6), a float * / float & local for m_shown (81), an int pun store (79), a CHudPoolRec * pools local (28/58), permuter 600 s mix (6); suspect: scheduler tie from something outside the statement order, e.g. the clamp shape or a callee; best score 6; esc323 class: store-vs-arithmetic scheduling tie (esc281 "ready"), skip)
void CB3HUDTimer::Refresh()
{
    CONV_STACK_THIS();
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;

    float t = m_progress->startTimer - m_progress->time;
    if (t > m_progress->startTimer)
        t = m_progress->startTimer;
    if (t < 0.0f)
        t = 0.0f;
    m_shown = t;

    char text[64];
    _snprintf(text, sizeof(text) - 1, "%01d:%02d", (int)(t * (1.0f / 60.0f)),
              (int)(t - (int)(t / 60.0f) * 60.0f));
    Utf8ToUnicode(text, m_text, 8);

    CVec4 colour;
    colour = g_hudManager.colourLo;
    CVec4 colour2 = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
    if (t < 11.0f) {
        float f = t - (int)t;
        colour = Lerp(colour, g_hudManager.colourHi, f);
        colour2 = Lerp(colour2, g_hudManager.colourMid, f);
    }

    CVec2 pivot(1.0f, g_hudFont->baseline);
    CVec2 pos(m_sprites[LABEL]->pos.x - 4.0f, 47.0f);
    m_sprites[TIME]->SetText(&pos, &colour, &colour2, 56.0f, 1.25f, 0x61, FLT_MAX, &pivot, m_text);

    if ((m_blink && t < 2.0f) || m_progress->startTimer < 0.0f)
        ((CHudPoolRec *)view->pools)[pool].flags = ((CHudPoolRec *)view->pools)->flags | 1;
    else
        ((CHudPoolRec *)view->pools)[pool].flags = ((CHudPoolRec *)view->pools)->flags & ~1;
}

// FUNCTION: 0x0005a920
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    const wchar_t *end = src;
    while (*end) {
        if (*end == '\\') {
            WStrNCpy(dst, src, size);
            return;
        }
        end++;
    }

    const wchar_t *last = src;
    if (lastWord) {
        last = end;
        while (last > src) {
            last--;
            if (*last == ' ') {
                last++;
                break;
            }
        }
    }

    bool wordStart = true;
    wchar_t *out = dst;
    wchar_t font = L'4';
    do {
        bool space = *src == ' ';
        if (!space) {
            wchar_t f;
            if (wordStart || (*src >= '0' && *src <= '9') || *src == '!' || *src == '?') {
                f = src < last ? L'2' : L'4';
                wordStart = false;
            } else {
                f = src < last ? L'1' : L'3';
            }
            if (f != font) {
                if (out - dst >= size - 1)
                    break;
                *out++ = '\\';
                *out++ = f;
                font = f;
            }
            if (*src == '-')
                space = true;
        }
        if (space)
            wordStart = true;
        if (out - dst >= size - 1)
            break;
        *out++ = *src++;
    } while (src < end);
    *out = 0;
}
