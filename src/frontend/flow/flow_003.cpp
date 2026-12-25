// Menu-flow helpers (config/tu_split.csv tu 124, 0x64500-0x66310, .CRT$XCU segment 117:
// headers H1 H2 H3 H5 H4 H6 H7). Only the leading helpers are decompiled so far.
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screens_026.h"
#include "frontend/flowscreens.h"       // g_fe_463CE5, g_fe_463D50, g_fe_463C98
#include "frontend/loadscreen.h"        // g_frontEndRequest
#include "frontend/online/screens_C_vt_003ABECC.h"      // g_calculatedData
#include "game/eventrequest.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "frontend/C_vt_003AB4C0.h"
#include "vehicle/netsnapshot.h"
#include <string.h>

// Bytes of g_frontEndRequest the flow helpers poll (+0xD0, +0xD3; not yet in CFrontEndRequest).
// MERGE ITEM: members of CFrontEndRequest (include/frontend/loadscreen.h).
extern bool g_fe_463D48;                // 0x00463D48
extern bool g_fe_463D4B;                // 0x00463D4B

// The object at 0x64920's EAX (flag at +0x2D); the type is not known yet.
struct CFlowCtx2D
{
    char pad00[0x2D];
    bool m_2d;                          // +0x2D
};

// FUNCTION: 0x00064500
// Picks the next menu-flow state from the request flags.
__declspec(noinline) void FlowPickNext()
{
    if (g_fe_463D48) {
        g_menuFlow.SetState(kState_260, 0);
    } else if (g_fe_463D4E) {
        g_menuFlow.SetState(kState_630, 0);
    } else if (!g_fe_463D4D && !g_fe_463D51 && !g_fe_463D4F) {
        g_menuFlow.SetState(kState_260, 0);
    } else {
        g_menuFlow.SetState(kState_100, 0x3D);
    }
}

// The load-confirm flow state's check bytes and the screen state at g_screenMgr+0x3174+4.
extern bool g_fe_463CE6;                // 0x00463CE6 (g_frontEndRequest+0x6E)
#define g_fe_4D423D IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D (g_game+0x2D09D)
extern CStateMachine g_saveFlowMaster;  // 0x003F9A30 (vtable 0x3AAE00)
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
#define kFeBlankText ((const unsigned short *)L"  ")      // 0x38E8A8 (pooled literal)
static const CgsID kFlowSaveIdle   = 0x93CB4D00AA95607Fui64;    // g_saveFlow
static const CgsID kFlowMasterIdle = 0x93D12267889D607Fui64;    // g_saveFlowMaster
#define g_flowSaveScr g_screenMgr.m_s3174
#define g_flowSaveScrState (*(int *)((char *)&g_flowSaveScr + 4))   // 0x0055C508

// An empty helper called from the inner switches' empty cases (likely a trace call compiled out in retail):
// without a call there the compiler folds `switch (g_flowSaveScrState)` away, the game keeps its `sub eax,2`
// tests and the `dec eax` of cases 3 and 4 (esc413, h19c, 0x64580).
static void FlowSaveNop()
{
}

// The shared tail of results 0x31/0x32: sets state 3, tears down the message/help widgets and opens both save flows.
static __forceinline void OpenSaveFlows()
{
    g_flowSaveScrState = 3;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    if (g_widgetMgr.m_w0D08.m_active)
        g_widgetMgr.m_w0D08.Release();
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = kFeBlankText;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
    g_saveFlow.SetState(kFlowSaveIdle, 0);
    g_saveFlowMaster.SetState(kFlowMasterIdle, 0);
}

