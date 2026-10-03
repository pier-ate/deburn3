// Harness driver for src/hud/strikeout.cpp (the award widget's small members).
#include "hud/strikeout.h"
#include "game/raceobj.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
static volatile int g_sink;

CRaceObj g_race;
void *volatile harness_escape_strike[] = { &g_race };
const SAwardRow g_awardRows[NUM_AWARD_ROWS + 1] = { { 1, 3, 0, 0 } };

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL).
bool CRaceObj::IsShowingReplay()
{
    g_sink = (int)this;
    g_fp();
    return g_sink != 0;
}

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}

// 0x54700 CStrikeWidget::Refresh (this=EDI; not decompiled).
void CStrikeWidget::Refresh()
{
    g_fp();
    CStrikeProgress *p = m_progress;
    g_fp();
    p->m_506 = true;
    p->m_5bf = false;
    p->car->m_18fa = true;
    p->m_506 = false;
    p->car->m_18fa = false;
    m_timer = 1.0f;
}

// CHudWidget's own slots (0x4E1B0, 0x4E2F0), only for the base vtable.
void CHudWidget::SetFade(float t, bool fadeIn, int a, int b) { g_sink = a + b; }
void CHudWidget::Slot2(bool on, int state, int prevState) { g_sink = state; }

CStrikeWidget g_strike;
bool StrikeStage(CStrikeIcon *icon) { return icon->time > 3.0f; }

extern "C" __declspec(dllexport) void HarnessEntry(float dt, int i)
{
    g_strike.Update(dt);                // 0x54B20 is only reached through the vtable
    g_strike.SetFade(dt, true, 0, 0);
    g_strike.Slot2(true, i, 0);
    g_sink = (int)g_strike.FindAward();
    g_sink = g_strike.m_icon.IsDone();
    g_sink = (int)&StrikeIconRunning;   // 0x56550: address-taken (stage callback)
    g_strike.m_icon.stage[0] = StrikeIconRunning;
}
