// C_vt_003AA0DC: the game's source file of row 459 of config/xcu/header_profiles.csv. Part of ai_001.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "core/conv.h"

static const CgsID kStateDefault = 0xBA38E6DC828A38A1ui64;
static const CgsID kState0F      = 0xBA38E6DCF8C737FFui64;
static const CgsID kState11      = 0xBA38E6DCA6D42A7Fui64;
static const CgsID kState14      = 0xBA38E82B9CC11F7Fui64;
static const CgsID kState16      = 0xBA38E63A96099FBFui64;

class C_vt_003AA0DC : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

// FUNCTION: 0x00168bf0
// Watches the flow's own racer on ENTER (state 8 with m_b80 set), and maps the NOTIFY codes to camera states
// (the inner switch arms are in the game's jump-table order, 0x168CC0).
void C_vt_003AA0DC::OnMessage(int msg, int context, int a, int b)
{
    unsigned code = msg;    // switched on as unsigned (permuter form, kept)
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (code) {
    case STATEMSG_ENTER: {
        flow->m_b80 = 1;
        int racer = flow->m_racer;
        flow->m_b70 = flow->m_b70 = racer;     // matching: the chained store (a single store scores 2: EDX for EAX)
        flow->Func_167CE0(8);
        break;
    }
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0x0F:
            flow->SetState(kState0F, 0);
            break;
        case 0x0E:
            flow->SetState(kStateDefault, 0);
            break;
        case 0x14:
            flow->SetState(kState14, 0);
            break;
        case 0x11:
            flow->SetState(kState11, 0);
            break;
        case 0x16:
            flow->SetState(kState16, b);
            break;
        }
        break;
    }
}
