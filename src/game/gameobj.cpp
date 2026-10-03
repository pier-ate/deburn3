// Game object TU (provisional; config/tu_split.csv tu 6, 0x15510-0x17750, .CRT$XCU segment 0).
#include "game/raceobj.h"
#include "game/gameobj.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "cg1/frametimer.h"
#include "cg1/raceclock.h"
#include "cg1/statemachine.h"
#include "cg1/wstring.h"
#include "gamemodes/modec.h"
#include "input/options.h"
#include "net/netsession_min.h"
#include "rw/rwcore.h"

CRaceObj g_race;                        // 0x004A71A0, constructed by this TU's .CRT$XCU segment 0


// FUNCTION: 0x00015510
int CRandomGen::Next()
{
    m_a = (m_a << 16) + (m_a >> 16);
    m_a += m_b;
    m_b += m_a;
    return m_a;
}

// FUNCTION: 0x00015530
void CViewSlot::SetName(const UTF16 *name)
{
    // WStrNCpy(m_name, name, 9) inlined (cg1/wstring.h's out-of-line copy is not used here).
    UTF16 *dst = m_name;
    UTF16 *last = dst + 9 - 1;
    *dst = *name;
    while (dst < last) {
        if (*name == 0)
            return;
        *++dst = *++name;
    }
    *last = 0;
}

// FUNCTION: 0x00015570
// Slot 2 of every F03 vtable (the state machine owners share it).
void CStateMachine::Update()
{
    if (m_current)
        m_current->OnMessage(STATEMSG_UPDATE, m_context, 0, 0);
}

// FUNCTION: 0x00015750
// Out-of-line copy of the RW Xbox driver's render-state setter (rw/rwcore.h's inline).
void RwXbSetRenderStateOOL(unsigned state, unsigned value)
{
    RwXbSetRenderState(state, value);
}

// The current task seen through the typed interface of app/racetask.h (raceobj.h's CLink declares
// its slot 1 as void).
static inline CTaskLink *TaskOf(CRaceObj *race)
{
    return reinterpret_cast<CTaskLink *>(race->current);
}

// FUNCTION: 0x00016e00
// Starts the current task: services the sound manager, then sets the frame timer's step (a 60 Hz
// or 50 Hz frame; the race-like modes use a 30/25 Hz step) and mirrors the task's reset flag.
// The game-mode slots 36/37 and the task's slot 1 are not typed in the shared headers.
bool CRaceObj::StartTask()
{
    g_soundMgr.Service();
    if (!TaskOf(this)->Start())
        return false;

    char *self = reinterpret_cast<char *>(this);
    CFrameTimer *timer = reinterpret_cast<CFrameTimer *>(reinterpret_cast<char *>(&g_race) + 0x2e198);
    if (current == reinterpret_cast<CLink *>(self + 0x2ce68)
        || (TaskOf(this)->mode && (TaskOf(this)->mode == reinterpret_cast<CTaskMode *>(self + 0x2de5c)
                                   || TaskOf(this)->mode == reinterpret_cast<CTaskMode *>(self + 0x2ded0)))) {
        if (g_pal50Hz)
            timer->Init(40.0f, 0.0f);
        else
            timer->Init(33.333332f, 0.0f);
    } else {
        if (g_pal50Hz)
            timer->Init(20.0f, 0.0f);
        else
            timer->Init(16.666666f, 0.0f);
    }
    g_taskFlag649B9B = *(reinterpret_cast<char *>(TaskOf(this)) + 0x1b4);
    return true;
}

// CVec2 comparison as a helper: the loads come out in the game's order (an open-coded || does not).
static inline bool Differs(const CVec2 &a, const CVec2 &b) { return a.x != b.x || a.y != b.y; }

