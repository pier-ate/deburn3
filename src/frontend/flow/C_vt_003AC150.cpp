// Menu-flow state C_vt_003AC150 (g_menuFlow+0x178) (config/tu_split.csv tu: 0x6A130-0x6B380,
// .CRT$XCU segment: headers H1 H2 H3 H5 H4 H6 H7). The online results step.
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
#include "core/rdataconst.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/femode.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "frontend/screens_026.h"
#include "frontend/flow.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/menuflow.h"
#include "app/feloader.h"
#include "core/conv.h"
#include "net/netsession_min.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"

// The file's own constants, in the game's order (row 164 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPlayersReadyWaitSeconds = 60.0f;
const float krResultsWaitSeconds      = 120.0f;

// The player record's virtual interface (vtable 0x003AC6E8, CNetPlayer in net/netsession_min.h has no virtuals):
// slot 2 returns the player's name. Never instantiated here.
class CNetPlayerNameView
{
public:
    virtual void Vfn00();
    virtual void Reset();
    virtual char *Name();                   // slot 2
    int  m_04;
    int  m_id;                              // +0x08
};

// The packed peer message for the session's player objects (0x102B80; msg EAX, record ECX).
struct SPeerMsg;
struct SPeerRec;
void PackPeer(SPeerMsg *m, const SPeerRec *r);
extern const char g_cpuNames[][10];             // 0x0039213C ("CPU 1" ...; stride 10)

typedef void (__fastcall *PFN_SessionSend)(void *self, int unused, int id, const void *block, int *out);   // slot 57
typedef int  (__fastcall *PFN_SessionKey)(void *self, int unused);                                         // slot 58
// The session's network link (g_session+0x1B8) with the two slots 0x6A130 uses typed (thiscall, ret 0xC / plain).
class CSessionLinkView
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49();
    virtual void V50(); virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54();
    virtual void V55(); virtual void V56();
    virtual void Send(int id, const void *block, int *out);     // slot 57 (+0xE4)
    virtual int  Key();                                         // slot 58 (+0xE8)
};
typedef void (__fastcall *PFN_ScreenPost)(void *self, int unused, const void *msg);                        // slot 2
// The results screen 0x6A480 posts to: slot 2 takes one packed peer message (thiscall, ret 4).
class CPeerScreenView
{
public:
    virtual void V00(); virtual void V01();
    virtual void Post(const void *msg);                         // slot 2 (+0x08)
};
// The 14-word packed peer message (a session slot keeps one at +0x14).
struct SPeerMsgWords
{
    int w[14];
};
#define VSLOT(obj, n) ((void **)*(void ***)(obj))[n]

// The body of Func_87830 (reset of the results widgets) as the game expands it inside 0x6A130.
static __forceinline void ResetResultWidgets()
{
    Func_E9C50(&g_widgetMgr.m_w6620);
    Func_61F20(g_463C78);
    Func_C8A60(g_frontEndRequest.m_titleStyle, &g_widgetMgr.m_w0A98);
}

// The session slot that belongs to a player, 0 if it has none. An inline with its own `id` local: the callers'
// player loops then keep numSlots in EDX and the id in ECX, as the game does.
static __forceinline SNetSlot *FindSlotOf(CNetPlayer *player)
{
    int id = player->id;
    for (int n = 0; n < g_netSession.m_numSlots; n++) {
        if (id == g_netSession.m_slots[n].id)
            return &g_netSession.m_slots[n];
    }
    return 0;
}

