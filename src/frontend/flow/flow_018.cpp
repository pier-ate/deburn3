// Menu-flow helpers of the states C_vt_003AC1C4 (+0x240) / C_vt_003AC1D4 (+0x100) and the OnMessage
// of C_vt_003AC1D8 (+0x228) / C_vt_003AC1C8 (+0x528) (config/tu_split.csv, 0x6B7A0-0x6C920).
// 0x6B920 (C_vt_003AC1C4::OnMessage) and 0x6C410 (C_vt_003AC1D4::OnMessage) are not decompiled yet.
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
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

// Placeholder front-end globals (.data; owners elsewhere).
extern int g_fe_463B08;                 // 0x00463B08
extern int g_fe_463C3C;                 // 0x00463C3C (g_tourEvent + 0xC)
#define g_fe_55C44C IN_OBJECT(g_screenMgr, 0x30bc, int (*)[4])  // 0x0055C44C
#define g_fe_559F70 IN_OBJECT(g_screenMgr, 0xbe0, int (*)[5])  // 0x00559F70
#define g_fe_559F88 IN_OBJECT(g_screenMgr, 0xbf8, bool *)  // 0x00559F88
#define g_fe_55C468 IN_OBJECT(g_screenMgr, 0x30d8, int *)  // 0x0055C468
#define g_fe_55BDA0 IN_OBJECT(g_screenMgr, 0x2a10, unsigned (*)[5])  // 0x0055BDA0 saved tour pick: track lo/hi, event lo/hi, +0x10
bool __stdcall NameEntryActivate(void *screen);   // 0x7A4F0 (screens_013.cpp)
void __stdcall NameEntryActivateFlow(CFlowSel1D4 *self);   // 0x6C700 (below)
extern bool g_fe_463D4C;                // 0x00463D4C
extern bool g_fe_463D52;                // 0x00463D52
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
        if (g_fe_463D49)
            textId = 0xB1D;
        else
            textId = g_fe_463D4E ? 0x137 : 0x138;
        break;
    default:
        textId = g_fe_463D49 ? 0xB1C : 0xB1E;
        break;
    case 8:
        textId = g_fe_463D49 ? 0xB1C : 0xB1E;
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
    if (g_fe_463D4F) {
        ((CTask *)*(void **)((char *)g_session + 0x1BC))->Slot5();
        return;
    }
    if (g_fe_463D49 && g_fe_463D4A) {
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
// h10c 36 -> 0: only the driver was wrong (g_fe_463D4F, a field of the event request block, did not escape, so its load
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
                if (g_fe_463D49) {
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
                } else if (g_fe_463D4C) {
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
        if (g_fe_463D4F) {
            if (!g_fe_463D4A)
                m_18 = kSeq4F0;
            else if (g_fe_463D52)
                m_18 = kSeq4F4;
            else
                m_18 = kSeq4EC;
            fromMessage = true;
        } else if (g_fe_463D51) {
            m_18 = kSeq4F8;
        } else if (g_fe_463D4D) {
            m_18 = kSeq4FC;
        } else if (g_fe_463D49) {
            if (g_fe_463D4A)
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

// FUNCTION: 0x0006c180
void C_vt_003AC1D8::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        ScreenRefresh(false, &g_screenMgr.m_s0D1C);
        return;
    case STATEMSG_UPDATE:
        if (g_feFlag_55927D) {
            if (g_feCurrentScreen)
                g_feFade.Reset();
            g_fe_463AF0 = 3;
            g_menuFlow.SetState(kState_018, 0);
        }
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 2:
            g_menuFlow.SetState(kState_240, 0);
            break;
        }
        return;
    }
}

// FUNCTION: 0x0006c210
void C_vt_003AC1C8::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        *(float *)m_data = g_audioTime;
        Func_8D790(&g_screenMgr.m_s31E4);
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            g_menuFlow.SetState(kState_0C0, 0);
            break;
        case 5:
            g_menuFlow.SetState(kState_568, 0);
            break;
        }
        return;
    }
}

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

void FlowStepDEnter(CFlowSel1D4 *self);   // FlowStepD's twin, below

