// Menu-flow handlers of the TU config/tu_split.csv tu 158 (0x6B380-0x6B7A0, .CRT$XCU segment 151:
// headers H1 H2 H3 H5 H4 H6 H7). Only C_vt_003AC118::OnMessage (+0x90) is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/loadscreen.h"
#include "game/raceobj.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "track/series.h"
#include "vehicle/netsnapshot.h"
#include "render/graphicsmgr.h"
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "frontend/menuflow.h"
extern bool  g_fe_463C64;               // 0x00463C64

extern CgsID g_tourTracks[];            // 0x00463BE0 the vehicle picked for each round
extern int   g_fe_463B14;               // 0x00463B14
extern int   g_fe_463B18;               // 0x00463B18 the number of rounds
extern int   g_fe_463B2C[];             // 0x00463B2C
extern bool  g_fe_463C63;               // 0x00463C63

// The tour setup screen C_vt_003AC0E0 (g_screenMgr+0xB40, 0x559ED0): the first fields (placeholder view).
struct CTourSetupView
{
    void *vtbl;                         // +0x00
    int   m_04;                         // +0x04
    int   m_08;                         // +0x08
    unsigned char m_0c;                 // +0x0C
    unsigned char m_0d;                 // +0x0D the number of rounds
    bool  m_random;                     // +0x0E the vehicles are drawn at random
};

// Shows the car-select screen for round `index`.
static __forceinline void ShowTourRound(int index)
{
    const unsigned *id = (const unsigned *)&g_tourTracks[index];
    g_screenMgr.m_s3304.Start(false, index, id[0], id[1]);
}

// FUNCTION: 0x0006b380 ?OnMessage@C_vt_003AC16C@@UAEXHHHH@Z (NONMATCHING this=ESI/zero=EBX and the code shape match through case 3; left: GetPickedVehicle stand-in takes the picker in ECX not EAX, the bookkeeping block loads m_08/m_0c/m_0d in a different order (game loads all three first, m_08 into EDI), and the fill loop becomes rep stosd (the game reloads g_fe_463B14 each iteration: those globals are one aggregate there); tried: named copies of the three fields, extern-array alias in the harness, real/noinline GetPickedVehicle body)
// The tour vehicle-pick state: the setup page's accept moves on to picking one vehicle per round (message 5:
// accept / back), message 3 steps back a round.
void C_vt_003AC16C::OnMessage(int msg, int a, int b, int c)
{
    CTourSetupView *setup = (CTourSetupView *)&g_screenMgr.m_s0B40;
    switch (msg) {
    case 3:
        if (c == 3 && !setup->m_random) {
            m_index--;
            ShowTourRound(m_index);
            return;
        }
        g_screenMgr.m_s0B40.Activate();
        m_picking = false;
        break;
    case 5:
        switch (b) {
        case 0:
        case 1: {
            if (m_picking) {
                g_tourTracks[m_index] = GetPickedVehicle((SVehiclePick *)&g_screenMgr.m_s3304);
                m_index++;
                if (m_index < g_fe_463B18) {
                    ShowTourRound(m_index);
                    return;
                }
                g_menuFlow.SetState(kState_120, 0);
                return;
            }
            int mode = setup->m_08;
            int cars = setup->m_0c;
            int rounds = setup->m_0d;
            g_fe_463C63 = mode == 0;
            g_fe_463C64 = setup->m_04 != 0;
            g_fe_463B14 = cars;
            g_fe_463B18 = rounds;
            for (int i = 0; i < g_fe_463B14; i++)
                g_fe_463B2C[i] = 9;
            if (setup->m_random) {
                for (int i = 0; i < g_fe_463B18; i++)
                    g_tourTracks[i] = PickRandomUnlocked();
                g_menuFlow.SetState(kState_120, 0);
                return;
            }
            for (int i = 0; i < g_fe_463B18; i++)
                g_tourTracks[m_index] = 0;
            g_screenMgr.m_s3304.Start(false, 0, 0, 0);
            m_picking = true;
            m_index = 0;
            break;
        }
        case 3:
            if (m_picking) {
                if (m_index == 0) {
                    g_screenMgr.m_s0B40.Activate();
                    m_picking = false;
                    break;
                }
                m_index--;
                ShowTourRound(m_index);
                return;
            }
            g_menuFlow.SetState(kState_100, 0);
            return;
        }
        break;
    }
}

// FUNCTION: 0x0006b5b0 (NONMATCHING only the call to CSeries::LoadStage 0x2D5B0 differs: the stand-in gets this in ECX, the original EDX (`mov edx,0x4d5210`); every other instruction matches; tried: stand-in shift-count ECX busy x3, ECX loaded first, stage-first orders)
// The front-end state shown while the race screens are up: ENTER opens the pause screen
// (without its slide-in when coming from state +0x400 or +0xA8) and RESULT handles the pause
// menu's choices (restart, quit to the lobby, ...).
void C_vt_003AC118::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 6:
            g_menuFlow.SetState(kState_030, 0);
            break;
        case 8:
            if (*(void **)((char *)g_session + 0x1BC) == (void *)&g_race.series
                && ((CSeries *)&g_race.series)->m_info->kind == 2) {
                ((CSeries *)&g_race.series)->LoadStage(g_race.series.stage);
                break;
            }
            // fall through
        case 7: {
            CTask *task = g_session ? *(CTask **)((char *)g_session + 0x1BC) : 0;
            if (task) {
                task->Slot6();
                break;
            }
            g_race.state = 7;
            g_raceOver = false;
            g_menuFlow.SetState(kState_018, 0);
            break;
        }
        case 11:
            g_frontEndRequest.Func_61E40();
            g_menuFlow.SetState(kState_018, 0);
            g_raceMusicId = 0x94413E09C8514CA1ui64;
            g_race.Set2f0(&g_feLoader);
            if (g_race.IsShowingReplay())
                *((char *)&g_graphicsManager + 0x63) = 1;
            break;
        case 0x4C:
            g_menuFlow.SetState(kState_400, 1);
            return;
        case 0x4D:
            g_menuFlow.SetState(kState_400, 3);
            return;
        }
        if (g_race.feLocalPlayer >= 0)
            g_race.fe2E1E4 = g_race.feLocalPlayer;
        break;

    case FLOW_MSG_ENTER: {
        bool instant = true;
        if (b == (int)&g_menuFlow + 0x400 || b == (int)&g_menuFlow + 0xA8)
            instant = false;
        g_screenMgr.m_s0054.Activate(false, instant);
        break;
    }
    }
}
