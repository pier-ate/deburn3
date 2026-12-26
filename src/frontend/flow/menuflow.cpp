// Front-end menu flow TU (config/tu_split.csv tu 122, 0x64230-0x64490, .CRT$XCU segment 115).
// Owns g_menuFlow, the state machine that drives the front-end menus.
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
#include "core/consts/oldnames.h"
#include "frontend/menuflow.h"

#ifndef B3_MVP
CMenuFlow g_menuFlow;                   // 0x00567170, constructed by this TU's .CRT$XCU segment 115
#else
// MVP boot build (tools/mvplink.py): g_menuFlow stays in the original .data blob. It was a hull: g_netEventSink
// (0x567174 = m_current), g_netEventArg (0x567178 = m_context), g_fe_567820 and g_fe_567822 (m_state630.m_80/m_82)
// were declared globals inside it (all members since esc132). With a src-defined g_menuFlow, SetState updated m_current in src storage while every
// `g_netEventSink->OnEvent(...)` read the never-set blob copy (null), so the per-frame message 4 (gameobj.cpp) and
// the screen result message 5 (CFeFade::Func_636D0) were never delivered (mvp_loop round 5).
// The constructor (our compiled one, as for the src-defined object) runs on the blob storage instead.
#include <new>
static struct SMenuFlowMvpInit
{
    SMenuFlowMvpInit() { new (&g_menuFlow) CMenuFlow; }
} s_menuFlowMvpInit;
#endif