// FUNCTION: 0x00064580 ?OnMessage@C_vt_003AC10C@@UAEXHHHH@Z
// Matching (h19c 19 -> 0): the three inner state switches have a case 4 like their case 3 (compiled out): two such cases
// keep the first `je` and one `dec eax`, one case alone folds both.
// History: h1l 85 -> 19: results 0x31 and 0x32 leave through `break`, not `return` (0x31's tails become the kept copy, 0x32 jumps back). Left: result 0x30 loses its `je` to the common exit and the case-3 `dec eax`: the game's case 3 holds something the compiler removes only after the branches are laid out (a real store there keeps both: 20). No change: a dead load, an if or a loop or a nested switch over FlowSaveNop, a self store, a parameter store, `__asm {}`, a default arm, either case order, if chains (51). SUPERSEDED history: all instructions match but block layout: the game keeps the first copies of the shared FlowPickNext() call (right after the case-2 SetState arm; ENTER jumps back to it) and of the open-save-flows tail (inside case 0x31; 0x32 jumps into it), we merge both at the last copy; tried: noinline FlowPickNext, goto label pickNext, OpenSaveFlows written twice (needed for the esi=3 constant), goto open; esc413 183 -> 149: results 0x30/0x31/0x32 are `switch (g_flowSaveScrState)` with cases 2 and 3 (the game's `mov eax,[g]; sub eax,2; jne` and the leftover case-3 `dec eax` that 0x31/0x32 cross-jump into), the empty cases calling FlowSaveNop() so the switch survives (173 without it); left: 0x30's `je` to the common exit and its `dec eax` (ours folds both), and the first-copy placement of FlowPickNext and of the 0x31 tails; esc511 149 -> 85: the ENTER arm as an if / else if / else chain puts FlowPickNext at the game's first copy; left: 0x32's `g_flowSaveScrState = 0x10` and OpenSaveFlows tails are kept in 0x32 and 0x31 jumps forward to them (the game keeps 0x31's, 0x32 jumps back); tried for that: both dev tests as if/else chains with no return (either polarity), no change; esc623: only 0x32 as `if (dev == 0 || dev == 0xD) OpenSaveFlows(); else state = 0x10;` (the game's 0x32 shape), identical build)
// The load-confirm flow state (g_menuFlow+0x4D8): forwards screen results to the screen at
// g_screenMgr+0x3174 and, when the memory unit check passes, opens the save flows.
void C_vt_003AC10C::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case 2:
            if (g_fe_4D423D) {
                g_menuFlow.SetState(kState_368, 0);
                return;
            }
            FlowPickNext();
            return;
        case 0x31:
            switch (g_flowSaveScrState) {
            case 2: {
                int dev = g_saveDevice.m_state;
                if (dev != 0 && dev != 0xD) {
                    g_flowSaveScrState = 0x10;
                    break;
                }
                OpenSaveFlows();
                break;
            }
            case 3:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            break;          // not `return`: the copy of the 0x31 / 0x32 tails the game keeps is this one (h1l)
        case 0x30:
            switch (g_flowSaveScrState) {
            case 2:
                return;
            case 3:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            return;
        case 0x2E:
            g_flowSaveScr.Func_70400(0x2E);
            return;
        case 0x32:
            switch (g_flowSaveScrState) {
            case 2: {
                int dev = g_saveDevice.m_state;
                if (dev != 0 && dev != 0xD) {
                    g_flowSaveScrState = 0x10;
                    break;
                }
                OpenSaveFlows();
                break;
            }
            case 3:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            break;
        case 0x35:
            g_flowSaveScr.Func_70400(0x35);
            return;
        case 0x34:
            g_flowSaveScr.Func_70400(0x34);
            return;
        case 0x36:
            g_flowSaveScr.Func_70400(0x36);
            return;
        case 0x37:
            g_flowSaveScr.Func_70400(0x37);
            return;
        case 0x38:
            g_flowSaveScr.Func_70400(0x38);
            return;
        case 0x39:
            g_flowSaveScr.Func_70400(0x39);
            return;
        case 0x3C:
            g_flowSaveScr.Func_70400(0x3C);
            return;
        case 0x3B:
            g_flowSaveScr.Func_70400(0x3B);
            return;
        case 0x2F:
            g_flowSaveScr.Func_70400(0x2F);
            return;
        case 0x3A:
            g_flowSaveScr.Func_70400(0x3A);
            return;
        }
        return;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_saveFlow);
        return;

    case STATEMSG_ENTER:
        // esc511: one if / else if / else chain with no returns in the arms: its FlowPickNext() copy
        // cross-jumps back into case 2's (the game's first copy); `goto pickNext` or an arm with its
        // own `return` placed the shared copy here (149 -> 85)
        if (!g_fe_463CE5 && !g_fe_463CE6)
            FlowPickNext();
        else if (g_gameMode == 4)
            g_menuFlow.SetState(kState_0C0, 0);
        else
            g_flowSaveScr.Activate();
        return;
    }
}

// FUNCTION: 0x00064920
void FlowRequestState(CFlowCtx2D *ctx)
{
    if (ctx->m_2d) {
        g_menuFlow.SetState(kState_0C0, 0);
        return;
    }
    if (g_fe_463D48) {
        g_menuFlow.SetState(kState_1A8, 0);
        return;
    }
    if (g_fe_463D4E) {
        g_fe_463D4B = false;
        g_menuFlow.SetState(kState_928, 0);
        return;
    }
    if (!g_fe_463D4D && !g_fe_463D51 && !g_fe_463D4F) {
        g_menuFlow.SetState(kState_0E0, 0x3D);
        return;
    }
    g_menuFlow.SetState(kState_100, 0x3D);
}

