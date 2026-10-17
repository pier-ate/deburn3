// Menu-flow state C_vt_003AC150 (g_menuFlow+0x178) (config/tu_split.csv tu: 0x6A130-0x6B380,
// .CRT$XCU segment: headers H1 H2 H3 H5 H4 H6 H7). The online results step.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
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

// FUNCTION: 0x0006a8f0 ?UpdateSessionScreen@C_vt_003AC150@@
// The online step's per-frame screen update: shows the status mask and, once everyone finished
// in replay type 4, hands over to 0x6A130.
void C_vt_003AC150::UpdateSessionScreen()
{
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    switch (mode->ReplayType()) {
    case 4:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskA(mode));
        if (NetAllPlayersFinished() && ((CFlowModeView *)g_race.current->mode)->m_flag73)
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 3:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskB(mode));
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
    m_timer = g_audio4AE1FC + m_timer;
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    if (mode->ReplayType() != 3)
        return;

    switch (m_mode) {
    case 0:
    case 2:
        if (m_timer > 60.0f) {
            if (g_feCurrentScreen)
                g_feFade.Reset();
            mode->Slot54();
            Enter1();
        }
        break;
    case 1:
    case 3:
        if (m_timer > g_k3A1A00)
            mode->Slot55();
        break;
    }
}

