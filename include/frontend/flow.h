// Shared declarations for the front-end menu-flow states (src/frontend/flow/).
#ifndef FRONTEND_FLOW_H
#define FRONTEND_FLOW_H

#include "core/inobject.h"
#include "game/raceobj.h"             // feLocalPlayer, fe2E1E4

#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"

// I01 messages (EStateMsg in cg1/statemachine.h), under the flow states' names.
enum
{
    FLOW_MSG_INIT   = STATEMSG_INIT,    // sent to every state by CStateMachine::Init
    FLOW_MSG_2      = STATEMSG_LEAVE,   // a = the next state
    FLOW_MSG_ENTER  = STATEMSG_ENTER,   // b = the state being left (CState *)
    FLOW_MSG_RESULT = STATEMSG_NOTIFY   // b = the screen's result code
};

// Menu-flow state ids (64-bit hashes; the source names are unknown). Named after the state's
// member offset in CMenuFlow (table 0x38A8F0; the id of +0x610 is listed twice there).
const unsigned __int64 kState_018 = 0x94413FA737AAA797ui64;   // C_vt_003AC160
const unsigned __int64 kState_030 = 0x94413EDB6B01A028ui64;   // C_vt_003AC148
const unsigned __int64 kState_090 = 0x94413EE6EE66CE78ui64;   // C_vt_003AC118
const unsigned __int64 kState_0A8 = 0x94413F33F6D41B00ui64;   // C_vt_003AC100
const unsigned __int64 kState_0C0 = 0x94413FC035B0F871ui64;   // C_vt_003AC12C
const unsigned __int64 kState_0E0 = 0x94413CAD86353F29ui64;   // C_vt_003AC1F0
const unsigned __int64 kState_100 = 0x94413CD3ABD53F29ui64;   // C_vt_003AC1D4
const unsigned __int64 kState_120 = 0x9441407ECBC88C0Fui64;   // C_vt_003AC1B8
const unsigned __int64 kState_138 = 0x94413FD6EF6E02D9ui64;   // C_vt_003AC178
const unsigned __int64 kState_158 = 0x94414032DE75847Dui64;   // C_vt_003AC16C
const unsigned __int64 kState_178 = 0x943D84EEB02101E9ui64;   // C_vt_003AC150
const unsigned __int64 kState_1A8 = 0x94413E52C3BF9CAAui64;   // C_vt_003AC13C
const unsigned __int64 kState_1C8 = 0x94413E497BA7576Bui64;   // C_vt_003AC124
const unsigned __int64 kState_1E0 = 0x94413E532FEFE99Eui64;   // C_vt_003AC110
const unsigned __int64 kState_1F8 = 0x94413EA2F74259FFui64;   // C_vt_003AC1FC
const unsigned __int64 kState_210 = 0x94413EA3518C496Cui64;   // C_vt_003AC1E8
const unsigned __int64 kState_228 = 0x94414082ECC11C0Aui64;   // C_vt_003AC1D8
const unsigned __int64 kState_240 = 0x944140403E74F2B0ui64;   // C_vt_003AC1C4
const unsigned __int64 kState_260 = 0x94413E0BA2B41647ui64;   // C_vt_003AC15C
const unsigned __int64 kState_290 = 0x94413FC112F8BDA7ui64;   // C_vt_003AC11C
const unsigned __int64 kState_2B0 = 0x94413FEB5B627369ui64;   // C_vt_003AC104
const unsigned __int64 kState_2C8 = 0x94413FC15F5A6380ui64;   // C_vt_003AC1F4
const unsigned __int64 kState_2E8 = 0x94413FC1552CB98Fui64;   // C_vt_003AC1D0
const unsigned __int64 kState_300 = 0x94413FC15558865Fui64;   // C_vt_003AC1BC
const unsigned __int64 kState_318 = 0x94413FC15F6D9400ui64;   // C_vt_003AC138
const unsigned __int64 kState_338 = 0x94413FC1552CB1E0ui64;   // C_vt_003AC114
const unsigned __int64 kState_350 = 0x94413FC155240E48ui64;   // C_vt_003AC200
const unsigned __int64 kState_368 = 0x94413FC1552437EAui64;   // C_vt_003AC1EC
const unsigned __int64 kState_380 = 0x94413FC155243242ui64;   // C_vt_003AC1DC
const unsigned __int64 kState_398 = 0x94413FC15523D68Aui64;   // C_vt_003AC1C0
const unsigned __int64 kState_3B0 = 0x94413FC109F9B21Bui64;   // C_vt_003AC134
const unsigned __int64 kState_3C8 = 0x94413FC165859B62ui64;   // C_vt_003AC1AC
const unsigned __int64 kState_3E0 = 0x94413FC165853C68ui64;   // C_vt_003AC184
const unsigned __int64 kState_400 = 0x94413FC165857D40ui64;   // C_vt_003AC174
const unsigned __int64 kState_460 = 0x94413E09C8DC7ACAui64;   // C_vt_003AC168
const unsigned __int64 kState_478 = 0x94413FC16D891965ui64;   // C_vt_003AC158
const unsigned __int64 kState_490 = 0x94413FC178615E97ui64;   // C_vt_003AC140
const unsigned __int64 kState_4B8 = 0x94414036C5AD5E97ui64;   // C_vt_003AC120
const unsigned __int64 kState_4D8 = 0x94413E09C8514CA1ui64;   // C_vt_003AC10C
const unsigned __int64 kState_4F0 = 0x94413E2ECD875C80ui64;   // C_vt_003AC1F8
const unsigned __int64 kState_508 = 0x94413FA75E03E9D1ui64;   // C_vt_003AC1E0
const unsigned __int64 kState_528 = 0x60D6B07214065F27ui64;   // C_vt_003AC1C8
const unsigned __int64 kState_548 = 0x94413E2EC6D1AFF5ui64;   // C_vt_003AC1B4
const unsigned __int64 kState_568 = 0x944140D320FEDE85ui64;   // C_vt_003AC1A4
const unsigned __int64 kState_590 = 0x94414018F8506AFEui64;   // C_vt_003AC1E4
const unsigned __int64 kState_5B0 = 0x94414018F8512871ui64;   // C_vt_003AC164
const unsigned __int64 kState_610 = 0x94414018F847A2EAui64;   // C_vt_003AC17C
const unsigned __int64 kState_5D0 = 0x94414018F84B7CB7ui64;   // C_vt_003AC1A8
const unsigned __int64 kState_5F0 = 0x94414018F84E7822ui64;   // C_vt_003AC144
const unsigned __int64 kState_630 = 0x94414018F8506BD2ui64;   // C_vt_003AC170
const unsigned __int64 kState_6C0 = 0x94413FEA821D8028ui64;   // C_vt_003AC128
const unsigned __int64 kState_6D8 = 0x9441407F0FDC9797ui64;   // C_vt_003AC108
const unsigned __int64 kState_6F8 = 0x94413E2F8A91F137ui64;   // C_vt_003AC1CC
const unsigned __int64 kState_808 = 0x9441401B116D104Fui64;   // C_vt_003AC180
const unsigned __int64 kState_830 = 0x94413E52D9756028ui64;   // C_vt_003AC154
const unsigned __int64 kState_928 = 0x94414018F8535FC2ui64;   // C_vt_003AC130
const unsigned __int64 kState_948 = 0x94413E70BF8E74AFui64;   // C_vt_003AC1B0