// FUNCTION: 0x0006c410 ?OnMessage@C_vt_003AC1D4@@UAEXHHHH@Z
// i3s 17 -> MATCH: f38l's / f42l's twin form applied (ENTER calls an equal second function, folded by the linker).
// Older notes: block layout, best 17 (esc254 from ddc: `if (c != 3) {..} else ..` ENTER form + `case 0x19: return` 45 -> 23, real-shaped ReleasePlayer stand-in in flow_018.drv.cpp 23 -> 17): the game keeps a separate FlowStepD copy for result 3 m_18 0/2 (result 0 jumps to it); ours cross-jumps it into the ENTER path's FlowStepD tail; tried before: return-per-arm vs break-per-arm, case orders, per-branch 463C3C stores, CONV_ALIGN_NEED, esc44 forceinline wrapper on ReleasePlayer; esc291: the game's ENTER arm (`cmp c,3; je` to the shared FlowStepC block) is the last block with its own FlowStepD + epilogue, the result-0/result-3 FlowStepD share one block at 0x6C5EE; ours tail-merges all three: ENTER with `return` after FlowStepD, FlowStepD((CFlowSel1D4 *)this) in ENTER, result-3 case 0/2 `return` (all 17), `if (c == 3) { FlowStepC; break; }` first (39))
// f7d (17, unchanged): the three FlowStepD tails are all cross-jumped in ours (one copy, in the ENTER block); the game
// merges only result 0 / result 3 (copy at 0x6C5EE) and keeps ENTER's. Also 17: ENTER through a `static __forceinline`
// helper, a second `me` pointer for ENTER's FlowStepD, result 3's case 1 before cases 0/2, `return` in every result-0/3
// arm; an `if (msg == ENTER) {..; return;}` ahead of the switch 244.
// f38l (17, source unchanged): the merge is decided on the callee SYMBOL. The four `FlowStepC; epilogue` tails are
// not merged on either side, so identical machine code is not what merges; ours merges the three FlowStepD calls in
// every return / break combination (8 more forms, all 17; result 0 falling through into result 3's switch: same code).
// With ENTER calling a second function (a full copy of FlowStepD, which the harness link folds as /OPT:ICF does) and
// result 0's `case 0: FlowStepD(self); return;` the function scores 0 and nothing else in the TU changes
// (build/agent_f38l/s6c410_c.py k1; a twin with another body: instructions agree, 2). So the game most likely had two
// identical step functions folded at 0x6C720 (its only two callers are in this function). Not applied: a second
// definition for one address needs the coordinator's decision.
// f42l (17, source unchanged; the twin form is ready in build/agent_f42l/flow_018_twin.cpp): f38l's twin has two
// landed precedents in the sibling flow TUs (FlowState130_PromptResult2 0x6F0C0, FlowState164_Mode4 0x6EBA0). With
// FlowStepDEnter (FlowStepD's body written a second time) called from ENTER and `return` after result 0's call the
// harness scores 17 -> MATCH with 0 lost in the TU, and the link 17 -> 2 (`orig 0x6C720 -> two of ours` without
// /OPT:ICF, the precedents' state). Not landed: every relink with it (twin after FlowStepD, in front of it, last
// in the TU) flips CXNetLink::UpdateUsers 0x1B64E0 (cg1/online, lowprio; two independent loads swapped, the known
// link-order flipper of esc73 / f41b), which the batch's "relink loses 0" rule does not allow. A shared
// `static __forceinline` body under two wrappers also matches in the harness but leaves a third copy in the link.
// State at g_menuFlow+0x100 (the four/five-item mode menu): entering it refills the menu (or
// goes on at once when c is 3); results come from the menu and the name-entry keyboard.
void C_vt_003AC1D4::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();                  // the game's frame is realigned (`and esp,-8`), as C_vt_003AC1F0
    CFlowSel1D4 *self = (CFlowSel1D4 *)this;
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (c != 3) {
            g_game.input.ReleasePlayer(1);
            FlowStepDEnter(self);
        } else {
            FlowStepC(self);
        }
        break;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
            switch (self->m_18) {
            case 0:
                FlowStepD(self);
                return;
            case 2:
                if (g_fe_463AFC == 2 || g_fe_463AFC == 3) {
                    CgsID event = GetPickedVehicle((const SVehiclePick *)&g_screenMgr.m_s3304);
                    g_tourTrack = GetEventTrack(event);
                    g_tourEvent = event;
                    g_fe_463B08 = 0;
                    g_fe_463C3C = 0;
                } else {
                    ((unsigned *)&g_tourTrack)[0] = g_fe_55BDA0[0];
                    ((unsigned *)&g_tourTrack)[1] = g_fe_55BDA0[1];
                    ((unsigned *)&g_tourEvent)[0] = g_fe_55BDA0[2];
                    ((unsigned *)&g_tourEvent)[1] = g_fe_55BDA0[3];
                    g_fe_463B08 = g_fe_55BDA0[4];
                    g_fe_463C3C = 0;
                }
                g_tourSetup.index = 0;
                g_tourSetup.cls[0] = 9;
                g_tourSetup.cls[1] = 9;
                g_menuFlow.SetState(kState_120, 0);
                break;
            case 1:
                g_game.input.m_b3b[0] = 1;
                g_onlineActivePlayer = (signed char)c;
                g_netComms.SetVoicePort(c);
                switch (g_fe_55C468) {
                case 1:
                    g_fe_463AFC = 1;
                    break;
                case 2:
                    g_fe_463AFC = 2;
                    g_tourSetup.cars = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case 3:
                    g_fe_463AFC = 3;
                    g_tourSetup.cars = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case 4:
                    g_fe_463AFC = 4;
                    break;
                default:
                    g_fe_463AFC = 0;
                    break;
                }
                FlowStepC(self);
                break;
            }
            break;
        case 3:
            switch (self->m_18) {
            case 0:
            case 2:
                FlowStepD(self);
                break;
            case 1:
                g_menuFlow.SetState(kState_0C0, 0);
                break;
            }
            break;
        case 0x19:
            return;
        case 0x1b:
            if (self->m_18 == 0)
                g_screenMgr.m_s3194.StoreName();
            break;
        case 0x1a:
            if (self->m_18 == 0)
                g_screenMgr.m_s3194.HideKeyboard();
            break;
        case 0x3e:
            NameEntryActivateFlow(self);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006c700