// FUNCTION: 0x0006aac0 ?Enter0@C_vt_003AC150@@ (NONMATCHING the m_20/m_24 zero stores use ECX (xor ecx,ecx before push esi) and EBX is cleared later (xor ebx,ebx after the slot count load); ours shares one zero in EBX and clears it first, which shifts everything after; case bodies and call set-ups look the same; tried: m_20 = m_24 = 0, stores after the loop; p64: one u64 zero store, a forceinline ClearStepFlags helper (both identical to before). In the game the zero is defined before the esi load (eax still holds g_session, so ECX is picked) and the loop counter takes EAX later; ours defines it after the load; sv1_01 also tried: int i=0 hoist (17), stores before the mode load (33), m_24 first (17), memset 8 bytes and a zeroed 8-byte struct copy (both DO give the game's separate ECX zero, but then the m_20/m_24 stores no longer count toward the EBX zero register: EBX, its push and the push-ecx pad vanish, 103-115); suspect: the zero is a separate web in the game (a value the IL does not see as the literal 0 until late), likely a shared inline helper (same block in OnMessage, Enter1, Func_6AE80); best score 17)
// Starts the online results step: clears the per-player flags and opens the screen the mode's
// replay type calls for (0 and 2: the commit screen; 3, 4 and 5: the status mask screen).
void C_vt_003AC150::Enter0()
{
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    m_20 = 0;
    m_24 = 0;
    for (int i = 0; i < g_netSession.m_numSlots; i++)
        g_netSession.m_slots[i].m_4D = 0;
    switch (mode->ReplayType()) {
    case 0:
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
        if (NetAllPlayersFinished() && ((CFlowModeView *)g_race.current->mode)->m_flag73)
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 5:
        m_mode = 1;
        mode->Slot52();
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        if (*((char *)g_race.current->mode + 0x72))
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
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

// FUNCTION: 0x0006b240 ?StatusMaskA@C_vt_003AC150@@ (NONMATCHING: the dispatch and every case body match; the game places the uninitialised-result default block (reads the 8-byte stack slot) last and our build places it right after the dispatch, and the return-0 tail is shared differently; tried: switch with case order 0/1 and 1/0, explicit default last / first, if/else chain (no `sub eax,0`), result-variable with break, local declared in default)
// The status mask shown for the current step. The game falls off the switch for any other m_mode
// and returns the 8-byte stack slot unset.
unsigned __int64 C_vt_003AC150::StatusMaskA(CFlowModeView *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 1:
        if (!mode->Slot52())
            return 1;
        if (mode->Slot62() >= g_race.current->GetLapCount())
            return 0x200001;
        return 0x8000000001;
    case 0:
        if (g_4D538C && NetAllPlayersFinished())
            return 0x10;
        return 0;
    default:
        return result;
    }
}

// FUNCTION: 0x0006b2d0 ?StatusMaskB@C_vt_003AC150@@ (NONMATCHING: case bodies and the inline return-0 after case 1's flag test now match; left: the uninitialised-result default block sits right after the dispatch (game: last) and case 0's return 0 merges at the end instead of jumping back to case 1's copy; tried: the 0x6B240 shapes, ternary for 0x40010/0x40000, if-chains, default first/last/after switch, case 2/3 labels, result variable + break (puts default last but merges every return 0 at the end, score 40), mixed early-return/result forms; suspect: a result-variable form with some other zero-return shape; esc150: default: break + return result after the switch (35), the uninitialised value as two unsigned halves `(u64)hi << 32 | lo` (79-104: adds shift code; the game's default loads EDX before EAX); best score 35)
unsigned __int64 C_vt_003AC150::StatusMaskB(CFlowModeView *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 1:
        if (!g_4D538C)
            return 0;
        if (mode->Slot52()) {
            if (mode->Slot62() >= g_race.current->GetLapCount())
                return 0x280000;
            return 0x8000080000;
        }
        return 0x80000;
    case 0:
        if (g_4D538C) {
            if (mode->Slot61())
                return 0x40010;
            return 0x40000;
        }
        return 0;
    default:
        return result;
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

static __forceinline void ShowMask(C_vt_003AC150 *self, CFlowModeView *mode, unsigned __int64 mask)
{
    View(&g_screenMgr.m_s0D28)->Func_87AD0(0, false);
    ScreenSetMask(&g_screenMgr.m_s0D28, mask);
    self->Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
}

// FUNCTION: 0x0006ac10 ?Enter1@C_vt_003AC150@@ (NONMATCHING memset(&m_20,0,8) gives the game's ECX zero + separate loop counter (36 -> 27); left: stores go through lea edx,[edi+0x20] instead of [edi+0x20]/[edi+0x24] (same as OnMessage 0x6A7C0), the loop's jmp over padding, and EAX/EDX swaps on the vtable loads; tried: int i=0 hoist, guard+do-while, pointer walk, mask temps inline, one shared mask local, ShowMask helper, per-case locals, float 0.0f stores; suspect: m_20/m_24 are an 8-byte member struct/array cleared by an inline Clear(); best score 27)
// Starts the online step in its second form: clears the per-player flags and opens the screen the
// session mode's type calls for (0: the first prompt, 2: the lobby screen, 3 and 4: the status mask).
void C_vt_003AC150::Enter1()
{
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    unsigned __int64 mask;
    memset(&m_20, 0, 8);
    for (int i = 0; i < g_netSession.m_numSlots; i++)
        g_netSession.m_slots[i].m_4D = 0;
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
        Func_6A480(&g_screenMgr.m_s0CA0, (char *)mode == (char *)&g_race + 0x2df44);
        break;
    }
    case 3:
        Func_6B130();
        m_mode = 1;
        mask = StatusMaskB(mode);
        ShowMask(this, mode, mask);
        break;
    case 4:
        m_mode = 1;
        mask = StatusMaskA(mode);
        ShowMask(this, mode, mask);
        break;
    }
}

// FUNCTION: 0x0006af90 ?OnButton@C_vt_003AC150@@
// The step's button handler: confirm / back / select presses go to the status screen, the pad
// codes 0..3 leave the step (back to the loading state) or advance it.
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
        CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
        switch (mode->ReplayType()) {
        case 0:
        case 2:
            g_race.Set2f0(&g_feLoader);
            g_menuFlow.SetState(kState_018, 0);
            break;
        default:
            mode->Slot55();
            break;
        }
        break;
    }
    case 3:
        switch (((CFlowModeView *)g_race.current->mode)->ReplayType()) {
        case 0:
        case 2:
            g_menuFlow.m_state630.m_82 = false;
            g_race.Set2f0(&g_feLoader);
            g_menuFlow.SetState(kState_018, 0);
            break;
        case 4:
            Enter0();
            break;
        case 3:
            AdvanceMode();
            break;
        case 5:
            g_race.Set2f0(&g_feLoader);
            g_menuFlow.SetState(kState_018, 0);
            break;
        }
        break;
    case 0x41:
        g_menuFlow.m_state630.m_82 = true;
        g_race.Set2f0(&g_feLoader);
        g_menuFlow.SetState(kState_018, 0);
        break;
    case 0x42:
        g_menuFlow.m_state630.m_82 = false;
        g_race.Set2f0(&g_feLoader);
        g_menuFlow.SetState(kState_018, 0);
        break;
    }
}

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
#define VSLOT(obj, n) ((void **)*(void ***)(obj))[n]

