// Stand-ins for src/app/C_vt_003A939C.cpp: the race-task ones plus the split-screen callees.
#define B3_DRAWRACEMESSAGES_STANDIN 1    // DrawRaceMessages is in worldtime.cpp, not compiled here (p554)
#include "worldtime.standins.cpp"

CViewCamera      g_viewCamera2;
CBoostEffectView g_boostEffectView2;

// 0x2F480 CGraphicsManager::SetSplitViews: this=ESI.
static volatile int g_splitSink;
void CGraphicsManager::SetSplitViews()
{
    g_op();
    g_splitSink = (int)this;
    g_op();
    g_splitSink = m_trailPS;
}
// 0x1AE2F0 CEntityMgr::BeginReplayFrame: this=ESI.
static volatile int g_replaySink;
void CEntityMgr::BeginReplayFrame()
{
    g_op();
    g_replaySink = (int)this;
    g_op();
    g_replaySink = *(int *)this;
}
// 0x53700 CHud::SetViews: this=EAX, count=ECX.
void CHud::SetViews(int count)
{
    layoutMode = count;
    g_op();
    g_splitSink = count;
}
// 0x17310 CRaceObj::IsShowingReplay: this=EAX, ret AL (shape from hud_standins.h).
int (*volatile g_replayModeSlot)(void *mode);
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    return false;
}
// The base slots 5/6 (0x1A8B0, 0x1A8D0; src/app/worldtime.cpp).
bool CTaskLink::IsFinished()
{
    if (mode->IsFinished()) {
        g_raceOver = true;
        return true;
    }
    return false;
}
int CTaskLink::GetLapCount() { return g_sink; }