// The state's own fields (C_vt_003AC15C keeps them as padding behind CState): a three-way mode and
// the step counter of each mode.
struct CFlowAwardView
{
    char pad00[0x18];
    int  m_mode;                        // +0x18 which step machine runs: 0 = A, 1 = B, 2 = C
    int  m_stepA;                       // +0x1C
    int  m_stepB;                       // +0x20
    int  m_stepC;                       // +0x24
    int  m_28;                          // +0x28
    char m_2c;                          // +0x2C
    bool m_2d;                          // +0x2D
    bool m_2e;                          // +0x2E the screens finished
};

// Flags and tables the state polls (not yet in a header).
extern bool g_fe_463CE8;                // 0x00463CE8
extern bool g_fe_463CE9;                // 0x00463CE9
extern bool g_fe_464015;                // 0x00464015
extern bool g_fe_4A1D44;                // 0x004A1D44
extern bool g_profileCopyB[0x58 * 4 + 2];   // 0x0044D4B8 the copy of the unlocked tables
#define g_raceSetupPlayer IN_OBJECT(g_game, 0x2d0cb, char *)  // 0x004D426B

// The three step machines (FlowStepB/C not decompiled yet; each realigns the stack to 16).
void __stdcall FlowStepA(C_vt_003AC15C *state);     // 0x64BD0 (switch on m_stepA)
void __stdcall FlowStepB(C_vt_003AC15C *state);     // 0x655A0 (switch on m_stepB)
void __stdcall FlowStepC(C_vt_003AC15C *state);     // 0x65BF0 (switch on m_stepC)

// FUNCTION: 0x000649e0 ?OnMessage@C_vt_003AC15C@@UAEXHHHH@Z
// esc106: the ENTER arm's FlowRequestState copy is an if/else arm falling to the end (no `return`), like the
// NOTIFY copy, so the two merge at the NOTIFY one (laid out first); with `return` ours kept the ENTER copy.
// The race-award flow state (g_menuFlow+0x260). Entering it (from the awards, +0x948, or from any
// other state) picks which step machine runs; a finished one applies the profile and moves on.
void C_vt_003AC15C::OnMessage(int msg, int a, int b, int c)
{
    CFlowAwardView *s = (CFlowAwardView *)this;
    switch (msg) {
    case STATEMSG_ENTER:
        if (b == (int)&g_menuFlow + 0x948) {
            if (g_fe_464015) {
                g_menuFlow.SetState(kState_0C0, 0);
                return;
            }
            s->m_2d = true;
        } else {
            s->m_2d = false;
        }
        g_fe_464015 = true;
        if (!g_fe_463CE5) {
            FlowRequestState((CFlowCtx2D *)this);
        } else {
            if (g_fe_463D50 || g_fe_463CE9)
                s->m_mode = 2;
            else if ((g_fe_463C98 & 8) || g_fe_463CE8)
                s->m_mode = 0;
            else
                s->m_mode = 1;
            s->m_stepA = 0;
            s->m_stepB = 0;
            s->m_stepC = 0;
            s->m_28 = -1;
            s->m_2c = 0;
            s->m_2e = 0;
            switch (s->m_mode) {
            case 2:
                FlowStepC(this);
                break;
            case 1:
                FlowStepB(this);
                break;
            default:
                FlowStepA(this);
                break;
            }
        }
        break;

    case STATEMSG_NOTIFY:
        switch (b) {
        case 0:
        case 2:
            switch (s->m_mode) {
            case 2:
                FlowStepC(this);
                if (!s->m_2e)
                    return;
                if (g_fe_463CE8) {
                    s->m_28 = -1;
                    s->m_2c = 0;
                    s->m_2e = 0;
                    s->m_mode = 0;
                    FlowStepA(this);
                }
                break;
            case 1:
                FlowStepB(this);
                break;
            default:
                FlowStepA(this);
                break;
            }
            if (s->m_2e) {
                ApplyProfile(g_profile);
                bool hud = g_fe_4A1D44;
                memcpy(g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
                g_fe_463D4B = false;
                if (hud) {
                    g_fe_4A1D44 = false;
                    g_menuFlow.SetState(kState_3B0, 0);
                    return;
                }
                ApplyProfile(g_profile);
                if (g_raceSetupPlayer > 0)
                    g_eventRequest.Start();
                else
                    FlowRequestState((CFlowCtx2D *)this);
            }
            break;
        }
        break;
    }
}

#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/fecommon.h"
#include "frontend/p23_fe.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"

bool Func_1E5C0(SProfileRecord *record, int skip);     // 0x1E5C0 (record=EAX, skip=EDI; profile_001.cpp)

// The unlock movies FlowStepA/FlowStepB start themselves (case 0); .rdata tables indexed by the list entry.
static const int kFlowMovieA[3] = { 0x20, 0x21, 0x22 };            // 0x0038FF98
static const int kFlowMovieTextA[3] = { 0xF90, 0xF90, 0xD3E };     // 0x0038FFA4 (0x547 / 0xF90: no title text)
static const int kFlowMovieHelpA[3] = { 0xC38, 0xC39, 0xF90 };     // 0x0038FFB0
float g_feMovieFadeA = 10.0100107f;     // 0x0056B0E8 (runtime-set 300 / 29.97 in the game)

// The car-unlock screen at g_screenMgr+0x37D0 (0x55CB60): 0x71000 (this=EAX; car id, colour byte and kind on
// the stack). Defined in src/frontend/screens/moviegains.cpp (p465_mix); returns true.
struct CCarUnlockScreen
{
    bool Show(CgsID car, int colour, int kind);
};

// The movie-screen activation FlowStepB inlines twice (cases 0 and 11). setupMode < 0: no
// C_vt_003AB478::Setup call; help NULL: no help line.
static __forceinline void FlowBBegin()
{
    C_vt_003ABEFC &scr = g_screenMgr.m_s37E4;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = *(int *)((char *)&g_frontEnd + 0x23C);
    if (loaderState != 0x18 && loaderState != 1) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
    }
    scr.m_fadeTime = g_feMovieFadeA;        // read here, after the loader calls (p495_mix: passing it in hoisted the load)
}