// 0x0038A8F0: state ids (64-bit hashes, names unknown) and where each state lives. One id
// (0x94414018F847A2EA, the state at +0x610) appears twice.
const CStateEntry CMenuFlow::ms_states[] =
{
    { 0x94413FA737AAA797ui64, offsetof(CMenuFlow, m_state018) },
    { 0x94413EDB6B01A028ui64, offsetof(CMenuFlow, m_state030) },
    { 0x94413EE6EE66CE78ui64, offsetof(CMenuFlow, m_state090) },
    { 0x94413F33F6D41B00ui64, offsetof(CMenuFlow, m_state0A8) },
    { 0x94413FC035B0F871ui64, offsetof(CMenuFlow, m_state0C0) },
    { 0x94413CAD86353F29ui64, offsetof(CMenuFlow, m_state0E0) },
    { 0x94413CD3ABD53F29ui64, offsetof(CMenuFlow, m_state100) },
    { 0x9441407ECBC88C0Fui64, offsetof(CMenuFlow, m_state120) },
    { 0x94413FD6EF6E02D9ui64, offsetof(CMenuFlow, m_state138) },
    { 0x94414032DE75847Dui64, offsetof(CMenuFlow, m_state158) },
    { 0x943D84EEB02101E9ui64, offsetof(CMenuFlow, m_state178) },
    { 0x94413E52C3BF9CAAui64, offsetof(CMenuFlow, m_state1A8) },
    { 0x94413E497BA7576Bui64, offsetof(CMenuFlow, m_state1C8) },
    { 0x94413E532FEFE99Eui64, offsetof(CMenuFlow, m_state1E0) },
    { 0x94413EA2F74259FFui64, offsetof(CMenuFlow, m_state1F8) },
    { 0x94413EA3518C496Cui64, offsetof(CMenuFlow, m_state210) },
    { 0x94414082ECC11C0Aui64, offsetof(CMenuFlow, m_state228) },
    { 0x944140403E74F2B0ui64, offsetof(CMenuFlow, m_state240) },
    { 0x94413E0BA2B41647ui64, offsetof(CMenuFlow, m_state260) },
    { 0x94413FC112F8BDA7ui64, offsetof(CMenuFlow, m_state290) },
    { 0x94413FEB5B627369ui64, offsetof(CMenuFlow, m_state2B0) },
    { 0x94413FC15F5A6380ui64, offsetof(CMenuFlow, m_state2C8) },
    { 0x94413FC1552CB98Fui64, offsetof(CMenuFlow, m_state2E8) },
    { 0x94413FC15558865Fui64, offsetof(CMenuFlow, m_state300) },
    { 0x94413FC15F6D9400ui64, offsetof(CMenuFlow, m_state318) },
    { 0x94413FC1552CB1E0ui64, offsetof(CMenuFlow, m_state338) },
    { 0x94413FC155240E48ui64, offsetof(CMenuFlow, m_state350) },
    { 0x94413FC1552437EAui64, offsetof(CMenuFlow, m_state368) },
    { 0x94413FC155243242ui64, offsetof(CMenuFlow, m_state380) },
    { 0x94413FC15523D68Aui64, offsetof(CMenuFlow, m_state398) },
    { 0x94413FC109F9B21Bui64, offsetof(CMenuFlow, m_state3B0) },
    { 0x94413FC165859B62ui64, offsetof(CMenuFlow, m_state3C8) },
    { 0x94413FC165853C68ui64, offsetof(CMenuFlow, m_state3E0) },
    { 0x94413FC165857D40ui64, offsetof(CMenuFlow, m_state400) },
    { 0x94413E09C8DC7ACAui64, offsetof(CMenuFlow, m_state460) },
    { 0x94413FC16D891965ui64, offsetof(CMenuFlow, m_state478) },
    { 0x94413FC178615E97ui64, offsetof(CMenuFlow, m_state490) },
    { 0x94414036C5AD5E97ui64, offsetof(CMenuFlow, m_state4B8) },
    { 0x94413E09C8514CA1ui64, offsetof(CMenuFlow, m_state4D8) },
    { 0x94413E2ECD875C80ui64, offsetof(CMenuFlow, m_state4F0) },
    { 0x94413FA75E03E9D1ui64, offsetof(CMenuFlow, m_state508) },
    { 0x60D6B07214065F27ui64, offsetof(CMenuFlow, m_state528) },
    { 0x94413E2EC6D1AFF5ui64, offsetof(CMenuFlow, m_state548) },
    { 0x944140D320FEDE85ui64, offsetof(CMenuFlow, m_state568) },
    { 0x94414018F8506AFEui64, offsetof(CMenuFlow, m_state590) },
    { 0x94414018F8512871ui64, offsetof(CMenuFlow, m_state5B0) },
    { 0x94414018F847A2EAui64, offsetof(CMenuFlow, m_state610) },
    { 0x94414018F84B7CB7ui64, offsetof(CMenuFlow, m_state5D0) },
    { 0x94414018F84E7822ui64, offsetof(CMenuFlow, m_state5F0) },
    { 0x94414018F847A2EAui64, offsetof(CMenuFlow, m_state610) },
    { 0x94414018F8506BD2ui64, offsetof(CMenuFlow, m_state630) },
    { 0x94413FEA821D8028ui64, offsetof(CMenuFlow, m_state6C0) },
    { 0x9441407F0FDC9797ui64, offsetof(CMenuFlow, m_state6D8) },
    { 0x94413E2F8A91F137ui64, offsetof(CMenuFlow, m_state6F8) },
    { 0x9441401B116D104Fui64, offsetof(CMenuFlow, m_state808) },
    { 0x94413E52D9756028ui64, offsetof(CMenuFlow, m_state830) },
    { 0x94414018F8535FC2ui64, offsetof(CMenuFlow, m_state928) },
    { 0x94413E70BF8E74AFui64, offsetof(CMenuFlow, m_state948) },
    { 0, 0 },
};

// FUNCTION: 0x00064230 ??0CMenuFlow@@
// Only installs the vtables; called from the dynamic initialiser 0x26B320 (this in EAX).
CMenuFlow::CMenuFlow()
{
}

// FUNCTION: 0x00064470
// Slot 0 override: a tail jump to the base. (tools/harness.py does not stop disassembling at a
// tail jmp, so it reports "differs"; it matches with tail-call-aware end detection.)
void CMenuFlow::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    m_968 = 0;
    CStateMachine::Init(context, table, clock);
}

// FUNCTION: 0x00064480
const CStateEntry *CMenuFlow::GetStates()
{
    return ms_states;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// ==== end datadefs ====
