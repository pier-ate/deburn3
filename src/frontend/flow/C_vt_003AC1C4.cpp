// C_vt_003AC1C4: the game's source file of row 167 of config/xcu/header_profiles.csv. Part of flow_018.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/oldnames.h"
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
// The screen-code sequences of C_vt_003AC1C4 (.rdata, each ends with 3).
static const unsigned char kSeq4EC[] = { 0, 3, 0, 0 };          // 0x0038D4EC
static const unsigned char kSeq4F0[] = { 0, 1, 2, 3 };          // 0x0038D4F0
static const unsigned char kSeq4F4[] = { 0, 1, 3, 0 };          // 0x0038D4F4
static const unsigned char kSeq4F8[] = { 0, 3, 0, 0 };          // 0x0038D4F8
static const unsigned char kSeq4FC[] = { 0, 2, 3, 0 };          // 0x0038D4FC
static const unsigned char kSeq500[] = { 1, 2, 3, 0 };          // 0x0038D500
static const unsigned char kSeq504[] = { 1, 0, 3, 0 };          // 0x0038D504
static const unsigned char kSeq508[] = { 0, 3, 0, 0 };          // 0x0038D508

// FUNCTION: 0x0006b7a0
// Shows the message screen for `code`; the text id follows the code and two flags.
void FlowStepA(CFlowSel1C4 *self, int code)
{
    self->m_1c = true;
    int textId;
    switch (code) {
    case 11:
        if (g_frontEndRequest.m_grandPrix)
            textId = 0xB1D;
        else
            textId = g_frontEndRequest.m_online ? 0x137 : 0x138;
        break;
    default:
        textId = g_frontEndRequest.m_grandPrix ? 0xB1C : 0xB1E;
        break;
    case 8:
        textId = g_frontEndRequest.m_grandPrix ? 0xB1C : 0xB1E;
        break;
    case 7:
        textId = 0x13C;
        break;
    }
    Screen0D78().Show(code, textId);
}

// FUNCTION: 0x0006b830
void __stdcall FlowStepB(CFlowSel1C4 *self, bool a, signed char code)
{
    self->m_1c = false;
    switch (code) {
    case 0:
        View(&g_screenMgr.m_s0D28)->Func_87B40((const unsigned short *)g_fe_467730, a);
        return;
    case 1:
        View(&g_screenMgr.m_s0D28)->Func_87AD0((const unsigned short *)g_fe_467730, a);
        return;
    case 2:
        View(&g_screenMgr.m_s0D28)->Func_87BA0(a, (const unsigned short *)g_fe_467730);
        return;
    }
    if (g_frontEndRequest.m_crashParty) {
        ((CTask *)*(void **)((char *)g_session + 0x1BC))->Slot5();
        return;
    }
    if (g_frontEndRequest.m_grandPrix && g_frontEndRequest.m_moreRounds) {
        ((CSeries *)&g_game.series)->CSeries::Slot5();
        return;
    }
    g_menuFlow.SetState(kState_018, 0);
    g_raceMusicId = 0x94413E09C8514CA1ui64;
    if (g_game.mode == 5) {
        g_game.thing = &g_frontEnd;
        g_game.state = 6;
    }
}

// The end of a sequence: the running task's slot 6 if there is one, else back to the state at +0x18.
static __forceinline void FlowEndSequence()
{
    if (g_session) {
        CTask *task = *(CTask **)((char *)g_session + 0x1BC);
        if (task) {
            task->Slot6();
            return;
        }
    }
    g_menuFlow.SetState(kState_018, 0);
    g_game.state = 7;
    g_raceOver = false;
}