// FindCarOfClass has req in EBX: call it through a forceinline wrapper that holds no aligned object (esc44), so the
// aligned step machines keep the game's register for req.
static __forceinline int FindCar(CFrontEndRequest *req, bool plain, int cls, int cur)
{
    return FindCarOfClass(req, plain, cls, cur);
}

// The fader widget block, call-free; the game's function realigns its stack (`and esp,-16`) although it holds
// no vector, so a dead 16-byte object lives here (R11 / match_m22: not in the body's own scope).
static __forceinline void FlowBFaderSetup()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFlag_55927D;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feTexDict.m_layers[hi].mode = 0x10;
    g_feTexDict.m_layers[lo].mode = 8;
}

static __forceinline void FlowBFader(int movie)
{
    FlowBFaderSetup();
    g_widgetMgr.m_w0000.Start(0);
    g_widgetMgr.m_w0000.Update();
    *(int *)((char *)&g_frontEnd + 0x240) = movie;
    g_widgetMgr.m_w0D80.Func_D4700(0, 3);
    g_screenMgr.m_s37E4.m_skippable = false;
}

static __forceinline void FlowBTitle(int text)
{
    C_vt_003ABEFC &scr = g_screenMgr.m_s37E4;
    if (scr.m_keepMusic)
        g_widgetMgr.m_w7580.Func_C3370(false);
    if (text != 0x547 && text != 0xF90)
        g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[text]);
    else
        FeTitleSetStyle(&g_widgetMgr.m_w0A98, 5);
    g_widgetMgr.m_w0A7C.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// CMovieScreen::Play (0x782F0) for the two kinds the step machines show themselves: 8 = the unlock movies, 9 = the
// profile's list. The kind is a constant at every call; the switch it leaves behind keeps `v` a value of its own
// (h10c: the game's early `lea edi,[esi+0x23]` in FlowStepA / B / C).
static __forceinline void FlowBMovie(int movie, int kind)
{
    int text = 0x547;                   // no title text
    bool show = true;
    int v;
    FlowBBegin();
    int arg = movie;
    switch (kind) {
    case 9:
        text = 0xCA4;
        if (movie < 2)
            movie = 1 - movie;
        v = movie + 0x23;
        break;
    case 8:
        text = kFlowMovieTextA[movie];
        v = kFlowMovieA[movie];
        if (movie == 2) {
            g_screenMgr.m_s37E4.m_keepMusic = true;
            g_screenMgr.m_s37E4.m_fadeTime = -1.0f;
            show = false;
        } else {
            g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[kFlowMovieHelpA[movie]], 0, 80.0f);
        }
        break;
    }
    FlowBFader(v);
    if (show)
        g_widgetMgr.m_w6868.Setup(kind, arg);
    FlowBTitle(text);
}