// Makes the name-entry screen (g_screenMgr+0x3194) current, then clears the flow state's mode byte.
void __stdcall NameEntryActivateFlow(CFlowSel1D4 *self)
{
    NameEntryActivate(&g_screenMgr.m_s3194);
    self->m_18 = 0;
}

// FUNCTION: 0x0006c720
// Clears the tour pick and refills the five-item screen C_vt_003ABE2C (g_screenMgr+0x30D0) for the
// current front-end mode, then opens it (self=EAX; the call to Activate is a tail jump).
void FlowStepD(CFlowSel1D4 *self)
{
    self->m_18 = 1;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_fe_463B08 = 4;
    g_fe_463C3C = 0;
    g_fe_55C44C[0] = 0;
    g_fe_55C44C[1] = 0;
    g_fe_55C44C[2] = 0;
    g_fe_55C44C[3] = 4;
    C_vt_003ABE2C *s = &g_screenMgr.m_s30D0;
    s->Reset();
    g_fe_559F70[0] = 0;
    g_fe_559F70[1] = 0;
    g_fe_559F70[2] = 2;
    g_fe_559F70[3] = 1;
    g_fe_559F70[4] = 0;
    g_fe_559F88 = true;
    s->m_count = 5;
    s->m_titleId = 0x149;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysEnabled[0] = false;
    s->m_multiOnly[0] = true;
    s->m_textIds[1] = 0x14B;
    s->m_alwaysEnabled[1] = false;
    s->m_multiOnly[1] = true;
    s->m_textIds[2] = 0x14D;
    s->m_alwaysEnabled[2] = false;
    s->m_multiOnly[2] = true;
    s->m_textIds[3] = 0x14E;
    s->m_alwaysEnabled[3] = false;
    s->m_multiOnly[3] = true;
    s->m_textIds[4] = 0x14F;
    s->m_alwaysEnabled[4] = false;
    s->m_multiOnly[4] = false;
    switch (g_fe_463AFC) {
    case 1:
        s->m_cursor = 1;
        s->Activate();
        break;
    case 2:
        s->m_cursor = 2;
        s->Activate();
        break;
    case 3:
        s->m_cursor = 3;
        s->Activate();
        break;
    case 4:
        s->m_cursor = 4;
        s->Activate();
        break;
    default:
        s->m_cursor = 0;
        s->Activate();
        break;
    }
}