// FUNCTION: 0x00017060
// Per-frame update of the current task: the online session around it, the ghost/entity manager
// while paused-online, then the task's slot 2 (Update).
void CRaceObj::UpdateCurrent()
{
    g_netSession.Func_FC710();
    if (g_race.flag && g_paused)
        g_entityMgr.Func_1AA720();
    TaskOf(this)->Update();
    g_netSession.Func_FC990();
}

// FUNCTION: 0x000171a0
// Accumulates the change of the screen position adjustment, then calls the task's slot 3 (Render).
void CRaceObj::RenderCurrent()
{
    if (Differs(g_screenOffset, g_screenLast)) {
        CVec2 d = g_screenOffset - g_screenLast;
        g_screenAccumX += d.x;
        g_screenAccumY += d.y;
        g_screenLast = g_screenOffset;
    }
    TaskOf(this)->Render();
}

// FUNCTION: 0x00017250
bool CRaceObj::BeginTask()
{
    bool ok = false;
    g_frameCount++;
    g_netClock++;
    reinterpret_cast<CRaceClock *>(reinterpret_cast<char *>(this) + 0x7040)->Update();
    g_raceClock.Update();
    if (StartTask())
        ok = true;
    else
        g_feFlag_55927D = true;
    if (g_netEventSink)
        g_netEventSink->OnEvent(4, g_netEventArg, 0, 0);
    g_feObject.Func_636D0();
    return ok;
}

// FUNCTION: 0x000172d0
int CRaceObj::Check2d0()
{
    if (flag && g_paused)
        return 0;
    return 1;
}

// FUNCTION: 0x000172f0
void CRaceObj::Set2f0(CFeLoader *t)
{
    if (mode == 5) {
        thing = t;
        state = 6;
    }
}

// The game-mode rules object's slot 36 (+0x90) returns an int; the shared headers declare it void.
// MERGE ITEM (gamemodes/gamemode.h, app/racetask.h): type slot 36.
struct CModeSlot36
{
#define S4(n) virtual void V##n##a(); virtual void V##n##b(); virtual void V##n##c(); virtual void V##n##d();
    S4(0) S4(1) S4(2) S4(3) S4(4) S4(5) S4(6) S4(7) S4(8)
#undef S4
    virtual int Slot36();
};

// FUNCTION: 0x00017310
// True while the current task shows a replay (game-mode slot 36 = 6, or slot 37 in 3..5).
bool CRaceObj::IsShowingReplay()
{
    if (!current)
        return false;
    CTaskMode *rules = TaskOf(this)->mode;
    if (!rules)
        return false;
    CModeSlot36 *slots = reinterpret_cast<CModeSlot36 *>(rules);
    if (slots->Slot36() == 6
        || rules->ReplayType() == 3 || rules->ReplayType() == 4 || rules->ReplayType() == 5)
        return true;
    return false;
}

// FUNCTION: 0x00017370
bool CRaceObj::Is370()
{
    if (current && current->owner == reinterpret_cast<CTask *>(&series))
        return true;
    return false;
}

// FUNCTION: 0x00017390
bool CRaceObj::Is390()
{
    if (current && current == &g_special)
        return true;
    return false;
}

// FUNCTION: 0x000173b0
// Selects the US-English text banks (this is unused).
void CRaceObj::SetUsLanguage(const char **globalBank, const char **headBank)
{
    CONV_STACK_THIS();                  // `this` stays on the stack (ret 4) although it is unused
    *globalBank = "Data/GlobalUs.bin";
    g_language = 1;
    *headBank = "Data/HeadUs.bin";
    UpdateNumberSeparators();
}

// FUNCTION: 0x000173d0
void UpdateNumberSeparators()
{
    UTF16 thousand, decimal;
    switch (g_language) {
    case 4:
        thousand = ' ';
        decimal = '.';
        break;
    case 5:
    case 6:
    case 10:
        thousand = '.';
        decimal = ',';
        break;
    default:
        thousand = ',';
        decimal = '.';
        break;
    }
    g_thousandSep = thousand;
    g_decimalPoint = decimal;
}