// FUNCTION: 0x0006a130 ?Func_6A130@C_vt_003AC150@@ (k2s 8 -> MATCH: the player loops count in `value`, the first `out`
// declared in the block of its call. Before: h15c 15 -> 8 (driver: PackPeer's real body); left: two stack slots exchanged, 330 climbed forms. h10c: 15 after 150 forms (scopes, pins, the slot loop as an inline).
// h5p 27 -> 15: the slot search is the inline FindSlotOf(pl) (numSlots / id registers); the i / out2 slots and the
// msg[11] store are left. ~900 more forms (message fill through inlines, i and out2 at other scopes, without the
// value / screen pins) stay at 15.)
// f10d 61 -> 27: the second arm tests the racer's kind field again (`racer->kind == 1`, a re-read)
// instead of the `kind` local: with the local VC knows kind == 0 on the first arm's failure paths and threads
// them to the latch; with the re-read it keeps the game's `cmp eax,1` re-test and compares the SENT byte
// against AL. That removes (1) below. Left at 27: the player loops' numSlots/id in EDX/ECX (ours ECX/EDX),
// i spilled to this's home 0x5c with out2 in 0x1c / value's 0x64 (game i -> 0x64, out2 -> 0x5c in both
// loops), and msg[11] stored before Key's vtable load (game after). Tried f10d: AssignRef on the msg[11]
// stores (no change), out2 at function scope (46, frame 0x4c).
// esc415 186 -> 61: each racer arm carries its own Key/Reset/SENT tail (the game tail-merges
// them; one shared tail after the if-chain with `continue` gave net=EBP/this=EDI everywhere, 186).
// Left: (1) ours threads the kind-0 arm's has/SENT failures straight to the latch, the game re-tests
// kind == 1 (cmp eax,1), so its SENT test compares against AL (kind, known 0) with this in EDX;
// (2) the player loops spill i to this's home [esp+0x5c] and out2 to a new 0x1c / value's 0x64 slot,
// the game i -> value's 0x64, out2 -> this's 0x5c. Tried esc415: one function-scope `out` for every
// Send (199), out2 at function scope (79), arm B's `has` written as the load (80), the same two-tail
// form in 0x6A480 (97 -> 161). Older tries: net view class with real vcalls, per-arm second loop,
// SENT macro, stand-ins without W4A, plain noinline caller.
// Posts the session's peers to the results widgets once each (m_20 + n = the per-player "sent"
// byte). value set: the local player's record (g_block73B8A0), else the race's racers followed by
// the session's player slots. The sibling 0x6A480 posts to a screen object instead.
// The second loop is written out in both arms (the game does not merge them).
// matching (k2s): the player loops count in the `value` parameter, whose test is over by then (its slot [esp+0x64]).
#define SENT(n) (*((unsigned char *)this + 0x20 + (n)))
#define POST_SLOT_PEERS(BLK)                                                                    \
    for (value = 0; value < g_netSession.m_numPlayers; value++) {                               \
        CNetPlayer *pl = g_netSession.m_players[value];                                         \
        if (pl == 0)                                                                            \
            continue;                                                                           \
        SNetSlot *slot = FindSlotOf(pl);                                                        \
        if (slot && slot->m_4C && !slot->m_4D) {                                                \
            int out2;                                                                           \
            net->Send(slot->id, BLK, &out2);                                                    \
            ResetResultWidgets();                                                               \
            slot->m_4D = 1;                                                                     \
        }                                                                                       \
    }