// FUNCTION: 0x000655a0 ?FlowStepB@@YGXPAVC_vt_003AC15C@@@Z
// h10c 15 -> 0: the last case is an inlined copy of CMovieScreen::Play (0x782F0) with a constant kind (FlowBMovie), and
// the list entry is read back through the parameter. Older history (esc579: 15 kept (same residue in FlowStepA/C); the game gives idx ESI and splits it at Start's this=ESI with `lea edi,[esi+0x23]`; tried split/re-read of the m_28 store (41/15), ternary, arg declared first, `&& s`, movie local, `idx += 0x23`, by-reference fader param, arg before FlowBBegin (34), block copy (43); permuter 417 variants 15; ltcg-matching.md "esc579"; esc251: 278 -> 15 with decompdecomp's body (unlock->Show per case instead of a shared goto tail, FindCarOfClass called directly, text/movie locals, the 0x13 idx/arg pair) and its stand-ins (FindCarOfClass/SetHelpOne in .stepb.cpp, .standins.cpp); left: the last case's idx takes EBX where the game uses ESI (arg EBX), same as FlowStepA/C; tried m = 1 - idx (keeping idx as arg): 43; esc288: arg as the live-across variable with idx the copy (43), a separate movie variable (43). It is one choice: the game's idx in ESI must leave ESI before Start (this=ESI), hence its early `lea edi,[esi+0x23]`; ours keeps idx in EBX (s's register, dead after the m_28 store) and adds 0x23 late)
// f4d: 15 kept, 26 more forms on FlowStepC's copy of the block (same residue in all three). The optimiser canonicalises
// every source spelling of `movie = idx + 0x23` to one IL: the add is sunk past Start/Update to the store (ours:
// `add ebx,0x23` after the calls), so idx is live across Start (this=ESI) and cannot have ESI. Identical code (15) from:
// idx as the function's `i` (FlowStepC already has it), a function-scope `movie` (and `setup`) shared with case 0, the
// fader block written out with a named `int movie` before it, a `const int &` fader parameter (temporary or named
// local), an `int &` flip helper, `(unsigned)` sum, `if (arg < 2) i = 1 - arg`, and `i` killed after the sum (`i = arg`
// / `i = 0`, Setup(9, i)). Worse: arg copied before FlowBBegin 33, arg read from m_28 with idx the copy 50, flip on a
// `movie` copy with idx passed to Setup 50, a returning flip helper / ternary 66, two-armed `movie =` 64. So the game's
// early `lea edi,[esi+0x23]` is not reachable by renaming or re-scoping the three values; what keeps the sum out of
// the store in the game's IL is unknown (case 0's `movie` is a table load, which cannot sink, and matches).
// f38l (15, unchanged; FlowStepA / FlowStepC not rebuilt, same block): a block boundary between the sum and the store
// was tested as a test of a fader field FlowBFaderSetup has just stored around Start(0) (m_active, m_0B, m_style,
// m_68, also around Start + Update): the test is not folded, 81-143 (build/agent_f38l/s655a0_a.py).
// The prologue now agrees (stdcall with the state on the stack via CONV_STACK, `and esp,-16` frame from a dead CVec4 in the call-free
// fader block FlowBFaderSetup, jump table, switch of 12 cases). Still differs: the stand-in NextList6/3/2 (harness/frontend/flow/
// flow_003.stepb.cpp) gets req=EDI/cur=ESI where the game has req=ESI/cur=EDI (use counts swapped in three variants), the case-0
// movie block is scheduled differently (the game keeps the setup flag in BL and the -1.0 constant in XMM6; ours spills the flag to
// the stack), and the globals are loaded in another order. Not yet compared past the case-0 block.
// The award step machine of mode 1 (C_vt_003AC15C): each call shows the next post-race screen and
// returns; a step whose list is empty falls through to the next. 0: unlock movies; 1..5, 7, 9: the car
// of a class the race unlocked (0x71000); 6, 10: movie screen Play; 8: BURNOUT POINTS; 11: the profile's
// unlock movie; then m_2e (done).
void __stdcall FlowStepB(C_vt_003AC15C *state)
{
    CONV_STACK(state);
    CFlowAwardView *s = (CFlowAwardView *)state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)((char *)&g_screenMgr + 0x37D0);
    int i;

    switch (s->m_stepB) {
    case 0:
        i = NextList6(req, s->m_28, g_fe_4A1D44);
        s->m_28 = i;
        if (i >= 0) {
            FlowBMovie(i, 8);
            return;
        }
        s->m_stepB = 1;
        // fall through
    case 1:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 9, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 2;
    case 2:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 7, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 3;
    case 3:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 3, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 4;
    case 4:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 2, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 5;
    case 5:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 6, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 6;
    case 6:
        s->m_28 = NextList3(req, s->m_28, g_fe_4A1D44);
        if (s->m_28 >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(s->m_28, 4, 0);
            return;
        }
        s->m_stepB = 7;
    case 7:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 0xD, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 8;
    case 8:
        s->m_stepB = 9;
        Func_76430(&g_screenMgr.m_s37E0, 0);       // BURNOUT POINTS
        return;
    case 9:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 4, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 8); return; }
        s->m_stepB = 10;
    case 10: {
        int prev = s->m_28;
        s->m_28 = NextList2(req, prev, g_fe_4A1D44);
        if (s->m_28 >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(s->m_28, 3, 0);
            return;
        }
        if (prev != -1)
            break;
        s->m_stepB = 11;
    }
    case 11:
        if (s->m_28 == -1 && Func_1E5C0(g_profile, *(int *)((char *)&g_eventRequest + 0xE0))
            && req->m_398 != -1) {
            s->m_28 = req->m_398;
            FlowBMovie(((CFlowAwardView *)state)->m_28, 9);     // read back through the parameter: its own register
            return;
        }
        break;
    default:
        return;
    }
    s->m_2e = true;
}