// 0x463C48: parameters for the message screen, filled in by the flow states.
struct CFlowMessage
{
    int   style;                        // +0x0 (per-language)
    int   textId;                       // +0x4
    float value;                        // +0x8
};
#define g_flowMessage IN_OBJECT(g_eventRequest, 0x158, CFlowMessage *)  // 0x00463C48

extern int g_language;                  // 0x0045B9BC
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_fe_463AF0 IN_OBJECT(g_eventRequest, 0, int *)  // 0x00463AF0 (3 = the race ended with a result to show?)

// CStateMachine::Update (0x15570, vtable slot 2) as the flow states inline it on g_saveFlow.
// MERGE ITEM (cg1/statemachine.h owner): define Update inline in CStateMachine instead.
inline void UpdateStateMachine(CStateMachine *sm)
{
    if (sm->m_current)
        sm->m_current->OnMessage(STATEMSG_UPDATE, sm->m_context, 0, 0);
}

// Two CB3Game fields the flow states poll (g_game+0x2E1DC/+0x2E1E4; -1 = none).
// MERGE ITEM: members of CB3Game (include/game/raceobj.h).
// They are CB3Game::feLocalPlayer and CB3Game::fe2E1E4 (were g_fe_4D537C/g_fe_4D5384).

// kH2_A/kH2_B are header block H2 (include/core/hconst/h2.h); each TU includes its blocks.

#endif