void C_vt_003AC150::Func_6A130(C_vt_003ABE3C *screen, int value)
{
    CONV_STACK_THIS();
    CONV_STACK(screen);
    CONV_STACK(value);
    CSessionLinkView *net = *(CSessionLinkView **)((char *)g_session + 0x1B8);
    const void *blk;
    int msg[14];
    if ((char)value) {
        int local = *(signed char *)((char *)&g_raceState + 0x1A08);
        if (g_73B8A8 && !SENT(local)) {
            int out;
            net->Send(g_netSession.m_localPlayerId, &g_block73B8A0, &out);
            net->Key();
            Func_87830();
            SENT(local) = 1;
        }
        POST_SLOT_PEERS(&g_block73B8A0)
    } else {
        int numRacers = g_raceState.numRacers;
        for (int i = 0; i < numRacers; i++) {
            char *racer = (char *)g_raceState.racers[i];
            char *peer = racer + 0x16D0;
            bool has = *(int *)(peer + 0x08) != 0;
            int kind = *(int *)(racer + 0x1920);
            blk = peer;
            if (kind == 0 && has && !SENT(i)) {
                int outA;
                if (*(float *)(peer + 0x3C) > 10000.0f)
                    *(int *)(peer + 0x3C) = *(int *)(peer + 0x0C);
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->Send(g_netSession.m_localPlayerId, peer, &outA);
                msg[13] = (int)&g_localPlayerKey;
                msg[11] = outA;
                msg[12] = net->Key();
                ResetResultWidgets();
                SENT(i) = 1;
            } else if (*(int *)(racer + 0x1920) == 1 && has && !SENT(i)) {
                int outB;
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->Send(0, peer, &outB);
                msg[13] = (int)g_cpuNames[i - 1];
                msg[11] = outB;
                msg[12] = net->Key();
                ResetResultWidgets();
                SENT(i) = 1;
            }
        }
        POST_SLOT_PEERS(blk)
    }
}
#undef POST_SLOT_PEERS
#undef SENT

// FUNCTION: 0x0006a480 ?Func_6A480@C_vt_003AC150@@ (h5p 90 -> MATCH: the slot search is the inline FindSlotOf(pl), each racer arm has its own msg / Key / Post / sent tail (the compiler merges them), blk is set before has and kind, the sent byte is compared with `== 0`, no pins on screen and flag. History: f10d 97 -> 90: the second arm re-reads the racer's kind field as in 0x6A130, so the first arm's failures reach the game's `cmp eax,1` re-test instead of the latch; ours then tests the sent byte as `cmp [..],al` where the game has `mov dl,[..]; test dl,dl` (the EAX/ECX/EDX rotation is off from the player loops on: numRacers EAX in the game, EDX ours); the first test re-read instead (90) and both re-read (88, but memory compares) are not kept; AssignRef on msg[11]: no change. esc397 129 -> 97:the racer loop's msg[11] store is one statement after the kind 0 / kind 1 arms (`sent` local; the game tail-merges it at the join). Left: the player loops keep i in ESI (ours EDI) and the slot search n/slot in EBP, id in ECX (ours EAX/ECX/EDX rotated); at each Post the game loads screen's vtable before the msg[12] store; the kind 0 arm's `sent` is EDX in the game (ours EAX). Tried esc397: FindSlotInline (early-return form) for the slot search: 148, 135 with `id` read first (the numSlots bound moves to ESI): reverted)
// Posts the peers of the online session to the results screen once each: every player slot that
// is ready and not yet sent, and (flag clear) the racers of the race. m_20 + n is the per-player
// "sent" byte.
__declspec(noinline) void C_vt_003AC150::Func_6A480(void *screen, bool flag)
{
    CONV_STACK_THIS();
    CSessionLinkView *net = *(CSessionLinkView **)((char *)g_session + 0x1B8);
    int msg[14];
    int out;
    const void *blk;
    if (flag) {
        int local = *(signed char *)((char *)&g_raceState + 0x1A08);
        if (g_73B8A8 && !m_sent[local]) {
            int out1;
            PackPeer((SPeerMsg *)msg, (const SPeerRec *)&g_block73B8A0);
            net->Send(g_netSession.m_localPlayerId, &g_block73B8A0, &out1);
            msg[13] = (int)&g_localPlayerKey;
            msg[11] = out1;
            msg[12] = net->Key();
            ((CPeerScreenView *)screen)->Post(msg);
            m_sent[local] = 1;
        }
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *pl = g_netSession.m_players[i];
            if (pl == 0)
                continue;
            SNetSlot *slot = FindSlotOf(pl);
            if (slot && slot->m_4C && !slot->m_4D) {
                *(SPeerMsgWords *)msg = *(SPeerMsgWords *)((char *)slot + 0x14);
                msg[13] = (int)(&slot->id + 1);
                net->Send(slot->id, &g_block73B8A0, &out);
                ((CPeerScreenView *)screen)->Post(msg);
                slot->m_4D = 1;
            }
        }
    } else {
        int numRacers = g_raceState.numRacers;
        for (int i = 0; i < numRacers; i++) {
            char *racer = (char *)g_raceState.racers[i];
            char *peer = racer + 0x16D0;
            blk = peer;
            bool has = *(int *)(peer + 0x08) != 0;
            int kind = *(int *)(racer + 0x1920);
            if (kind == 0 && has && m_sent[i] == 0) {
                if (*(float *)(peer + 0x3C) > 10000.0f)
                    *(int *)(peer + 0x3C) = *(int *)(peer + 0x0C);
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->Send(g_netSession.m_localPlayerId, peer, &out);
                msg[13] = (int)&g_localPlayerKey;
                msg[11] = out;
                msg[12] = net->Key();
                ((CPeerScreenView *)screen)->Post(msg);
                m_sent[i] = 1;
            } else if (*(int *)(racer + 0x1920) == 1 && has && m_sent[i] == 0) {
                int outB;
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->Send(0, peer, &outB);
                msg[13] = (int)g_cpuNames[i - 1];
                msg[11] = outB;
                msg[12] = net->Key();
                ((CPeerScreenView *)screen)->Post(msg);
                m_sent[i] = 1;
            }
        }
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *pl = g_netSession.m_players[i];
            if (pl == 0)
                continue;
            SNetSlot *slot = FindSlotOf(pl);
            if (slot && slot->m_4C && !slot->m_4D) {
                *(SPeerMsgWords *)msg = *(SPeerMsgWords *)((char *)slot + 0x14);
                msg[13] = (int)(&slot->id + 1);
                net->Send(slot->id, blk, &out);
                ((CPeerScreenView *)screen)->Post(msg);
                slot->m_4D = 1;
            }
        }
    }
}
void FlowStartStep(int kind, C_vt_003AC150 *self);