// The body of Func_87830 (reset of the results widgets) as the game expands it inside 0x6A130.
static __forceinline void ResetResultWidgets()
{
    Func_E9C50(&g_widgetMgr.m_w6620);
    Func_61F20(g_463C78);
    Func_C8A60(g_fe_463D57, &g_widgetMgr.m_w0A98);
}

// FUNCTION: 0x0006a130 ?Func_6A130@C_vt_003AC150@@ NONMATCHING
// NONMATCHING structure and instruction mix agree; register homes differ: game net=EDI, this reloaded from
// [esp+0x5c], loop index spilled to [esp+0x64]; ours net=EBP, this=EDI, index in EBX, because the harness gives
// Func_61F20/Func_C8A60 a stack EBX argument (callers are alignment-mode W4A frames) where the game passes EBX/ESI
// directly; tried: net view class with real vcalls, per-arm second loop, SENT macro, stand-ins without W4A, plain
// noinline caller.
// Posts the session's peers to the results widgets once each (m_20 + n = the per-player "sent"
// byte). value set: the local player's record (g_block73B8A0), else the race's racers followed by
// the session's player slots. The sibling 0x6A480 posts to a screen object instead.
// The second loop is written out in both arms (the game does not merge them).
#define SENT(n) (*((unsigned char *)this + 0x20 + (n)))
#define POST_SLOT_PEERS(BLK)                                                                    \
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {                                       \
        CNetPlayer *pl = g_netSession.m_players[i];                                             \
        if (!pl)                                                                                \
            continue;                                                                           \
        SNetSlot *slot = 0;                                                                     \
        for (int n = 0; n < g_netSession.m_numSlots; n++) {                                     \
            if (g_netSession.m_slots[n].id == pl->id) {                                         \
                slot = &g_netSession.m_slots[n];                                                \
                break;                                                                          \
            }                                                                                   \
        }                                                                                       \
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
        int out;
        int local = *(signed char *)((char *)&g_raceState + 0x1A08);
        if (g_73B8A8 && !SENT(local)) {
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
            const void *peer = racer + 0x16D0;
            int has = *(int *)(racer + 0x16D8);
            int kind = *(int *)(racer + 0x1920);
            blk = peer;
            if (kind == 0 && has && !SENT(i)) {
                int outA;
                if (*(float *)(racer + 0x170C) > 10000.0f)
                    *(int *)(racer + 0x170C) = *(int *)(racer + 0x16DC);
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->Send(g_netSession.m_localPlayerId, peer, &outA);
                msg[11] = outA;
                msg[13] = (int)&g_localPlayerKey;
            } else if (kind == 1 && has && !SENT(i)) {
                int outB;
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->Send(0, peer, &outB);
                msg[11] = outB;
                msg[13] = (int)g_cpuNames[i - 1];
            } else {
                continue;
            }
            msg[12] = net->Key();
            ResetResultWidgets();
            SENT(i) = 1;
        }
        POST_SLOT_PEERS(blk)
    }
}
#undef POST_SLOT_PEERS
#undef SENT

