// Menu-flow handlers of the TU config/tu_split.csv tu 158 (0x6B380-0x6B7A0, .CRT$XCU segment 151:
// headers H1 H2 H3 H5 H4 H6 H7). Only C_vt_003AC118::OnMessage (+0x90) is decompiled so far.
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
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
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
#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64

#include "frontend/toursetup.h"
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_fe_463C63 IN_OBJECT(g_eventRequest, 0x173, bool *)  // 0x00463C63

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
    const unsigned *id = (const unsigned *)&g_tourSetup.tracks[index];
    g_screenMgr.m_s3304.Start(false, index, id[0], id[1]);
}

// FUNCTION: 0x0006b380 ?OnMessage@C_vt_003AC16C@@UAEXHHHH@Z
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
                g_tourSetup.tracks[m_index] = GetPickedVehicle((SVehiclePick *)&g_screenMgr.m_s3304);
                m_index++;
                if (m_index < g_tourSetup.rounds) {
                    ShowTourRound(m_index);
                    return;
                }
                g_menuFlow.SetState(kState_120, 0);
                return;
            }
            g_tourSetup.cars = setup->m_0c;
            g_tourSetup.rounds = setup->m_0d;
            g_fe_463C63 = setup->m_08 == 0;
            g_tourPairs = setup->m_04 != 0;
            for (int i = 0; i < g_tourSetup.cars; i++)
                g_tourSetup.cls[i] = 9;
            if (setup->m_random) {
                for (int i = 0; i < g_tourSetup.rounds; i++)
                    g_tourSetup.tracks[i] = PickRandomUnlocked();
                g_menuFlow.SetState(kState_120, 0);
                return;
            }
            for (int i = 0; i < g_tourSetup.rounds; i++)
                g_tourSetup.tracks[m_index] = 0;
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
