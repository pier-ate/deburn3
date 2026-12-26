// Menu-flow helpers (config/tu_split.csv tu 124, 0x64500-0x66310, .CRT$XCU segment 117:
// headers H1 H2 H3 H5 H4 H6 H7). Only the leading helpers are decompiled so far.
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
#include "core/inobject.h"
#include "frontend/flow.h"
#include "frontend/screens_026.h"
#include "frontend/flowscreens.h"
#include "frontend/loadscreen.h"        // g_frontEndRequest (p3x: its bytes were 14 globals here)
#include "frontend/online/screens_C_vt_003ABECC.h"      // g_calculatedData
#include "game/eventrequest.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "frontend/C_vt_003AB4C0.h"
#include "vehicle/netsnapshot.h"
#include <string.h>

// The object at 0x64920's EAX (flag at +0x2D); the type is not known yet.
struct CFlowCtx2D
{
    char pad00[0x2D];
    bool m_2d;                          // +0x2D
};

#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/fecommon.h"
#include "frontend/p23_fe.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"

// MVP draft (round 65), harness-visible since p568: FlowStepA and the inlined movie-screen activation.
#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/fecommon.h"
#include "frontend/p23_fe.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x00064920
void FlowRequestState(CFlowCtx2D *ctx)
{
    if (ctx->m_2d) {
        g_menuFlow.SetState(kState_0C0, 0);
        return;
    }
    if (g_frontEndRequest.m_inSeries) {
        g_menuFlow.SetState(kState_1A8, 0);
        return;
    }
    if (g_frontEndRequest.m_online) {
        g_frontEndRequest.m_onlinePending = false;
        g_menuFlow.SetState(kState_928, 0);
        return;
    }
    if (!g_frontEndRequest.m_twoPlayers && !g_frontEndRequest.m_teams && !g_frontEndRequest.m_crashParty) {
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

// Flags the state polls (not yet in a header).
extern bool g_fe_4A1D44;                // 0x004A1D44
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
            if (g_frontEndRequest.m_awardsShown) {
                g_menuFlow.SetState(kState_0C0, 0);
                return;
            }
            s->m_2d = true;
        } else {
            s->m_2d = false;
        }
        g_frontEndRequest.m_awardsShown = true;
        if (!g_frontEndRequest.m_countsForProfile) {
            FlowRequestState((CFlowCtx2D *)this);
        } else {
            if (g_frontEndRequest.m_crashEvent || g_frontEndRequest.m_onlineCrashDone)
                s->m_mode = 2;
            else if ((g_frontEndRequest.m_statRows & 8) || g_frontEndRequest.m_onlineRaceDone)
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
                if (g_frontEndRequest.m_onlineRaceDone) {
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
                memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
                g_frontEndRequest.m_onlinePending = false;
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

bool Func_1E5C0(SProfileRecord *record, int skip);     // 0x1E5C0 (record=EAX, skip=EDI; profile_001.cpp)

// The unlock movies FlowStepA/FlowStepB start themselves (case 0); .rdata tables indexed by the list entry.
// (q10x: they and the movies' lengths belong to the movie screen, screens/C_vt_003ABFEC.cpp)
extern const int kPlayMovieA[3];        // 0x0038FF98
extern const int kPlayTextA[3];         // 0x0038FFA4 (0x547 / 0xF90: no title text)
extern const int kPlayHelpA[3];         // 0x0038FFB0
extern const float krEventMovieSeconds; // 0x0056B0E8 (300 frames)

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
    scr.m_fadeTime = krEventMovieSeconds;       // read here, after the loader calls (p495_mix: passing it in hoisted the load)
}

// The fader widget block, call-free; the game's function realigns its stack (`and esp,-16`) although it holds
// no vector, so a dead 16-byte object lives here (R11 / match_m22: not in the body's own scope).
static __forceinline void FlowBFaderSetup()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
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
        text = kPlayTextA[movie];
        v = kPlayMovieA[movie];
        if (movie == 2) {
            g_screenMgr.m_s37E4.m_keepMusic = true;
            g_screenMgr.m_s37E4.m_fadeTime = -1.0f;
            show = false;
        } else {
            g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[kPlayHelpA[movie]], 0, 80.0f);
        }
        break;
    }
    FlowBFader(v);
    if (show)
        g_widgetMgr.m_w6868.Setup(kind, arg);
    FlowBTitle(text);
}

// (q10x) The movie screen's tables and lengths, defined in screens/C_vt_003ABFEC.cpp.
extern const int kPlayMovieB[5];        // 0x0038FE70
extern const int kPlayTextB[5];         // 0x0038FE84
extern const float krIntroMovieSeconds; // 0x0056B0F4 (510 frames)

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
    scr.m_fadeTime = krIntroMovieSeconds;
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
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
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
            int movie = kPlayMovieB[i];
            int text = kPlayTextB[i];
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

// FindCarOfClass has req in EBX: call it through a forceinline wrapper that holds no aligned object (esc44), so the
// aligned step machines keep the game's register for req.
static __forceinline int FindCar(CFrontEndRequest *req, bool plain, int cls, int cur)
{
    return FindCarOfClass(req, plain, cls, cur);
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
bool g_fe_4A1D44 = false;                                // 0x004A1D44
// ==== end of data ====
