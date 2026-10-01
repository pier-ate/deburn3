// Shared declarations for the front-end menu-flow states (src/frontend/flow/).
#ifndef FRONTEND_FLOW_H
#define FRONTEND_FLOW_H

#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"

// I01 messages, as far as they are understood.
enum
{
    FLOW_MSG_INIT   = 0,                // sent to every state by CStateMachine::Init
    FLOW_MSG_2      = 2,
    FLOW_MSG_ENTER  = 3,                // b = the state being left (CState *)
    FLOW_MSG_RESULT = 5                 // b = the screen's result code
};

// Menu-flow state ids (64-bit hashes; the source names are unknown). Named after the state's
// member offset in CMenuFlow (table 0x38A8F0).
const unsigned __int64 kState_0C0 = 0x94413FC035B0F871ui64;   // C_vt_003AC12C
const unsigned __int64 kState_138 = 0x94413FD6EF6E02D9ui64;   // C_vt_003AC178
const unsigned __int64 kState_490 = 0x94413FC178615E97ui64;   // C_vt_003AC140

// 0x463C48: parameters for the message screen, filled in by the flow states.
struct CFlowMessage
{
    int   style;                        // +0x0 (per-language)
    int   textId;                       // +0x4
    float value;                        // +0x8
};
extern CFlowMessage g_flowMessage;      // 0x00463C48

extern int g_language;                  // 0x0045B9BC

// Header block H2 (docs/research/xcu-segmentation.md): two per-TU float constants,
// 98.4985 and 123.7237. MERGE ITEM: belongs in the shared H2 header once one exists.
// Initialised from other constants so that, as in the game, each TU gets a dynamically
// initialised copy (0x569208 / 0x5691DC for flow_013).
const float kH2_A_Literal = 98.4985f;
const float kH2_B_Literal = 123.7237f;
const float kH2_A = kH2_A_Literal;
const float kH2_B = kH2_B_Literal;

#endif