// Func_1E180 0x1E180 (profile_001.cpp, the unlock-movie count): declared in game/savegame.h (SProfileArg by value).

// The title block of the last unlock movie (case 8 of FlowStepC with list entry 0): style 7, fixed text.
static __forceinline void FlowCTitle()
{
    C_vt_003ABEFC &scr = g_screenMgr.m_s37E4;
    if (scr.m_keepMusic)
        g_widgetMgr.m_w7580.Func_C3370(false);
    g_widgetMgr.m_w0A98.SetText(7, g_textBank->strings[0xCA3]);
    g_widgetMgr.m_w0A7C.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// FUNCTION: 0x00065bf0 ?FlowStepC@@YGXPAVC_vt_003AC15C@@@Z
// h10c 15 -> 0 with FlowBMovie, as FlowStepB. Older history (esc579: 15, the FlowStepB idx/ESI split residue, see its note; esc251: 245 -> 15 with decompdecomp's body and stand-ins (see FlowStepB); older note: structure, jump table and every call agree; registers differ: the NextList6 result is kept in EDI where the game uses ESI, the case-0 setup flag lives on the stack instead of BL, and FindCarOfClass (stand-in) gets req=EDI/cls=ECX instead of req=EBX/cls=EDI; tried: NextList stand-in use counts (req ESI/cur EDI now right), FindCarOfClass forceinline wrapper, reading g_feMovieFadeA inside FlowBBegin (fixed the hoisted load), FindCarOfClass stand-in use counts)
// The award step machine of mode 2 (C_vt_003AC15C): like FlowStepB with a shorter list of cars (classes 9, 8,
// 0xA, 0xE), the BURNOUT POINTS screen (mode 2) and the movie screen of NextList4, then the profile's last
// unlock movie (list entry 0 counts the profile's movies).
void __stdcall FlowStepC(C_vt_003AC15C *state)
{
    CONV_STACK(state);
    CFlowAwardView *s = (CFlowAwardView *)state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)((char *)&g_screenMgr + 0x37D0);
    int i;

    switch (s->m_stepC) {
    case 0:
        i = NextList6(req, s->m_28, g_fe_4A1D44);
        s->m_28 = i;
        if (i >= 0) {
            FlowBMovie(i, 8);
            return;
        }
        s->m_stepC = 1;
        // fall through
    case 1:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 9, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepC = 2;
    case 2:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 8, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepC = 3;
    case 3:
        s->m_stepC = 4;
        Func_76430(&g_screenMgr.m_s37E0, 2);       // BURNOUT POINTS
        return;
    case 4:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 0xA, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 7); return; }
        s->m_stepC = 5;
    case 5:
        s->m_28 = NextList4(req, s->m_28, g_fe_4A1D44);
        if (s->m_28 >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(s->m_28, 5, 0);
            return;
        }
        s->m_stepC = 6;
    case 6:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 0xE, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 7); return; }
        s->m_stepC = 8;
    case 8: {
        SProfileRecord *profile = g_profile;
        if (s->m_28 == -1 && Func_1E5C0(profile, *(int *)((char *)&g_eventRequest + 0xE0))
            && req->m_398 != -1) {
            if ((s->m_28 = req->m_398) == 0) {
                int last = s->m_28 = Func_1E180(ProfileArg(profile)) - 1;
                FlowBBegin();
                FlowBFader(0x24);
                g_widgetMgr.m_w6868.Setup(0xB, last);
                FlowCTitle();
                return;
            }
            FlowBMovie(s->m_28, 9);
            return;
        }
        break;
    }
    default:
        return;
    }
    s->m_2e = true;
}

