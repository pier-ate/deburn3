// The in-race tasks (interface I05, family F02; docs/research/classes.md 4.3): objects inside the
// game object (g_game) that drive one kind of race through eight argument-less virtuals. The task
// the game runs is CB3Game::current (0x4D5370).
//
//   vtable 0x3A9ACC  CB3OnePlayerStage     g_game+0x2D430 (src/app/worldtime.cpp)   single-player race
//   vtable 0x3A9E5C  CB3OnlineStage  g_game+0x2D7C8 (src/app/worldtime.cpp)   online race
//   vtable 0x3A939C  C_vt_003A939C g_game+0x2D5F8 (src/app/C_vt_003A939C.cpp)
//
// Slots 5 (0x1A8B0) and 6 (0x1A8D0) are shared by all three: they are the base class's, defined in
// worldtime.cpp. The layout is game/raceobj.h's CLink (mode at +0x1B8, owner at +0x1BC).
// MERGE ITEM: CTaskLink is CLink; CLink declares placeholder slots V00-V05 returning void, but
// slot 1 and slot 5 return bool, so the classes are kept apart until raceobj.h's owner merges them.
// Slot names are placeholders.
#ifndef APP_RACETASK_H
#define APP_RACETASK_H

#include "core/inobject.h"
#include "core/defs.h"
#include "gamemodes/task.h"

// The game-mode rules object as the tasks see it (the F01 CB3GameMode of gamemodes/gamemode.h).
// MERGE ITEM: gamemode.h declares these slots as void placeholders (V02, V03, V04, V08, V09, V10,
// V56); the return types here are the ones the tasks use.
class CTaskMode
{
public:
    virtual void V00(); virtual void V01();
    virtual void Update();                              // slot 2 (+0x08)
    virtual void Render();                              // slot 3 (+0x0C)
    virtual void Stop();                                // slot 4 (+0x10)
    virtual void V05(); virtual void V06(); virtual void V07();
    virtual bool WantsExit();                           // slot 8 (+0x20)
    virtual bool IsFinished();                          // slot 9 (+0x24)
    virtual int  HudLayout();                           // slot 10 (+0x28) -> CB3HUDManager::m_174
    virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18();
    virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22();
    virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26();
    virtual void V27(); virtual void V28(); virtual void V29(); virtual void V30();
    virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36();
    virtual int  ReplayType();                          // slot 37 (+0x94; 3 = no ghost link)
    virtual void V38(); virtual void V39(); virtual void V40();
    virtual bool ShowsReplayWorld();                    // slot 41 (+0xA4)
    virtual void V42(); virtual void V43(); virtual void V44(); virtual void V45();
    virtual bool CanRestart();                          // slot 46 (+0xB8)
    virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50();
    virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54();
    virtual void V55();
    virtual bool IsPaused(int player);                  // slot 56 (+0xE0)
};

class CTaskLink
{
public:
    virtual void Reset() = 0;                           // slot 0
    // slot 1, 0x00017450 (base, game/gameobj.cpp): starts the race the task was set up for. In no
    // vtable of the image (esc56 dead base-class virtual): the five overrides call it qualified
    // (`CTaskLink::Start()`), which is what keeps its `this` in ECX in the whole-program link (esc681).
    virtual bool Start();
    virtual void Update() = 0;                          // slot 2
    virtual void Render() = 0;                          // slot 3
    virtual void Stop() = 0;                            // slot 4
    virtual bool IsFinished();                          // slot 5, 0x0001A8B0 (base)
    virtual int  GetLapCount();                         // slot 6, 0x0001A8D0 (base)
    virtual void Slot7() = 0;                           // slot 7 (NullFunction 0x20CD0 in most)

    char       pad004[0x1B8 - 4];
    CTaskMode *mode;                                    // +0x1B8
    CTask     *owner;                                   // +0x1BC
    bool       reset;                                   // +0x1C0
};

