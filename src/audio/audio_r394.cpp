// audio_r394. Part of C_vt_003AD188.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "audio/sfxplayer.h"
#include "audio/sound3d.h"
#include "core/rdataconst.h"
#include "audio/ambientaudio.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/assign.h"
#include "core/valuedb.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"            // g_worldTime
#include "vehicle/carentity.h"
#include "game/raceobj.h"
#include "audio/audiogame.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/listener.h"
#include "audio/trackaudio.h"
#include "audio/proximityaudio.h"
#include "camera/enginedsp.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "cg1/cgsid.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "gamemodes/gamemode.h"
#include "audio/musicplayerdata.h"
#include "camera/emitterspec.h"
#include "cg1/audioengine.h"
#include "vehicle/netsnapshot.h"          // g_session
#include "game/eventrequest.h"           // g_tracker
#include "app/feloader.h"                // g_feLoader
#include "gamemodes/modec.h"             // g_localSlotA, g_752D30
#include "frontend/C_vt_003AB4E8.h"      // g_feShowCars
#include "net/netsession_min.h"         // g_menuFlow.m_current, g_netSession

// The file's own constants, in the game's order (row 394 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krListenerLevel     = 1.0f;
const float krListenerMaxHeight = 500.0f;

// Sets the current listener's level and marks it changed. The dirty word is read and written through volatile (m48x, 0x13FA60 2 -> 0): the
// word is then a value of its own, takes its step in the EAX / ECX / EDX rotation in each arm, and the two equal updates are joined only
// after that. A plain `|=` is joined before it (2), as are a bit field, a named copy and a setter; volatile in one arm only 10 / 22.
static __forceinline void SetListenerLevel(float level)
{
    CurrentListener()->m_68 = level;
    *(MATCH_VOLATILE unsigned int *)&CurrentListener()->m_flags70 |= 0x20;
}

// FUNCTION: 0x0013fa60 ?Reset@C_vt_003AD188@@UAE_NH@Z (m48x 2 -> MATCH, 29 builds: the game's rotation has one step more between
// the two listener loads than ours had, and leaves no code for it; see SetListenerLevel.)
// Stops the listener and binds the control to a player (the flow and slot only in network races).
bool C_vt_003AD188::Reset(int player)
{
    CVec3f zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    m_listener->m_velocity = zero;
    m_listener->m_flags6c |= 2;
    m_04 = 0.0f;
    if (*(const unsigned __int64 *)&g_raceState.f0c) {
        m_flow = &g_playerFlows[player];
        m_slot = g_raceState.racerPool[player].progress.slot;
    }
    m_0c = false;
    if (!g_game.IsShowingReplay())
        SetListenerLevel(krListenerLevel);
    else
        SetListenerLevel(0.0f);
    m_18 = 0.0f;
    return true;
}

// The network session's polymorphic part (+0x1B8 of g_session), slot 44 (+0xB0).
// TODO(header): CSnapSession is only a stub.
class CSessionSlots
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43();
    virtual bool IsSet();               // slot 44 (+0xB0)
};

// Camera-flow state ids that drive the listener from the flow's pose.
static const CgsID kFlowIdA = 0xBA38E6DCF8C737FFui64;
static const CgsID kFlowIdB = 0xBA38E82B9CC11F7Fui64;
static const CgsID kFlowIdC = 0xBA38E7C8878337FFui64;
static const CgsID kFlowIdD = 0xBA38E5FB73BF9888ui64;
static const CgsID kFlowIdE = 0xBA38E5FB73BFF1FFui64;
static const CgsID kFlowIdNone = 0x6D6123044330FCCFui64;

// TODO(header): CPlayerFlow's pose, inside m_context (+0x250): the orientation quaternion and the
// position of the flow camera.
#define FLOW_QUAT(f) (*(CQuat *)((char *)(f) + 0x270))
#define FLOW_POS(f)  (*(CVec4 *)((char *)(f) + 0x280))