// FUNCTION: 0x0006a7c0 ?OnMessage@C_vt_003AC150@@
// Lobby flow state: on enter clears the per-slot sent flags and timer, on notify dispatches the
// button/result by mode, on update ticks the session screen for the current mode.
// (the m_sent byte loop is needed: memset(&m_20,0,8) went through lea ecx,[edi+0x20] and missed.)
void C_vt_003AC150::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER: {
        for (int k = 0; k < 8; k++)
            m_sent[k] = 0;
        for (int i = 0; i < g_netSession.m_numSlots; i++)
            g_netSession.m_slots[i].m_4D = 0;
        if (g_feFade.m_screen)
            g_feFade.Reset();
        m_timer = 0.0f;
        m_28 = false;
        Enter0();
        break;
    }
    case STATEMSG_LEAVE:
        if (g_feFade.m_screen)
            g_feFade.Reset();
        break;
    case STATEMSG_NOTIFY:
        switch (m_mode) {
        case 0:
            Func_6AE80(a);
            break;
        case 1:
            OnButton(a);
            break;
        case 2:
        case 3:
            FlowStartStep(a, this);
            break;
        }
        break;
    case STATEMSG_UPDATE:
        Tick();
        if (m_mode == 0)
            UpdateSessionScreen();
        else if (m_mode == 1)
            Func_6A970();
        break;
    }
}

// FUNCTION: 0x0006a8f0 ?UpdateSessionScreen@C_vt_003AC150@@
// The online step's per-frame screen update: shows the status mask and, once everyone finished
// in replay type 4, hands over to 0x6A130.
void C_vt_003AC150::UpdateSessionScreen()
{
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    switch (mode->ReplayType()) {
    case 4:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskA(mode));
        if (NetAllPlayersFinished() && ((CFlowModeView *)g_game.current->mode)->m_flag73)
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 3:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskB(mode));
        break;
    }
}