// MVP draft (round 65), harness-visible since p568: FlowStepA and the inlined movie-screen activation.
#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/fecommon.h"
#include "frontend/p23_fe.h"
#include "frontend/widgetmgr.h"

static const int kFlowMovieB[5] = { 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };            // 0x0038FE70
static const int kFlowMovieTextB[5] = { 0xCA5, 0xCA6, 0xCA7, 0xCA8, 0xCA9 };   // 0x0038FE84
// The movie screen's fade-in times: runtime-set .data floats (zero in the image), values dumped from the
// running original at FlowStepA (round 65 o1): 0x41202901 (300 / 29.97) and 0x418822DA (510 / 29.97).
float g_feMovieFadeB = 17.0170174f;     // 0x0056B0F4

// FlowBBegin with the second fade-in time (FlowStepA case 1).
static __forceinline void FlowABeginB()
{
    C_vt_003ABEFC &scr = g_screenMgr.m_s37E4;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = *(int *)((char *)&g_frontEnd + 0x23C);
    if (loaderState != 0x18 && loaderState != 1) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
    }
    scr.m_fadeTime = g_feMovieFadeB;
}

// The movie-screen activation FlowStepA inlines three times (cases 0, 1, 0x13; CMovieScreen::Play 0x782F0 has
// the same body). setupMode < 0: no C_vt_003AB478::Setup call; help NULL: no help line.
// esc251: FlowStepA now spells it out with FlowBBegin/FlowABeginB + FlowBFader + FlowBTitle (decompdecomp's body);
// this one-call form is kept as the readable summary.
static __forceinline void FlowStartMovie(int movie, int text, float fadeTime, bool keepMusic, const unsigned short *help,
                           int setupMode, int setupArg)
{
    C_vt_003ABEFC &scr = g_screenMgr.m_s37E4;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = *(int *)((char *)&g_frontEnd + 0x23C);
    if (loaderState != 0x18 && loaderState != 1) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
    }
    scr.m_fadeTime = fadeTime;
    if (keepMusic) {
        scr.m_keepMusic = true;
        scr.m_fadeTime = -1.0f;
    }
    if (help)
        g_widgetMgr.m_w0D08.SetHelpOne(help, 0, 80.0f);
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFlag_55927D;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feTexDict.m_layers[hi].mode = 0x10;
    g_feTexDict.m_layers[lo].mode = 8;
    fader.Start(0);
    fader.Update();
    *(int *)((char *)&g_frontEnd + 0x240) = movie;
    g_widgetMgr.m_w0D80.Func_D4700(0, 3);
    scr.m_skippable = false;
    if (setupMode >= 0)
        g_widgetMgr.m_w6868.Setup(setupMode, setupArg);
    if (scr.m_keepMusic)
        g_widgetMgr.m_w7580.Func_C3370(false);
    if (text != 0x547 && text != 0xF90)
        g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[text]);
    else
        FeTitleSetStyle(&g_widgetMgr.m_w0A98, 5);
    g_widgetMgr.m_w0A7C.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// FUNCTION: 0x00064bd0 ?FlowStepA@@YGXPAVC_vt_003AC15C@@@Z