// FUNCTION: 0x0006a480 ?Func_6A480@C_vt_003AC150@@ (NONMATCHING p452 first draft: behaviour from the disassembly (posts each racer / session slot not yet sent to the screen, flag = the replay-type 0 path posts the local peer first); never compared in detail)
// Posts the peers of the online session to the results screen once each: every player slot that
// is ready and not yet sent, and (flag clear) the racers of the race. m_20 + n is the per-player
// "sent" byte.
__declspec(noinline) void C_vt_003AC150::Func_6A480(void *screen, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(screen);
    CONV_STACK(flag);
    void *net = *(void **)((char *)g_session + 0x1B8);
    unsigned char *sent = (unsigned char *)this + 0x20;
    int msg[14];
    int out;
    const SBlock200 *blk = 0;
    if (flag) {
        int local = *(signed char *)((char *)&g_raceState + 0x1A08);
        if (g_73B8A8 && !sent[local]) {
            PackPeer((SPeerMsg *)msg, (const SPeerRec *)&g_block73B8A0);
            ((PFN_SessionSend)VSLOT(net, 57))(net, 0, g_netSession.m_localPlayerId, &g_block73B8A0, &out);
            msg[11] = out;
            msg[13] = (int)&g_localPlayerKey;
            msg[12] = ((PFN_SessionKey)VSLOT(net, 58))(net, 0);
            ((PFN_ScreenPost)VSLOT(screen, 2))(screen, 0, msg);
            sent[local] = 1;
        }
        blk = &g_block73B8A0;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *pl = g_netSession.m_players[i];
            if (!pl)
                continue;
            SNetSlot *slot = 0;
            for (int n = 0; n < g_netSession.m_numSlots; n++) {
                if (g_netSession.m_slots[n].id == pl->id) {
                    slot = &g_netSession.m_slots[n];
                    break;
                }
            }
            if (slot && slot->m_4C && !slot->m_4D) {
                for (int k = 0; k < 14; k++)
                    msg[k] = ((int *)((char *)slot + 0x14))[k];
                msg[13] = (int)&slot->id + 1;
                ((PFN_SessionSend)VSLOT(net, 57))(net, 0, slot->id, blk, &out);
                ((PFN_ScreenPost)VSLOT(screen, 2))(screen, 0, msg);
                slot->m_4D = 1;
            }
        }
    } else {
        for (int i = 0; i < g_raceState.numRacers; i++) {
            char *racer = (char *)g_raceState.racers[i];
            const SBlock200 *peer = (const SBlock200 *)(racer + 0x16D0);
            int has = *(int *)(racer + 0x16D8);
            int kind = *(int *)(racer + 0x1920);
            blk = peer;
            if (kind == 0 && has && !sent[i]) {
                if (*(float *)(racer + 0x170C) > 10000.0f)
                    *(int *)(racer + 0x170C) = *(int *)(racer + 0x16DC);
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                ((PFN_SessionSend)VSLOT(net, 57))(net, 0, g_netSession.m_localPlayerId, peer, &out);
                msg[11] = out;
                msg[13] = (int)&g_localPlayerKey;
            } else if (kind == 1 && has && !sent[i]) {
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                ((PFN_SessionSend)VSLOT(net, 57))(net, 0, 0, peer, &out);
                msg[11] = out;
                msg[13] = (int)g_cpuNames[i - 1];
            } else {
                continue;
            }
            msg[12] = ((PFN_SessionKey)VSLOT(net, 58))(net, 0);
            ((PFN_ScreenPost)VSLOT(screen, 2))(screen, 0, msg);
            sent[i] = 1;
        }
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *pl = g_netSession.m_players[i];
            if (!pl)
                continue;
            SNetSlot *slot = 0;
            for (int n = 0; n < g_netSession.m_numSlots; n++) {
                if (g_netSession.m_slots[n].id == pl->id) {
                    slot = &g_netSession.m_slots[n];
                    break;
                }
            }
            if (slot && slot->m_4C && !slot->m_4D) {
                for (int k = 0; k < 14; k++)
                    msg[k] = ((int *)((char *)slot + 0x14))[k];
                msg[13] = (int)&slot->id + 1;
                ((PFN_SessionSend)VSLOT(net, 57))(net, 0, slot->id, blk, &out);
                ((PFN_ScreenPost)VSLOT(screen, 2))(screen, 0, msg);
                slot->m_4D = 1;
            }
        }
    }
}