// Slot 38 read as the byte the 0x6A480 screen takes: the game pushes the result without a bool conversion
// (CFlowModeView declares it returning int).
struct CFlowModeBoolView
{
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37();
    virtual bool Slot38();
};
static __forceinline bool Slot38AsBool(CFlowModeView *mode)
{
    return ((CFlowModeBoolView *)mode)->Slot38();
}
unsigned __int64 FlowLobbyMask();

// FUNCTION: 0x0006a970 ?Func_6A970@C_vt_003AC150@@
// The online step's first-form refresh (mode 1): shows the status mask the session's replay type
// calls for (0: the first prompt, 2: the lobby screen, 3 and 4: the status mask screen, 5: the
// status mask plus the finished flag) and hands over to 0x6A130 / 0x6A480.
void C_vt_003AC150::Func_6A970()
{
    CFlowModeView *flowMode = (CFlowModeView *)g_game.current->mode;
    switch (flowMode->ReplayType()) {
    case 0:
        ((COnlineScreen3ABF84 *)&g_screenMgr.m_s0C18)->SetMask(0x220000);
        Func_6A480(&g_screenMgr.m_s0C18, Slot38AsBool(flowMode));
        break;
    case 2:
        ((COnlineScreen3ABF84 *)&g_screenMgr.m_s0CA0)->SetMask(FlowLobbyMask());
        Func_6A480(&g_screenMgr.m_s0CA0, (char *)flowMode == (char *)&g_game + 0x2df44);
        break;
    case 3:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskB(flowMode));
        Func_6A130(&g_screenMgr.m_s0D28, flowMode->Slot38());
        break;
    case 4:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskA(flowMode));
        Func_6A130(&g_screenMgr.m_s0D28, flowMode->Slot38());
        break;
    case 5: {
        bool finished = flowMode->Slot52();
        unsigned __int64 statusMask;
        if (finished)
            statusMask = 0x8000800000ui64;
        else
            statusMask = 0x800000;
        if (*((char *)g_game.current->mode + 0x72))
            Func_6A130(&g_screenMgr.m_s0D28, flowMode->Slot38());
        ScreenSetMask(&g_screenMgr.m_s0D28, statusMask);
        break;
    }
    }
}

