// Menu-flow helpers of the states C_vt_003AC1C4 (+0x240) / C_vt_003AC1D4 (+0x100) and the OnMessage
// of C_vt_003AC1D8 (+0x228) / C_vt_003AC1C8 (+0x528) (config/tu_split.csv, 0x6B7A0-0x6C920).
// 0x6B920 (C_vt_003AC1C4::OnMessage) and 0x6C410 (C_vt_003AC1D4::OnMessage) are not decompiled yet.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 172 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants172(float r) { return r * krPopupWidth; }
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

// Placeholder front-end globals (.data; owners elsewhere).
#define g_fe_463B08 IN_OBJECT(g_eventRequest, 0x18, int *)  // 0x00463B08
#define g_fe_463C3C IN_OBJECT(g_eventRequest, 0x14c, int *)  // 0x00463C3C (g_tourEvent + 0xC)
#define g_fe_55C44C IN_OBJECT(g_screenMgr, 0x30bc, int (*)[4])  // 0x0055C44C
#define g_fe_559F70 IN_OBJECT(g_screenMgr, 0xbe0, int (*)[5])  // 0x00559F70
#define g_fe_559F88 IN_OBJECT(g_screenMgr, 0xbf8, bool *)  // 0x00559F88
#define g_fe_55C468 IN_OBJECT(g_screenMgr, 0x30d8, int *)  // 0x0055C468
#define g_fe_55BDA0 IN_OBJECT(g_screenMgr, 0x2a10, unsigned (*)[5])  // 0x0055BDA0 saved tour pick: track lo/hi, event lo/hi, +0x10
bool __stdcall NameEntryActivate(void *screen);   // 0x7A4F0 (screens_013.cpp)
void __stdcall NameEntryActivateFlow(CFlowSel1D4 *self);   // 0x6C700 (below)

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
#include "profile/calculateddata.h"
// ==== end of data ====