// 0x3A9ACC: the single-player race.
class CB3OnePlayerStage : public CTaskLink
{
public:
    virtual void Reset();                               // 0x00019FE0
    virtual bool Start();                               // 0x0001A000
    virtual void Update();                              // 0x0001A130
    virtual void Render();                              // 0x0001A6A0
    virtual void Stop();                                // 0x0001A830
    virtual void Slot7() {}                             // NullFunction (0x20CD0)
};

// 0x3A9E5C: the online race (net session 0x572980).
class CB3OnlineStage : public CTaskLink
{
public:
    virtual void Reset();                               // 0x0001A910
    virtual bool Start();                               // 0x0001A930
    virtual void Update();                              // 0x0001AC30
    virtual void Render();                              // 0x0001AD00
    virtual void Stop();                                // 0x0001ADF0
    virtual int  GetLapCount();                         // 0x0001AF30 (worldtime.cpp; returns m_lapCount)
    virtual void Slot7();                               // 0x0001AF20

    char  pad1c4[0x1CC - 0x1C4];
    int   m_lapCount;                                   // +0x1CC
    int   step;                                         // +0x1D0 start-up step (1..0x19)
};

// 0x3A939C: the two-player split-screen race.
class CB3TwoPlayerSplitScreenStage : public CTaskLink
{
public:
    virtual void Reset();                               // 0x00020970
    virtual bool Start();                               // 0x000209A0
    virtual void Update();                              // 0x00020AC0
    virtual void Render();                              // 0x00020B30
    virtual void Stop();                                // 0x00020C70
    virtual void Slot7() {}                             // NullFunction (0x20CD0)

    char  pad1c4[0x1C8 - 0x1C4];
    int   m_1c8;                                        // +0x1C8
    int   m_1cc;                                        // +0x1CC
};

// Race start-up globals (placeholder names; addresses in the comments).
extern int   g_raceStartDelay;          // 0x003FA648 (> 0: Start fails; Stop sets 2)
#define g_raceOver IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA
#define g_raceMusicId IN_OBJECT(g_game, 0x2d0b0, CgsID *)  // 0x004D4250

// Per-race view state at 0x4CFAD0 (g_game+0x28930; placeholder names).
struct CPad;
#define g_racePad IN_OBJECT(g_game, 0x28930, CPad **)  // 0x004CFAD0 the local player's pad
#define g_raceLocalPlayer IN_OBJECT(g_game, 0x28948, char *)  // 0x004CFAE8
#define g_racePad2 IN_OBJECT(g_game, 0x28954, CPad **)  // 0x004CFAF4 the second player's pad (split screen)
#define g_raceLocalPlayer2 IN_OBJECT(g_game, 0x2896c, char *)  // 0x004CFB0C
#define g_raceStartTime IN_OBJECT(g_game, 0x2894c, float *)  // 0x004CFAEC
#define g_raceViewReset IN_OBJECT(g_game, 0x28950, bool *)  // 0x004CFAF0
#define g_raceStartTime2 IN_OBJECT(g_game, 0x28970, float *)  // 0x004CFB10
#define g_raceViewFlag IN_OBJECT(g_game, 0x28974, bool *)  // 0x004CFB14

// g_game fields in its unnamed range (MERGE ITEM: CB3Game members +0x2E1ED, +0x2E1EE, +0x2E1F0).
#define g_race2E1ED IN_OBJECT(g_game, 0x2e1ed, bool *)  // 0x004D538D
#define g_race2E1EE IN_OBJECT(g_game, 0x2e1ee, bool *)  // 0x004D538E
#define g_race2E1F0 IN_OBJECT(g_game, 0x2e1f0, int *)  // 0x004D5390

#define g_40E128 IN_OBJECT(g_vehicleAudioMgr, 0x8, int *)  // 0x0040E128

// Lap count source of the base GetLapCount (placeholder names).
struct CLapSource { char pad[0x3B8]; int laps; };
#define g_735520 IN_OBJECT(g_world, 0x126b20, int *)  // 0x00735520
#define g_735524 IN_OBJECT(g_world, 0x126b24, CLapSource **)  // 0x00735524