// FUNCTION: 0x0006aac0 ?Enter0@C_vt_003AC150@@
// h10c 17 -> 0: f38l's form (the byte loop of Enter1 / OnMessage, and cases 0 and 2 with an arm each, as Enter1 has
// them). Older history (the m_20/m_24 zero stores use ECX (xor ecx,ecx before push esi) and EBX is cleared later (xor ebx,ebx after the slot count load); ours shares one zero in EBX and clears it first, which shifts everything after; case bodies and call set-ups look the same; tried: m_20 = m_24 = 0, stores after the loop; p64: one u64 zero store, a forceinline ClearStepFlags helper (both identical to before). In the game the zero is defined before the esi load (eax still holds g_session, so ECX is picked) and the loop counter takes EAX later; ours defines it after the load; sv1_01 also tried: int i=0 hoist (17), stores before the mode load (33), m_24 first (17), memset 8 bytes and a zeroed 8-byte struct copy (both DO give the game's separate ECX zero, but then the m_20/m_24 stores no longer count toward the EBX zero register: EBX, its push and the push-ecx pad vanish, 103-115); suspect: the zero is a separate web in the game (a value the IL does not see as the literal 0 until late), likely a shared inline helper (same block in OnMessage, Enter1, Func_6AE80); esc222: m_20/m_24 are m_sent[8], and the 8-step byte loop that matched OnMessage/Enter1/Func_6AE80 gives here the game's ECX zero for the two stores but no EBX zero at all (every later 0 an immediate, the push-ecx pad gone: 92); the same with the slot loop/mode load reordered (121), `int zero` for the later zeros (92), returns per case (92); the int stores kept: 17; esc291: the game's `push ecx` has no [esp] use: it is the R7b parity pad that follows the EBX push (push ebx + push esi + ret = 12), so pad and EBX vanish together; the byte loop reproduces the game's first 0x16 bytes exactly but the zero-register heuristic then no longer fires (cmp ecx,ebx -> test ecx,ecx, every later 0 an immediate: 92); the game must count one more zero use somewhere or the 8 byte stores toward EBX; best score 17)
// f38l (17, source unchanged): the EBX zero needs FOUR dword zero stores counted before identical arms merge. The
// 8-step byte loop (Enter1's form, the game's ECX zero) leaves three (`m_mode = 0` in cases 0/2, 3, 4): 92. The byte
// loop plus `case 0:` and `case 2:` as two separate arms, each `Activate(); m_mode = 0; break;` (as Enter1 has two
// arms for the same cases), scores 0 with no other function of the TU changed (build/agent_f38l/s6aac0_b.py c1).
// Not applied: two identical arms are a form the batch policy excludes; coordinator's call. No other fourth store
// found: a dead `unsigned __int64 statusMask = 0` (with or without the StatusMaskA/B results assigned) 92, a `bool` /
// `int` zero local for the later zeros 92, loop forms (while, do-while, shared counter, slot pointer) 92-100.
// Starts the online results step: clears the per-player flags and opens the screen the mode's
// replay type calls for (0 and 2: the commit screen; 3, 4 and 5: the status mask screen).
void C_vt_003AC150::Enter0()
{
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    for (int k = 0; k < 8; k++)
        m_sent[k] = 0;
    for (int i = 0; i < g_netSession.m_numSlots; i++)
        g_netSession.m_slots[i].m_4D = 0;
    switch (mode->ReplayType()) {
    case 0:                             // an arm each, as in Enter1; VC merges the two after counting the zero stores
        g_screenMgr.m_s0D10.Activate();
        m_mode = 0;
        break;
    case 2:
        g_screenMgr.m_s0D10.Activate();
        m_mode = 0;
        break;
    case 3:
        m_mode = 0;
        StatusMaskB(mode);
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 4:
        m_mode = 0;
        StatusMaskA(mode);
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        if (NetAllPlayersFinished() && ((CFlowModeView *)g_game.current->mode)->m_flag73)
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 5:
        m_mode = 1;
        mode->Slot52();
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        if (*((char *)g_game.current->mode + 0x72))
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    }
}

static __forceinline void ShowMask(C_vt_003AC150 *self, CFlowModeView *mode, unsigned __int64 mask)
{
    View(&g_screenMgr.m_s0D28)->Func_87AD0(0, false);
    ScreenSetMask(&g_screenMgr.m_s0D28, mask);
    self->Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
}
void Func_6B130();

// FUNCTION: 0x0006ac10 ?Enter1@C_vt_003AC150@@
// Starts the online step in its second form: clears the per-player flags and opens the screen the
// session mode's type calls for (0: the first prompt, 2: the lobby screen, 3 and 4: the status mask).
// (m_sent[8] cleared by an 8-step byte loop, which the compiler turns into two dword stores.)
void C_vt_003AC150::Enter1()
{
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    unsigned __int64 statusMask;
    for (int byteIdx = 0; byteIdx < 8; byteIdx++)
        m_sent[byteIdx] = 0;
    for (int slotIdx = 0; slotIdx < g_netSession.m_numSlots; slotIdx++)
        g_netSession.m_slots[slotIdx].m_4D = 0;
    switch (mode->ReplayType()) {
    case 0:
        m_mode = 1;
        Func_88890(0x220000, &g_screenMgr.m_s0C18);
        Func_6A480(&g_screenMgr.m_s0C18, Slot38AsBool(mode));
        break;
    case 2: {
        m_mode = 1;
        CLobbyClient *lobby = &g_netSession.m_lobby;
        if ((lobby->IsConnected() || g_fe_5A3759) && g_fe_5A375A)
            lobby->IsGameOwner();
        Func_8B210(0x220000, &g_screenMgr.m_s0CA0);
        Func_6A480(&g_screenMgr.m_s0CA0, (char *)mode == (char *)&g_game + 0x2df44);
        break;
    }
    case 3:
        Func_6B130();
        m_mode = 1;
        statusMask = StatusMaskB(mode);
        ShowMask(this, mode, statusMask);
        break;
    case 4:
        m_mode = 1;
        statusMask = StatusMaskA(mode);
        ShowMask(this, mode, statusMask);
        break;
    }
}