// h10c 15 -> 0 with FlowBMovie, as FlowStepB. Older history (esc579: 15, the FlowStepB idx/ESI split residue, see its note; esc251: 1364 -> 15 with decompdecomp's body (CONV_STACK(state), FlowBBegin/FlowABeginB + FlowBFader + FlowBTitle spelt out instead of FlowStartMovie, unlock->Show per case, the 0x10 loop with cur/n locals) and its stand-ins (.standins.cpp: FindGoalSlot/NextList0/1/5/C_vt_003AC064::Show; .stepb.cpp FindCarOfClass + SetHelpOne XmmBusy6); left: case 0x13's idx takes EBX where the game uses ESI. Origin: MVP draft round 65; stdcall(state), ret 4, `and esp,-16` frame, jump table 0x65550)
// The award step machine (mode 0 of C_vt_003AC15C): each call shows the next post-race screen and returns; a
// step whose list is empty falls through to the next. 0/1: unlock movies; 2..7, 9, 0xB, 0xD, 0xF, 0x11: the
// car of a class the race unlocked (0x71000); 8, 0xE, 0x12: movie screen Play; 0xA: BURNOUT POINTS, 0xC:
// TAKEDOWN BREAKDOWN; 0x10: the goal screens; 0x13: the profile's unlock movie; then m_2e (done).
void __stdcall FlowStepA(C_vt_003AC15C *state)
{
    CONV_STACK(state);
    CFlowAwardView *s = (CFlowAwardView *)state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)((char *)&g_screenMgr + 0x37D0);
    int i;

    switch (s->m_stepA) {
    case 0:
        i = NextList6(req, s->m_28, g_fe_4A1D44);
        s->m_28 = i;
        if (i >= 0) {
            FlowBMovie(i, 8);
            return;
        }
        s->m_stepA = 1;
        // fall through
    case 1:
        i = NextList5(req, s->m_28, g_fe_4A1D44);
        s->m_28 = i;
        if (i >= 0) {
            FlowABeginB();
            int movie = kFlowMovieB[i];
            int text = kFlowMovieTextB[i];
            FlowBFader(movie);
            FlowBTitle(text);
            return;
        }
        s->m_stepA = 2;
        // fall through
    case 2:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 1, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 3;
    case 3:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 9, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 4;
    case 4:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 7, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 5;
    case 5:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 3, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 6;
    case 6:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 2, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 7;
    case 7:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 6, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 8;
    case 8:
        s->m_28 = NextList3(req, s->m_28, g_fe_4A1D44);
        if (s->m_28 >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(s->m_28, 4, 0);
            return;
        }
        s->m_stepA = 9;
    case 9:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 0xD, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 0xA;
    case 0xA:
        s->m_stepA = 0xB;
        Func_76430(&g_screenMgr.m_s37E0, 0);       // BURNOUT POINTS
        return;
    case 0xB:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 4, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 8); return; }
        s->m_stepA = 0xC;
    case 0xC:
        s->m_stepA = 0xD;
        Func_76430(&g_screenMgr.m_s37E0, 1);       // TAKEDOWN BREAKDOWN
        return;
    case 0xD:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 5, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 9); return; }
        s->m_stepA = 0xE;
    case 0xE:
        s->m_28 = NextList1(req, s->m_28, g_fe_4A1D44);
        if (s->m_28 >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(s->m_28, 2, 0);
            return;
        }
        s->m_stepA = 0xF;
    case 0xF:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 0xB, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 9); return; }
        s->m_stepA = 0x10;
    case 0x10:
        for (i = s->m_28 + 1; i < 4; ) {
            if (!s->m_2c && FindGoalSlot(req, -1, i, g_fe_4A1D44) >= 0) {
                g_screenMgr.m_s0D88.Show(s->m_28 + 1);
                s->m_2c = 1;
                return;
            }
            int cur = s->m_28;
            if (NextList0(req, cur, g_fe_4A1D44) == i) {
                ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(i, 1, 0);
                s->m_28++;
                s->m_2c = 0;
                return;
            }
            int n = cur + 1;
            s->m_28 = n;
            s->m_2c = 0;
            i = n + 1;
        }
        s->m_28 = -1;
        s->m_stepA = 0x11;
    case 0x11:
        if ((i = s->m_28 = FindCarOfClass(req, g_fe_4A1D44, 0xC, s->m_28)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 9); return; }
        s->m_stepA = 0x12;
    case 0x12: {
        int prev = s->m_28;
        s->m_28 = NextList2(req, prev, g_fe_4A1D44);
        if (s->m_28 >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(s->m_28, 3, 0);
            return;
        }
        if (prev != -1)
            break;
        s->m_stepA = 0x13;
    }
    case 0x13:
        if (s->m_28 == -1 && Func_1E5C0(g_profile, *(int *)((char *)&g_eventRequest + 0xE0))
            && req->m_398 != -1) {
            s->m_28 = req->m_398;
            FlowBMovie(((CFlowAwardView *)state)->m_28, 9);     // read back through the parameter: its own register
            return;
        }
        break;
    default:
        return;
    }
    s->m_2e = true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
bool g_fe_463CE6;                                        // 0x00463CE6
bool g_fe_463CE8;                                        // 0x00463CE8
bool g_fe_463CE9;                                        // 0x00463CE9
bool g_fe_463D48;                                        // 0x00463D48
bool g_fe_463D4B;                                        // 0x00463D4B
bool g_fe_4A1D44;                                        // 0x004A1D44
// ==== end of data ====