// FUNCTION: 0x0006b920 ?OnMessage@C_vt_003AC1C4@@UAEXHHHH@Z
// h10c 36 -> 0: only the driver was wrong (g_frontEndRequest.m_crashParty, a field of the event request block, did not escape, so its load
// passed the stores to m_18 / m_1c). Older history (h9c, 290 -> 36: the end-of-sequence code and the FlowStepB tail are written in both switches and merged by VC; `break` (not `return`) after the last statement of each case decides that the first copy is kept (276 -> 51); `list->pos--` on the member; one `fromMessage = true` after the inner if chain (51 -> 36). Left: ENTER's `cmp [ebp+0x10],K` is split into a load and a compare in ours; 21 spellings of that compare tried. Before that, 290 (esc327, was 310): the game has the case-7 end-of-sequence code and the case-3/4 FlowStepB tail once each (non-1c case 8 `m_1c = 1; jmp` into the former, non-1c case 3 jumps into the latter after its `movzx ecx,[pos]` with ecx = pos): two gotos with a shared pos local give exactly that code, but ours places both labelled blocks after the non-1c case 8 (its goto becomes the fallthrough) instead of in the m_1c switch; case 2 is ONE FlowStepB call on a char local set in both arms (the compiler tail-duplicates the call; the char phi lives in [esp+0xc], hence `mov byte [esp+0xc],cl; mov edx,[esp+0xc]; push edx`), now all rows equal. Tried: the 1-byte struct param (stack copy right, but temporaries built in the arg slot: 341), `b = 7; break` into one shared switch (no jump threading: 399), non-1c switch first with the labels in the else (404), inline helper twice, goto endSequence alone. Left also: the ENTER block's `cmp [ebp+0x10],K` / `mov cl,1` scheduling)
// State at g_menuFlow+0x240 (the message/choice screens): runs a sequence of screen codes, stepping
// through it with the screen results.
void C_vt_003AC1C4::OnMessage(int msg, int a, int b, int c)
{
    CFlowSel1C4 *self = (CFlowSel1C4 *)this;
    CFeListPos *list = (CFeListPos *)g_fe_467730;
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (m_1c) {
            switch (b) {
            case 11:
                g_menuFlow.SetState(kState_018, 0);
                g_raceMusicId = 0x94413E09C8514CA1ui64;
                g_game.Set2f0(&g_frontEnd);
                break;
            case 8:
                if (g_frontEndRequest.m_grandPrix) {
                    ((CSeries *)&g_game.series)->Restart(true);
                    return;
                }
                // fall through
            case 7:
                FlowEndSequence();
                break;
            case 3:
            case 4:
                FlowStepB(self, false, m_18[list->pos]);
                break;
            }
        } else {
            switch (b) {
            case 2:
            {
                signed char code;
                if (list->Next())
                    code = m_18[list->pos];
                else
                    code = 3;
                FlowStepB(self, false, code);
                break;
            }
            case 7:
            case 11:
                FlowStepA(self, b);
                break;
            case 8:
                if (g_game.IsShowingReplay() && !g_fe_5A3759) {
                    m_1c = true;
                    FlowEndSequence();
                    return;
                }
                FlowStepA(self, b);
                break;
            case 3:
                if (list->pos != 0) {
                    list->pos--;
                } else if (g_frontEndRequest.m_D4) {
                    g_menuFlow.SetState(kState_228, 0);
                    return;
                }
                FlowStepB(self, false, m_18[list->pos]);
                break;
            }
        }
        return;
    case FLOW_MSG_ENTER: {
        bool fromMessage = b == (int)((char *)&g_menuFlow + 0x228);
        m_18 = 0;
        m_1c = false;
        if (g_frontEndRequest.m_crashParty) {
            if (!g_frontEndRequest.m_moreRounds)
                m_18 = kSeq4F0;
            else if (g_frontEndRequest.m_DA)
                m_18 = kSeq4F4;
            else
                m_18 = kSeq4EC;
            fromMessage = true;
        } else if (g_frontEndRequest.m_teams) {
            m_18 = kSeq4F8;
        } else if (g_frontEndRequest.m_twoPlayers) {
            m_18 = kSeq4FC;
        } else if (g_frontEndRequest.m_grandPrix) {
            if (g_frontEndRequest.m_moreRounds)
                m_18 = kSeq500;
            else
                m_18 = kSeq504;
        } else {
            m_18 = kSeq508;
        }
        int n = 0;
        while (m_18[n] != 3)
            n++;
        list->count = n;
        list->pos = 0;
        FlowStepB(self, fromMessage, m_18[0]);
        return;
    }
    case STATEMSG_INIT:
        m_18 = 0;
        m_1c = false;
        return;
    }
}
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
unsigned short *g_fe_467730[2];                          // 0x00467730
