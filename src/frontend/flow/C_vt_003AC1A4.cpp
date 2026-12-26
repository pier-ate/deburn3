// C_vt_003AC1A4: the game's source file of row 171 of config/xcu/header_profiles.csv. Part of flow_018.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/p17_fe.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"
#include "audio/musicplayer.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/vehiclepick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"

// FUNCTION: 0x0006c280
// State at g_menuFlow+0x568. Entering it remembers the state it came from, stops the music (SetMode(0),
// inlined) and shows message 0xF90; a result of 0 or 2 goes on to state 0x528.
void C_vt_003AC1A4::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_2:
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
        case 2:
            g_menuFlow.SetState(kState_528, 0);
            break;
        }
        return;
    case FLOW_MSG_ENTER:
        *(CgsID *)m_data = ((CState *)b)->m_id;
        g_musicPlayer.SetMode(0);
        g_screenMgr.m_s37F8.Show(0xF90, 0, true, 1000.0f);
        return;
    }
}
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"