// The game-mode objects inside g_game whose HUD state the online task leaves alone.
#ifndef OWN_g_modeA
#define g_modeA IN_OBJECT(g_game, 0x2de5c, char (*)[])  // 0x004D4FFC (g_game+0x2DE5C)
#else
extern char g_modeA[];  // 0x004D4FFC (config/inobject_keep.txt)
#endif
#ifndef OWN_g_modeB
#define g_modeB IN_OBJECT(g_game, 0x2ded0, char (*)[])  // 0x004D5070 (g_game+0x2DED0)
#else
extern char g_modeB[];  // 0x004D5070 (config/inobject_keep.txt)
#endif

// ---- callees owned by other modules (declared here until their owners are decompiled) ----
class CViewCamera;
class CGraphicsManager;
extern CGraphicsManager g_graphicsManager;  // 0x004D6170 (render/graphicsmgr.h)
// b7x: the two views' cameras are places in the graphics manager, not objects of their own
#define g_viewCamera IN_OBJECT(g_graphicsManager, 0x90, CViewCamera *)              // 0x004D6200
#define g_invViewWidth IN_OBJECT(g_graphicsManager, 0x120, float *)                 // 0x004D6290
struct CBoostEffectView;
#define g_boostEffectView IN_OBJECT(g_graphicsManager, 0x1D0, CBoostEffectView *)   // 0x004D6340
struct CRacer;
// 0x00179FD0 SetupBoostFx (ai_018, score/boostfx.h): racer=EAX, view=EBX, fx on the stack (cdecl).
// Declared (view, racer, fx) (esc101): the game's call sites set up EAX before EBX (tools/argorder.py).
// The race tasks pass the view camera and the boost effect block; this is that call.
struct CBoostView;
struct CBoostFx;
void SetupBoostFx(const CBoostView *view, CRacer *racer, CBoostFx *fx);
inline void UpdateBoostEffects(CRacer *racers, CViewCamera *camera, CBoostEffectView *view)
{
    SetupBoostFx((const CBoostView *)camera, racers, (CBoostFx *)view);
}

// The entity manager at 0x0060EA00 (debug/entitymgr.h declares only its clock).
class CB3World
{
public:
    char m_members[0x144388];           // (b6x) the whole object: names for its places are IN_OBJECT macros (core/inobject.h)

    void BeginFrame();                 // 0x001AE2A0 (this=ESI)
    void BeginReplayFrame();            // 0x001AE2F0 (this=ESI)
    void Construct();                 // 0x001A9C50 (this on the stack, ret 4; p245: CB3Game::Init)
    void Update();                 // 0x001AA720 (this on the stack, ret 4; R1: called by CB3Game::UpdateCurrent)
};
extern CB3World g_world;          // 0x0060EA00

#define g_viewCamera2 IN_OBJECT(g_graphicsManager, 0x130, CViewCamera *)            // 0x004D62A0 (split screen)
#define g_invViewWidth2 IN_OBJECT(g_graphicsManager, 0x1C0, float *)                // 0x004D6330
#define g_boostEffectView2 IN_OBJECT(g_graphicsManager, 0x270, CBoostEffectView *)  // 0x004D63E0

void HudBeginBatch();                   // 0x001C72F0 (2D library)
void HudEndBatch();                     // 0x001C6F30 (2D library)
void DrawWorldTime();                   // 0x0001A590 (debug text "World Time %.5f")
void DrawRaceMessages(CRacer *racer);   // 0x0001A1E0 (racer=EAX; countdown and race messages)

extern CViewCamera *g_currentView;      // 0x004D6520 (view being rendered; assets/skeldebug.h's g_cameraHolder)
extern void       *g_currentView2;      // 0x004D6524

extern void *g_feCurrentScreen;         // 0x00557A70 (frontend/screenmgr.h)
#ifndef OWN_g_fe_5A3759
#define g_fe_5A3759 IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759 (frontend/femode.h)
#else
extern bool g_fe_5A3759;  // 0x005A3759 (config/inobject_keep.txt)
#endif
extern int   g_localOwnerId;            // 0x003FA644 (audio/musicstream.h)

#endif