// FUNCTION: 0x0006adb0 ?AdvanceMode@C_vt_003AC150@@
void C_vt_003AC150::AdvanceMode()
{
    if (m_mode == 0) {
        ScreenRefresh(true, &g_screenMgr.m_s0D1C);
        m_mode = 2;
    } else {
        ScreenRefresh(true, &g_screenMgr.m_s0D1C);
        m_mode = 3;
    }
}

// FUNCTION: 0x0006ade0 ?Tick@C_vt_003AC150@@
void C_vt_003AC150::Tick()
{
    m_timer = g_timeStep + m_timer;
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    if (mode->ReplayType() != 3)
        return;

    switch (m_mode) {
    case 0:
    case 2:
        if (m_timer > krPlayersReadyWaitSeconds) {
            if (g_feFade.m_screen)
                g_feFade.Reset();
            mode->Slot54();
            Enter1();
        }
        break;
    case 1:
    case 3:
        if (m_timer > krResultsWaitSeconds)
            mode->Slot55();
        break;
    }
}

// FUNCTION: 0x0006ae80 ?Func_6AE80@C_vt_003AC150@@
// The step's button handler while in mode 0: pad codes 0..2 restart the step in its second form,
// 3 advances the mode, 0x41 / 0x42 leave the step (back to the loading state).
void C_vt_003AC150::Func_6AE80(int padCode)
{
    CFlowModeView *modeView = (CFlowModeView *)g_game.current->mode;
    switch (padCode) {
    case 0:
    case 1:
    case 2: {
        for (int slot = 0; slot < 8; slot++)
            m_sent[slot] = 0;
        for (int i = 0; i < g_netSession.m_numSlots; i++)
            g_netSession.m_slots[i].m_4D = 0;
        modeView->Slot54();
        Enter1();
        break;
    }
    case 3:
        AdvanceMode();
        break;
    case 0x41:
        g_menuFlow.m_state630.m_82 = true;
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
        g_menuFlow.SetState(kState_018, 0);
        break;
    case 0x42:
        g_menuFlow.m_state630.m_82 = false;
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
        g_menuFlow.SetState(kState_018, 0);
        break;
    }
}

// FUNCTION: 0x0006af90 ?OnButton@C_vt_003AC150@@
// Button handler of the post-race step: 0x41-0x47 drive the status screen prompts or leave to the
// front end (0x41/0x42 set the m_82 flag first); pad codes 0..3 leave the step or advance the
// game mode depending on its replay type.
void C_vt_003AC150::OnButton(int button)
{
    switch (button) {
    case 0x43:
        View(&g_screenMgr.m_s0D28)->PromptConfirm();
        break;
    case 0x44:
        View(&g_screenMgr.m_s0D28)->Func_87D30();
        break;
    case 0x45:
    case 0x47:
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        break;
    case 0x46:
        View(&g_screenMgr.m_s0D28)->PromptSelect();
        break;
    case 0:
    case 1:
    case 2: {
        CFlowModeView *flowMode = (CFlowModeView *)g_game.current->mode;
        switch (flowMode->ReplayType()) {
        case 0:
        case 2:
            g_game.Set2f0(&g_frontEnd);
            g_menuFlow.SetState(kState_018, 0);
            break;
        default:
            flowMode->Slot55();
            break;
        }
        break;
    }
    case 3:
        switch (((CFlowModeView *)g_game.current->mode)->ReplayType()) {
        case 0:
        case 2:
            g_menuFlow.m_state630.m_82 = false;
            g_game.Set2f0(&g_frontEnd);
            g_menuFlow.SetState(kState_018, 0);
            break;
        case 4:
            Enter0();
            break;
        case 3:
            AdvanceMode();
            break;
        case 5:
            g_game.Set2f0(&g_frontEnd);
            g_menuFlow.SetState(kState_018, 0);
            break;
        }
        break;
    case 0x41:
        g_menuFlow.m_state630.m_82 = true;
        g_game.Set2f0(&g_frontEnd);
        g_menuFlow.SetState(kState_018, 0);
        break;
    case 0x42:
        g_menuFlow.m_state630.m_82 = false;
        g_game.Set2f0(&g_frontEnd);
        g_menuFlow.SetState(kState_018, 0);
        break;
    }
}