// The same body as FlowStepD, called on FLOW_MSG_ENTER only: the linker's identical-COMDAT folding gives both the
// address 0x6C720 (as FlowState130_PromptResult2 0x6F0C0 and FlowState164_Mode4 0x6EBA0). Keep the two bodies identical.
void FlowStepDEnter(CFlowSel1D4 *self)
{
    self->m_18 = 1;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_fe_463B08 = 4;
    g_fe_463C3C = 0;
    g_fe_55C44C[0] = 0;
    g_fe_55C44C[1] = 0;
    g_fe_55C44C[2] = 0;
    g_fe_55C44C[3] = 4;
    C_vt_003ABE2C *s = &g_screenMgr.m_s30D0;
    s->Reset();
    g_fe_559F70[0] = 0;
    g_fe_559F70[1] = 0;
    g_fe_559F70[2] = 2;
    g_fe_559F70[3] = 1;
    g_fe_559F70[4] = 0;
    g_fe_559F88 = true;
    s->m_count = 5;
    s->m_titleId = 0x149;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysEnabled[0] = false;
    s->m_multiOnly[0] = true;
    s->m_textIds[1] = 0x14B;
    s->m_alwaysEnabled[1] = false;
    s->m_multiOnly[1] = true;
    s->m_textIds[2] = 0x14D;
    s->m_alwaysEnabled[2] = false;
    s->m_multiOnly[2] = true;
    s->m_textIds[3] = 0x14E;
    s->m_alwaysEnabled[3] = false;
    s->m_multiOnly[3] = true;
    s->m_textIds[4] = 0x14F;
    s->m_alwaysEnabled[4] = false;
    s->m_multiOnly[4] = false;
    switch (g_fe_463AFC) {
    case 1:
        s->m_cursor = 1;
        s->Activate();
        break;
    case 2:
        s->m_cursor = 2;
        s->Activate();
        break;
    case 3:
        s->m_cursor = 3;
        s->Activate();
        break;
    case 4:
        s->m_cursor = 4;
        s->Activate();
        break;
    default:
        s->m_cursor = 0;
        s->Activate();
        break;
    }
}

// FUNCTION: 0x0006c8b0
void FlowStepC(CFlowSel1D4 *self)
{
    switch (g_fe_463AFC) {
    case 4:
        g_menuFlow.SetState(kState_158, 0);
        return;
    case 2:
    case 3:
        self->m_18 = 2;
        g_screenMgr.m_s3304.Start(true, -1, 0, 0);
        return;
    }
    self->m_18 = 2;
    Screen2A08().Func_78DD0(g_fe_463AFC);
}


#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
extern int g_gameMode;                  // 0x00463AF4
extern int g_gameSubMode;               // 0x00463AF8 (0..3)
extern int g_seriesTable[];             // 0x00463C1C
// The profile's result tallies per region (profile_001.cpp's SProfileStats, C_vt_003AB5C8.cpp): entries by best
// level, 1..3 = bronze, silver, gold.
struct SRegionCount { int byLevel[4]; int total; };
extern SRegionCount g_regionSplit[6];   // 0x0044D1C4 [2 * region] events, [2 * region + 1] vehicles

// One tally of a region (0 US, 1 EU, 2 Asia); kind 0 = events, 1 = vehicles. The switch folds away, but its result
// variable keeps every value in a register of its own.
static __forceinline int MedalCount(int region, int kind, int level)
{
    int n;
    switch (region) {
    case 0:  n = g_regionSplit[0 + kind].byLevel[level]; break;
    case 1:  n = g_regionSplit[2 + kind].byLevel[level]; break;
    case 2:  n = g_regionSplit[4 + kind].byLevel[level]; break;
    default: n = 0; break;
    }
    return n;
}
static __forceinline void AddRegionMedals(int &n, int region, int kind)
{
    n += MedalCount(region, kind, 1);
    n += MedalCount(region, kind, 2);
    n += MedalCount(region, kind, 3);
}
// All medals of one kind; the game reads US, Asia, EU (0x6BC9A, 0x6BD9A).
static __forceinline int TotalMedals(int kind)
{
    int n = 0;
    if (kind == 1) {    // g1: the vehicle tally's first two operands the other way round (loads 0x44D1DC, 0x44D1E0)
        n += MedalCount(0, kind, 2);
        n += MedalCount(0, kind, 1);
        n += MedalCount(0, kind, 3);
    } else {
        AddRegionMedals(n, 0, kind);
    }
    AddRegionMedals(n, 2, kind);
    AddRegionMedals(n, 1, kind);
    return n;
}

