// CRaceObj: the global game/race object at 0x004A71A0 (size > 0x2E220).
// Constructed by 0x00015790 from the first .CRT$XCU initializer; owns the 16 game-mode
// objects (see docs/research/classes.md). Field names are placeholders until understood.
//
// Header consolidation: CInput (+0x706C, was the separate global g_input 0x004AE20C), CLapCounter
// (+0x2E0D0, was g_lapCounter 0x004D5270) and the HUD's views of +0x2E070/+0x2E1D0 (g_raceSub,
// g_currentMode, g_raceObj in include/hud/hudwidget.h) are now members; 0x004D4008 is g_feLoader
// (was g_thing).
#ifndef GAME_RACEOBJ_H
#define GAME_RACEOBJ_H

#include "core/defs.h"                 // CgsID
#include "app/feloader.h"
#include "game/input.h"
#include "gamemodes/task.h"
#include "track/lapcounter.h"

class CGameMode;                        // F01 rules object (include/gamemodes/gamemode.h)

// The object CRaceObj::current points at: the active mode/task link (0x004D4798 g_special is
// one, and the front-end loader g_feLoader is stored there too). Polymorphic: the HUD calls
// slot 6 on it (0x51910). Its +0x1B8 is the F01 game-mode rules object (`[[0x4D5370]+0x1B8]`
// slots 36/37 in 0x17310, classes.md section 5); +0x1BC is the owning task. It is not one of the
// F01 objects themselves: those sit only 0x74 bytes apart (+0x2DED0, +0x2DF44).
// Was the HUD's `CGameMode` (hudwidget.h) and a non-polymorphic CLink here.
class CLink
{
public:
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03();
    virtual void V04();
    virtual void V05();
    virtual int  GetLapCount();         // slot 6 (+0x18)

    // +0x70: the vehicle's CgsID (passed to FindVehicleIndex by 0x73AE0). Not a CgsID member: an
    // __int64 would make the class 8-aligned and pad the vptr to 8 bytes, moving every field.
    CgsID      VehicleId() const { return *(const CgsID *)(pad004 + 0x70 - 4); }

    char       pad004[0x1B8 - 4];
    CGameMode *mode;                    // +0x1B8
    CTask     *owner;                   // +0x1BC (e.g. CRaceObj::sub, C_vt_003A962C)
};

struct CEventInfo
{
    char             pad[8];
    unsigned __int64 id;                // 0x08
};

// +0x2E070: the series task, track/series.h's CSeries (vtable 0x3A962C, an I05 task,
// gamemodes/task.h). This is a data view of it without the vtable: CSeries is polymorphic, and a
// member of that type would give CRaceObj (and every harness that defines g_race) a constructor
// and a vtable reference. The comparisons with CLink::owner therefore cast its address.
struct CSeriesView
{
    char        pad[0xC];               // vptr, m_04, m_info
    CEventInfo *event;                  // +0x0C (0x4D521C) CSeries::m_0c
    int         stage;                  // +0x10 (0x4D5220) CSeries::m_stage
};

struct CRaceObj
{
    char        pad0[0x702C];
    bool        padSwitch[0x40];        // 0x702C (0x004AE1CC) per-pad vibration switch (front end)
    CInput      input;                  // 0x706C (0x004AE20C)
    // Not members yet (both would drag their dependencies into every user of this header):
    //   0x28980 the two CPlayerFlow objects, g_playerFlows (race/playerflow.h; polymorphic, so
    //           every harness defining g_race would need the CStateMachine vtable);
    //   0x2A220 the CSaveDevice g_saveDevice (cg1/savedevice.h needs <xtl.h>, which clashes with
    //           the HUD's D3D declarations); the former g_saveMode (0x4D1FC0) is its m_error.
    char        pad1[0x2e070 - 0x706C - sizeof(CInput)];
    CSeriesView series;                 // 0x2e070 (0x004D5210)
    char        pad3[0x2e0d0 - 0x2e070 - sizeof(CSeriesView)];
    CLapCounter lapCounter;             // 0x2e0d0 (0x004D5270)
    char        pad4[0x2e1d0 - 0x2e0d0 - sizeof(CLapCounter)];
    CLink      *current;                // 0x2e1d0 (0x004D5370)
    CFeLoader  *thing;                  // 0x2e1d4 (pending task; set to &g_feLoader)
    bool        quit;                   // 0x2e1d8 (0x004D5378; set by the front-end flows to leave the race)
    char        pad5[0x2e1dc - 0x2e1d9];
    int         feLocalPlayer;          // 0x2e1dc (0x004D537C; -1 = none; was g_fe_4D537C)
    int         fe2E1E0;                // 0x2e1e0 (0x004D5380; cleared by CModeSlots::V02 0x27700 after 300 s idle)
    int         fe2E1E4;               // 0x2e1e4 (0x004D5384; was g_fe_4D5384)
    char        pad7[0x2e214 - 0x2e1e8];
    int         state;                  // 0x2e214
    int         mode;                   // 0x2e218
    bool        flag;                   // 0x2e21c
    char        pad21d;
    bool        b2E21E;                 // 0x2e21e (0x004D53BE; set by flow handlers; was g_race2E21E)

    int  Check2d0();
    void Set2f0(CFeLoader *t);
    bool IsShowingReplay();             // 0x00017310 (this=EAX, ret AL); placeholder name
    bool Is370();
    bool Is390();

    // R1 game batch (src/game/gameobj.cpp). Names are placeholders.
    void Init();                        // 0x00015A60 (this on the stack, ret 4; p245)
    bool StartTask();                   // 0x00016E00 (this=EDI): sound service, current->Start(), frame step
    void UpdateCurrent();               // 0x00017060 (this on the stack, ret 4): net session + current->Update()
    void RenderCurrent();               // 0x000171A0 (this on the stack, ret 4): screen offset, current->Render()
    bool BeginTask();                   // 0x00017250 (this=EAX)
    void SetUsLanguage(const char **globalBank, const char **headBank);   // 0x000173B0 (EAX, ECX, this on the stack)

    // frontend/screens/headdu.cpp (W4B): install a loaded text bank file (Data/Global??.bin as
    // g_textBank at +0x2E18C, Data/Head??.bin at +0x2E190) and relocate its string offsets.
    // this=ECX, data=EAX. MERGE ITEM: the two banks should be fields here.
    bool SetTextBank(void *data);       // 0x00077430
    bool SetHeadBank(void *data);       // 0x00077470

    // p79_game (src/game/gameobj.cpp). Names are placeholders.
    void FrameService();                // 0x000170B0 (this=EDI): net event, sound service, frame-time scale
    void ShutdownRace();                // 0x00016D00 (this=EDI): tears down the audio/session/flow state
    void UpdateFrameFlags();            // 0x00016EF0 (this=ESI): pause/resume bookkeeping around the front end
    // p308_game: the start-up load state machine (this on the stack, ret 4, returns true when done) and one
    // frame of the race object (this on the stack, ret 4). Placeholder names.
    bool LoadStep();                    // 0x00015F10
    void FrameStep();                   // 0x000165F0
};

extern bool     g_paused;               // 0x004A4B90 (first byte of another global)
extern CLink    g_special;              // 0x004D4798
extern CRaceObj g_race;                 // 0x004A71A0

#endif