// FUNCTION: 0x0006b110
void FlowStartStep(int kind, C_vt_003AC150 *self)
{
    if (kind >= 0 && kind <= 2) {
        if (self->m_mode == 2)
            self->Enter0();
        else
            self->Enter1();
    }
}

// CNetSession::FindSlot (0x0FE590) as inlined into 0x6B130.
static __forceinline SNetSlot *FindSlotInline(int id)
{
    for (int j = 0; j < g_netSession.m_numSlots; j++) {
        if (id == g_netSession.m_slots[j].id)
            return &g_netSession.m_slots[j];
    }
    return 0;
}

// FUNCTION: 0x0006b130
// Adds a lobby slot (id, name, flags set, +0x40/+0x44 = -1) for every connected player that has none
// (CNetSession::FindSlot inlined).
void Func_6B130()
{
    int n = g_netSession.m_numPlayers;
    for (int i = 0; i < n; i++) {
        CNetPlayerNameView *p = (CNetPlayerNameView *)g_netSession.m_players[i];
        if (!p)
            continue;
        int id = p->m_id;
        if (!FindSlotInline(id)) {
            SNetSlot *slot = &g_netSession.m_slots[++g_netSession.m_numSlots - 1];
            slot->id = p->m_id;
            strncpy((char *)&slot->m_04, p->Name(), 0x10);
            slot->m_4C = 1;
            slot->m_14 = 1;
            slot->m_40 = -1;
            slot->m_44 = -1;
        }
    }
}

// FUNCTION: 0x0006b200
unsigned __int64 FlowLobbyMask()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->IsConnected() || g_fe_5A3759) && g_fe_5A375A)
        lobby->IsGameOwner();
    return 0x220000;
}

// FUNCTION: 0x0006b240 ?StatusMaskA@C_vt_003AC150@@
// (Matches with a result variable and break per case, case 0 first; from the ddc project.)
// The status mask shown for the current step. The game falls off the switch for any other m_mode
// and returns the 8-byte stack slot unset.
unsigned __int64 C_vt_003AC150::StatusMaskA(CFlowModeView *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 0:
        if (g_4D538C && NetAllPlayersFinished())
            result = 0x10;
        else
            result = 0;
        break;
    case 1:
        if (mode->Slot52()) {
            if (mode->Slot62() >= g_game.current->GetLapCount())
                result = 0x200001;
            else
                result = 0x8000000001;
        } else {
            result = 1;
        }
        break;
    }
    return result;
}

// FUNCTION: 0x0006b2d0 ?StatusMaskB@C_vt_003AC150@@
// (esc343: matches in StatusMaskA's form: one result variable assigned in an if/else-if chain per
// case, break, case 0 first; the flag test is the first arm of each chain, not an early return.)
unsigned __int64 C_vt_003AC150::StatusMaskB(CFlowModeView *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 0:
        if (!g_4D538C)
            result = 0;
        else if (mode->Slot61())
            result = 0x40010;
        else
            result = 0x40000;
        break;
    case 1:
        if (!g_4D538C)
            result = 0;
        else if (mode->Slot52()) {
            if (mode->Slot62() >= g_game.current->GetLapCount())
                result = 0x280000;
            else
                result = 0x8000080000;
        } else {
            result = 0x80000;
        }
        break;
    }
    return result;
}