// FUNCTION: 0x0013fb30 (i3a 16 -> 0 without a source change: the harness bodies of the listener ref's SetUp / SetFront read the vector
// like the game's instead of keeping its address, so the local matrix does not escape. h2h 46 -> 16: `pos += row[1] * 2.0f` written in each arm (VC merges the tails), not a shared
// `fwd` added once after the if. Left: the first arm's matrix copy, [eax+0x30] loaded early and [esp+0x60] stored after the subps;
// 600 generated forms no lower, build/agent_h2h/ls.py. This body scores 0 in the whole-program relink of the h1 snapshot, so the rest is
// the harness context: a sublink with audioengine + vehicle/* gives 15, plus render/radialblur or net/C_vt_003AC6E8 only the g_game
// register is left. `HARNESS-ORDER: drv-first` and a second user of the CVec4 operators in the harness: 16; h1h (no gain, 20 forms): the game skips ECX in the scratch rotation after ToMatrix. AssignRef for the m_0c store 50, m_0c before pos 52, flow as FLOW_POS(m_flow) 51, `m = &local` first 61 / last 70, the matrix by const ref 65, time first 74, an at-vector copy 114; Vec4Sub, a ref, m->row, AssignV and a quat ref are neutral. Only register choices: the game keeps `flow` in EDX and reloads m_flow into EAX after the m_0c store, pushes the operator-=/+= operands through EDX/ECX where we use ECX/EAX, g_session via ECX; needs HARNESS-LINK /d2:"-inlT56 -inlfcsw20" in the driver so the CVec4 operators stay out of line; tried: inline_depth(0) (inlines CMatrix= and *float out of line, worse), forceinline matrix copy, statement order of m_0c/pos, typed session local)
// Places the 3D-audio listener: from the camera flow's pose while it plays a fixed camera, else
// behind the player's car.
void C_vt_003AD188::Update()
{
    CPlayerFlow *flow = m_flow;
    if (!flow || !g_4D538C || !*(const unsigned __int64 *)&g_raceState.f0c)
        return;
    CState *state = flow->m_current;
    CgsID id;
    bool pose = false;
    if (!state) {
        id = kFlowIdNone;
    } else {
        id = state->m_id;
        if (id == kFlowIdA || id == kFlowIdB || id == kFlowIdC)
            pose = true;
        else if (id == kFlowIdD) {
            if (g_game.IsShowingReplay())
                pose = true;
        } else if (id == kFlowIdE)
            pose = true;
    }
    CVec4 pos;
    CMatrix local;
    CMatrix *m;
    float time;
    if (pose || g_752D80) {
        local = FLOW_QUAT(flow).ToMatrix();
        m = &local;
        pos.v = _mm_sub_ps(FLOW_POS(flow).v, local.row[2].v);
        m_0c = true;
        time = m_flow->m_c28;
        if (id == kFlowIdC && ((CSessionSlots *)*(void **)((char *)g_session + 0x1B8))->IsSet()) {
            pos.y = m_18 + pos.y;
            if (krListenerMaxHeight > pos.y)
                m_18 = m_18 + 1.0f;
        }
    } else {
        CCarEntity *car = (CCarEntity *)g_slotCars[m_slot].car;   // TODO(header): CSlotCar vs CCarEntity
        pos = car->GetPosition();
        if (*((char *)car + 0x210)) {
            local = FLOW_QUAT(flow).ToMatrix();
            m = &local;
            pos -= local.row[2];
            pos += local.row[1] * 2.0f;   // 0x3B1688 = 2.0 (was 0.5: esc615 behaviour fix)
        } else {
            m = car->m_matrix;
            pos -= m->row[2];
            pos += m->row[1] * 2.0f;
        }
        m_0c = false;
        time = g_audioTime;
    }
    CListenerRef *ref = (CListenerRef *)this;
    ref->SetUp((const CVec3f *)&m->row[2]);
    ref->SetFront((const CVec3f *)&m->row[1]);
    ref->Update((const CVec3f *)&pos, time);
}
#include "core/startvalue.h"