// The hint state's own bytes (C_vt_003AC120 +0x18).
struct SHintFlags
{
    bool show;      // +0x18 the hint is on screen
    bool seenB;     // +0x19 the "982" hint was shown
    bool seenA;     // +0x1A the "983" hint was shown
};

// FUNCTION: 0x0006bc40 ?OnMessage@C_vt_003AC120@@
// Matching (h19c): the tallies are read through an inline getter with a switch and a result local (all nine load through
// registers and add in source order; a plain indexed getter gives 96), one `n +=` per tally; the "first time" value sits
// in a bool local, stored after the seen flag (the other order leaves `sete dl`). Arms in the game's order 0, 3, 5, 2 with
// Start() called in case 3 and case 5; language cases in jump-table order.
// State at g_menuFlow+0x4B8, entered when an event starts: the first time a kind of event is played
// (the profile counters are all 0) it shows a hint message (0x86F70) and waits for it; otherwise, and
// when the message is closed, it starts the event (CEventRequest::Start).
void C_vt_003AC120::OnMessage(int msg, int a, int b, int c)
{
    SHintFlags *flags = (SHintFlags *)m_data;
    switch (msg) {
    case 0:
        flags->seenB = false;
        flags->seenA = false;
        return;
    case 3: {
        if (g_gameMode == 4) {
            g_eventRequest.Start();
            return;
        }
        bool kindA = g_gameMode == 0 ? *(int *)((char *)g_seriesTable[0] + 0x14) == 6 : g_gameSubMode == 3;
        flags->show = false;
        if (kindA) {
            int medals = TotalMedals(1);
            g_flowMessage.textId = 0x983;
            g_flowMessage.value = kH2_A;
            if (medals == 0) {
                bool first = !flags->seenA;
                flags->seenA = true;
                flags->show = first;
                switch (g_language) {   // cases in the game's arm order (jump table 0x6C0FC)
                case 10: g_flowMessage.style = 0x0A; break;
                case 11: g_flowMessage.style = 0x11; break;
                case 5:  g_flowMessage.style = 0x10; break;
                case 3:  g_flowMessage.style = 0x0D; break;
                case 4:  g_flowMessage.style = 0x0C; break;
                case 6:  g_flowMessage.style = 0x0E; break;
                case 2:  g_flowMessage.style = 0x0F; break;
                default: g_flowMessage.style = 0x0B; break;
                }
            }
        } else {
            int medals = TotalMedals(0);
            g_flowMessage.textId = 0x982;
            g_flowMessage.value = kH2_B;
            if (medals == 0) {
                bool first = !flags->seenB;
                flags->seenB = true;
                flags->show = first;
                switch (g_language) {   // jump table 0x6C124
                case 10: g_flowMessage.style = 0x12; break;
                case 11: g_flowMessage.style = 0x19; break;
                case 5:  g_flowMessage.style = 0x18; break;
                case 3:  g_flowMessage.style = 0x15; break;
                case 4:  g_flowMessage.style = 0x14; break;
                case 6:  g_flowMessage.style = 0x16; break;
                case 2:  g_flowMessage.style = 0x17; break;
                default: g_flowMessage.style = 0x13; break;
                }
            }
        }
        if (flags->show) {
            g_musicPlayer.SetMode(3);
            g_screenMgr.m_s37F8.Show(g_flowMessage.textId, g_flowMessage.style, false, g_flowMessage.value);
            return;
        }
        g_eventRequest.Start();
        return;
    }
    case 5:
        switch (b) {   // `sub eax,0; je; sub eax,2; jne` (0x6BFB1)
        case 0:
        case 2:
            g_eventRequest.Start();
        }
        return;
    case 2:
        if (flags->show)
            g_musicPlayer.SetMode(1);
        return;
    default:
        return;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_fe_463AFC;                                         // 0x00463AFC
bool g_fe_463D4A;                                        // 0x00463D4A
bool g_fe_463D4C;                                        // 0x00463D4C
bool g_fe_463D4D;                                        // 0x00463D4D
bool g_fe_463D4E;                                        // 0x00463D4E
bool g_fe_463D4F;                                        // 0x00463D4F
bool g_fe_463D51;                                        // 0x00463D51
bool g_fe_463D52;                                        // 0x00463D52
unsigned short *g_fe_467730[2];                          // 0x00467730
// ==== end of data ====
