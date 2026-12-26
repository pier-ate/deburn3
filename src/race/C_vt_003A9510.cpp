// C_vt_003A9510: the game's source file of row 453 of config/xcu/header_profiles.csv. Part of race_003.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/inobject.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (NotifyLeader)
#include "gamemodes/statustable_aae48.h"

// TODO(merge): CB3Game +0x2E210 (include/game/raceobj.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0

// Placeholder names for the split-screen mode switch.
struct CModeObject { char pad[4]; };
#define g_activeMode IN_OBJECT(g_game, 0x2e1d0, CModeObject **)  // 0x004D5370
#define g_splitMode IN_OBJECT(g_game, 0x2d5f8, CModeObject *)  // 0x004D4798
#define g_score0 IN_OBJECT(g_world, 0x129d48, int *)  // 0x00738748
#define g_score1 IN_OBJECT(g_world, 0x12ad98, int *)  // 0x00739798

// FUNCTION: 0x00167ec0
// Tells the two flows which player leads in split-screen (flow 0 gets message 0xC alone otherwise).
void NotifyLeader()
{
    if (g_activeMode && g_activeMode == &g_splitMode) {
        int lead = g_score0 <= g_score1;
        ((CStateMachine *)&g_playerFlows[lead])->Notify(0xC, 0);
        ((CStateMachine *)&g_playerFlows[lead != 1])->Notify(0xE, 0);
        g_graphicsManager.SetView(lead);    // 0x2F380 (this=EDI, lead on the stack, ret 4)
        return;
    }
    ((CStateMachine *)&g_playerFlows[0])->Notify(0xC, 0);
}
extern CB3World g_world;                  // 0x0060EA00
#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_statusTable.mode
#include "core/vec4.h"
#include <string.h>
extern bool          g_raceAfterClip; // 0x0047A130 the after clip loaded
#include "camera/flowblend.h"           // C_vt_003AA118::Start 0x15B690

// The racing state of a player flow (vtable 0x003A9510, installed by 0x15900 at owner+0x200). Its
// notifications move the flow into the crash / takedown / finish presentation states (CStateMachine::SetState
// with the state ids below); as a trap the flow stayed in the race state at a crash and the crash HUD's
// reason bar never faded in (mvploop72).
class C_vt_003A9510 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

template <class T> static inline T &FlowAt(int base, int off) { return *(T *)((char *)base + off); }

// Re-arms the flow's part state (CPlayerFlow+0x18): clears its counters and clocks and marks it live (+0x33).
static inline void FlowPartArm(CPlayerFlowPart *part)
{
    int p = (int)part;
    FlowAt<int>(p, 0x20) = 0;
    FlowAt<int>(p, 0x2C) = 0;
    FlowAt<char>(p, 0x30) = 0;
    FlowAt<char>(p, 0x31) = 0;
    FlowAt<float>(p, 0x18) = 0.0f;
    FlowAt<float>(p, 0x1C) = 0.0f;
    part->m_33 = true;
}

// FUNCTION: 0x00167f50
void C_vt_003A9510::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    CStateMachine *sm = (CStateMachine *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        FlowPartArm(&flow->m_part);
        g_flowRecords[flow->m_index].Begin((CFlowCar *)b);
        return;
    case STATEMSG_UPDATE:
        if (FlowAt<char>(context, 0x4B))
            ((CFlowPartState *)&flow->m_part)->Update(g_raceFrameTime);
        return;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0xE:
            sm->SetState(0xBA38E6DC828A38A1ui64, 0);
            return;
        case 0x11:
            sm->SetState(0xBA38E6DCA6D42A7Fui64, 0);
            return;
        case 0x12:
            sm->SetState(0xBA38E7C8878337FFui64, 0);
            return;
        case 0x14:
            sm->SetState(0xBA38E82B9CC11F7Fui64, 0);
            return;
        case 0x16:
            sm->SetState(0xBA38E63A96099FBFui64, b);
            return;
        case 0xC:
            if (g_raceAfterClip) {
                flow->Func_167CE0(0xD);
                flow->m_part.Reset();
            }
            return;
        case 0xF:
            sm->SetState(0xBA38E6DCF8C737FFui64, b);
            return;
        case 0x19:
            ((CFlowPartState *)&flow->m_part)->Start(true);
            return;
        case 6:
            ((C_vt_003AA118 *)((char *)context + 0x500))->Start(0, 1);
            return;
        }
        return;
    case STATEMSG_LEAVE:
        FlowAt<int>(context, 0xC20) = 0;
        FlowAt<int>(context, 0xC24) = 0;
        flow->m_part.Reset();
        g_flowRecords[flow->m_index].Clear();
        return;
    }
}
#include "game/raceobj.h"       // g_paused (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/players.h"         // C_vt_003A9514::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target
extern bool g_raceAfterClip;