// FUNCTION: 0x0006a7c0 ?OnMessage@C_vt_003AC150@@ (NONMATCHING memset(&m_20,0,8) gives the game's shared EAX zero/loop counter and immediate byte stores (34 -> 12); left: ours stores through lea ecx,[edi+0x20] instead of [edi+0x20]/[edi+0x24], and the game has a jmp over the loop's alignment padding; tried: int i=0 hoist, pointer loop, return-per-case, case order, u64 store (17), struct copy (same as memset), memset after loop; suspect: m_20/m_24 are an 8-byte member struct/array cleared by one small memset or inline Clear(); best score 12)
void C_vt_003AC150::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case 3: {
        memset(&m_20, 0, 8);
        for (int i = 0; i < g_netSession.m_numSlots; i++)
            g_netSession.m_slots[i].m_4D = 0;
        if (g_feCurrentScreen)
            g_feFade.Reset();
        m_timer = 0.0f;
        m_28 = false;
        Enter0();
        break;
    }
    case 2:
        if (g_feCurrentScreen)
            g_feFade.Reset();
        break;
    case 5:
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
    case 4:
        Tick();
        if (m_mode == 0)
            UpdateSessionScreen();
        else if (m_mode == 1)
            Func_6A970();
        break;
    }
}

// FUNCTION: 0x0006ae80 ?Func_6AE80@C_vt_003AC150@@ (NONMATCHING one instruction pair: the vcall slot 54 loads the vtable into EDX (mov edx,[ecx]; call [edx+0xd8]), ours into EAX (the dead loop counter register); everything else matches incl. inlined CRaceObj::Set2f0 and the hoisted g_session load; tried: mode local hoist, int i=0 shared zero, store order, dead i=0 after the call; sv39_06: separate m_20=0/m_24=0 zeros (26), memset 8 (19, lea edx,[esi+0x20]), forceinline clear helper (same as inline), pointer-walk loop (10), goto-shared 0x41/0x42 tail (10); sv63_07: param a reused as counter (2), function-scope i + while loop (2), chained m_24 = m_20 = 0 (26), no mode local (45), mode local in the case (21); suspect: a temp web the game keeps live in EAX past the loop, or the m_20/m_24 + loop block is a shared inline helper with a different shape; best score 2)
// The step's button handler while in mode 0: pad codes 0..2 restart the step in its second form,
// 3 advances the mode, 0x41 / 0x42 leave the step (back to the loading state).
void C_vt_003AC150::Func_6AE80(int a)
{
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    switch (a) {
    case 0:
    case 1:
    case 2: {
        int i = 0;
        m_20 = i;
        m_24 = i;
        for (; i < g_netSession.m_numSlots; i++)
            g_netSession.m_slots[i].m_4D = 0;
        mode->Slot54();
        Enter1();
        break;
    }
    case 3:
        AdvanceMode();
        break;
    case 0x41:
        g_menuFlow.m_state630.m_82 = true;
        if (g_race.mode == 5) {
            g_race.thing = &g_feLoader;
            g_race.state = 6;
        }
        g_menuFlow.SetState(kState_018, 0);
        break;
    case 0x42:
        g_menuFlow.m_state630.m_82 = false;
        if (g_race.mode == 5) {
            g_race.thing = &g_feLoader;
            g_race.state = 6;
        }
        g_menuFlow.SetState(kState_018, 0);
        break;
    }
}

// FUNCTION: 0x0006a970 ?Func_6A970@C_vt_003AC150@@
// The online step's first-form refresh (mode 1): shows the status mask the session's replay type
// calls for (0: the first prompt, 2: the lobby screen, 3 and 4: the status mask screen, 5: the
// status mask plus the finished flag) and hands over to 0x6A130 / 0x6A480.
void C_vt_003AC150::Func_6A970()
{
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    switch (mode->ReplayType()) {
    case 0:
        ((COnlineScreen3ABF84 *)&g_screenMgr.m_s0C18)->SetMask(0x220000);
        Func_6A480(&g_screenMgr.m_s0C18, Slot38AsBool(mode));
        break;
    case 2:
        ((COnlineScreen3ABF84 *)&g_screenMgr.m_s0CA0)->SetMask(FlowLobbyMask());
        Func_6A480(&g_screenMgr.m_s0CA0, (char *)mode == (char *)&g_race + 0x2df44);
        break;
    case 3:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskB(mode));
        Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 4:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskA(mode));
        Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 5: {
        bool done = mode->Slot52();
        unsigned __int64 mask;
        if (done)
            mask = 0x8000800000ui64;
        else
            mask = 0x800000;
        if (*((char *)g_race.current->mode + 0x72))
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        ScreenSetMask(&g_screenMgr.m_s0D28, mask);
        break;
    }
    }
}
