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
// 0x1AE2F0 CB3World::BeginReplayFrame: this=ESI.
static volatile int g_replaySink;
void CB3World::BeginReplayFrame()
{
    g_op();
    g_replaySink = (int)this;
    g_op();
    g_replaySink = *(int *)this;
}
// 0x53700 CB3HUDManager::SetViews: this=EAX, count=ECX.
static volatile int g_viewsOne = 1;
void CB3HUDManager::SetViews(int count)
{
    layoutMode = count;
    g_splitSink = g_viewsOne << count;     // a shift count homes count in ECX
    g_op();
}
// 0x17310 CB3Game::IsShowingReplay: this=EAX, ret AL (shape from hud_standins.h).
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CB3GameMode *m = cur->mode;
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
