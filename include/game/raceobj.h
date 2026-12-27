// CB3Game: the global game/race object at 0x004A71A0 (size > 0x2E220).
// Constructed by 0x00015790 from the first .CRT$XCU initializer; owns the 16 game-mode
// objects (see docs/research/classes.md). Field names are placeholders until understood.
//
// Header consolidation: CInput (+0x706C, was the separate global g_input 0x004AE20C), CLapCounter
// (+0x2E0D0, was g_lapCounter 0x004D5270) and the HUD's views of +0x2E070/+0x2E1D0 (g_raceSub,
// g_currentMode, g_game in include/hud/hudwidget.h) are now members; 0x004D4008 is g_frontEnd
// (was g_thing).
#ifndef GAME_RACEOBJ_H
#define GAME_RACEOBJ_H

#include "core/inobject.h"
#include "core/defs.h"                 // CgsID
#include "assets/idlist.h"              // CIdList (trackList)
#include "game/eventrequest.h"          // CRaceSetup (crashSetup2P)
#include "app/feloader.h"
#include "game/input.h"
#include "gamemodes/task.h"
#include "track/lapcounter.h"

class CB3GameMode;                        // F01 rules object (include/gamemodes/gamemode.h)

// The object CB3Game::current points at: the active mode/task link (0x004D4798 g_special is
// one, and the front-end loader g_frontEnd is stored there too). Polymorphic: the HUD calls
// slot 6 on it (0x51910). Its +0x1B8 is the F01 game-mode rules object (`[[0x4D5370]+0x1B8]`
// slots 36/37 in 0x17310, classes.md section 5); +0x1BC is the owning task. It is not one of the
// F01 objects themselves: those sit only 0x74 bytes apart (+0x2DED0, +0x2DF44).
// Was the HUD's `CB3GameMode` (hudwidget.h) and a non-polymorphic CLink here.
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
    CB3GameMode *mode;                    // +0x1B8
    CTask     *owner;                   // +0x1BC (e.g. CB3Game::sub, C_vt_003A962C)
};

struct CEventInfo
{
    char             pad[8];
    unsigned __int64 id;                // 0x08
};

// +0x2E070: the series task, track/series.h's CSeries (vtable 0x3A962C, an I05 task,
// gamemodes/task.h). This is a data view of it without the vtable: CSeries is polymorphic, and a
// member of that type would give CB3Game (and every harness that defines g_game) a constructor
// and a vtable reference. The comparisons with CLink::owner therefore cast its address.
struct CSeriesView
{
    char        pad[0xC];               // vptr, m_04, m_info
    CEventInfo *event;                  // +0x0C (0x4D521C) CSeries::m_0c
    int         stage;                  // +0x10 (0x4D5220) CSeries::m_stage
};

struct CB3Game
{
    CB3Game() {}                        // dp1: puts g_game into LTCG's block of start-up objects, as in the game; its real constructor 0x15790 is ConstructRaceObj
    char        pad0[0x702C];
    // CGameOptions (input/options.h) is 0x7000..0x7040; padSwitch is its rumble[4] (+0x2C) and the
    // bytes after it (C_vt_003AC114 reads [0x13]).
    bool        padSwitch[0x14];        // 0x702C (0x004AE1CC) per-pad vibration switch (front end)
    // esc91: the frame clock block (Init 0x15A60, Update 0x165F0), real members since store order
    // follows aliasing (esc87 rule).
    int         clock7040[5];           // 0x7040 cleared by Init / Update
    int         frameCount7054;         // 0x7054 copy of g_frameCount
    int         clock7058;              // 0x7058 = 1
    float       frameStep705C;          // 0x705C g_frameStep
    float       clock7060;              // 0x7060
    int         clock7064;              // 0x7064 = 1
    bool        clock7068;              // 0x7068
    char        pad7069[3];
    CInput      input;                  // 0x706C (0x004AE20C)
    // Not members yet (both would drag their dependencies into every user of this header):
    //   0x28980 the two CPlayerFlow objects, g_playerFlows (race/playerflow.h; polymorphic, so
    //           every harness defining g_game would need the CStateMachine vtable);
    //   0x2A220 the CSaveDevice g_saveDevice (cg1/savedevice.h needs <xtl.h>, which clashes with
    //           the HUD's D3D declarations); the former g_saveMode (0x4D1FC0) is its m_error.
    char        pad1[0x28930 - 0x706C - sizeof(CInput)];
    // esc91: the two local players' name slots (Init 0x15A60, LoadStep 0x15F10, Update 0x165F0).
    char       *slot0Entry;             // 0x28930 g_onlinePlayersTable entry
    short       slot0Name[10];          // 0x28934
    int         slot0Pad;               // 0x28948 pad index
    float       slot0Time;              // 0x2894C g_audioTime
    bool        slot0Active;            // 0x28950
    char        pad28951[3];
    char       *slot1Entry;             // 0x28954
    short       slot1Name[10];          // 0x28958
    int         slot1Pad;               // 0x2896C
    float       slot1Time;              // 0x28970
    bool        slot1Active;            // 0x28974
    char        pad28975[0x2AE38 - 0x28975];
    // esc91: the start-up load buffers and flags (LoadStep 0x15F10).
    int         idLo;                   // 0x2AE38 random seed / id (Init 0x02B9D6F8FD462907)
    int         idHi;                   // 0x2AE3C
    int         globalTxdBuf;           // 0x2AE40 Data/Global.txd lock
    bool        globalTxdLoaded;        // 0x2AE44
    char        pad2AE45[3];
    int         prgData;                // 0x2AE48 the relocated Data/PrgData.bin
    bool        textBankLoaded;         // 0x2AE4C
    bool        headBankLoaded;         // 0x2AE4D
    bool        prgDataLoaded;          // 0x2AE4E
    bool        icoLoaded;              // 0x2AE4F Data/EALogin.ico
    char        pad2AE50[0x10];
    char        vehicleList[0x1000];    // 0x2AE60 pveh/vlist.bin
    // esc131: the track list as a member (was the separate global g_trackList 0x004D3000). The game
    // addresses it and crashSetup2P from the one base 0x4A71A0: 0x5FB20 schedules its loads only
    // when both are members (esc130 experiment).
    CIdList     trackList;              // 0x2BE60 (0x004D3000) Tracks/tlist.bin
    char        pad2CA68[0x2CE60 - 0x2BE60 - sizeof(CIdList)];
    bool        vehicleListLoaded;      // 0x2CE60
    bool        trackListLoaded;        // 0x2CE61
    bool        b2CE62;                 // 0x2CE62
    // Also inside this range, as IN_OBJECT macros of game/eventrequest.h: g_tracker (0x2D0F0, 0x004D4290), g_crashSetup1P
    // (0x2D430, 0x004D45D0) and g_onlineSetup (0x2D7C8, 0x004D4968). g_special (CLink, 0x004D4798) is crashSetup2P's address.
    char        pad2CE63[0x2D5F8 - 0x2CE63];
    CRaceSetup  crashSetup2P;           // 0x2D5F8 (0x004D4798) two-player team-crash set-up
    char        pad2D7B8[0x2e070 - 0x2D5F8 - sizeof(CRaceSetup)];
    CSeriesView series;                 // 0x2e070 (0x004D5210)
    char        pad3[0x2e0d0 - 0x2e070 - sizeof(CSeriesView)];
    CLapCounter lapCounter;             // 0x2e0d0 (0x004D5270)
    char        pad4[0x2e188 - 0x2e0d0 - sizeof(CLapCounter)];
    bool        b2E188;                 // 0x2e188 set by Init
    char        pad2E189[3];
    void       *textBank;               // 0x2e18c g_textBank's file (Data/Global??.bin)
    void       *headBank;               // 0x2e190 Data/Head??.bin
    char        pad2E194[0x2e1d0 - 0x2e194];
    CLink      *current;                // 0x2e1d0 (0x004D5370)
    CB3FrontEnd  *thing;                  // 0x2e1d4 (pending task; set to &g_frontEnd)
    bool        quit;                   // 0x2e1d8 (0x004D5378; set by the front-end flows to leave the race)
    char        pad5[0x2e1dc - 0x2e1d9];
    int         feLocalPlayer;          // 0x2e1dc (0x004D537C; -1 = none; was g_fe_4D537C)
    int         fe2E1E0;                // 0x2e1e0 (0x004D5380; cleared by CModeSlots::V02 0x27700 after 300 s idle)
    int         fe2E1E4;               // 0x2e1e4 (0x004D5384; was g_fe_4D5384)
    // esc91: 0x2e1e8..0x2e214 as real members (were pad7). Byte/word stores through a char*-derived
    // pointer alias every other this-relative load and pin the schedule (esc87 rule, 0x16D00).
    int         loadStep;               // 0x2e1e8 (0x004D5388) LoadStep 0x15F10 state
    bool        loading;                // 0x2e1ec (0x004D538C) entity load in progress
    bool        saverRequest;           // 0x2e1ed (0x004D538D) screen-saver request
    bool        saverOn;                // 0x2e1ee (0x004D538E) screen-saver state mirrored to render state 0x7F
    char        pad2E1EF;
    int         stepSaver;              // 0x2e1f0 (0x004D5390) frame step while the saver is on
    int         stepNormal;             // 0x2e1f4 (0x004D5394)
    int         bootState;              // 0x2e1f8 (0x004D5398)
    int         textBankBuf;            // 0x2e1fc (0x004D539C) Data/Global??.bin lock
    int         headBankBuf;            // 0x2e200 (0x004D53A0) Data/Head??.bin lock
    int         prgDataBuf;             // 0x2e204 (0x004D53A4) Data/PrgData.bin lock
    bool        b2E208;                 // 0x2e208
    bool        b2E209;                 // 0x2e209
    bool        b2E20A;                 // 0x2e20a
    char        pad2E20B;
    int         frameSteps;             // 0x2e20c (0x004D53AC) frames this step
    float       frameDt;                // 0x2e210 (0x004D53B0) g_raceFrameTime
    int         state;                  // 0x2e214
    int         mode;                   // 0x2e218
    bool        flag;                   // 0x2e21c
    bool        b2E21D;                 // 0x2e21d (0x004D53BD; set by the flow camera 0x1659A0, cleared by 0x15F10)
    bool        b2E21E;                 // 0x2e21e (0x004D53BE; set by flow handlers; was g_race2E21E)

    int  Check2d0();
    void Set2f0(CB3FrontEnd *t);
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
    void UpdatePreSimulation();            // 0x00016EF0 (this=ESI): pause/resume bookkeeping around the front end    // p308_game: the start-up load state machine (this on the stack, ret 4, returns true when done) and one
    // frame of the race object (this on the stack, ret 4). Placeholder names.
    bool LoadStep();                    // 0x00015F10
    void Update();                   // 0x000165F0
};

// Layout checks (compile-time; a wrong offset gives a negative array size).
typedef char CRaceObj_check_input[((unsigned)&((CB3Game *)0)->input == 0x706C) ? 1 : -1];
typedef char CRaceObj_check_slot1[((unsigned)&((CB3Game *)0)->slot1Active == 0x28974) ? 1 : -1];
typedef char CRaceObj_check_trackList[((unsigned)&((CB3Game *)0)->trackList == 0x2BE60) ? 1 : -1];
typedef char CRaceObj_check_b2CE62[((unsigned)&((CB3Game *)0)->b2CE62 == 0x2CE62) ? 1 : -1];
typedef char CRaceObj_check_setup2P[((unsigned)&((CB3Game *)0)->crashSetup2P == 0x2D5F8) ? 1 : -1];
typedef char CRaceObj_check_series[((unsigned)&((CB3Game *)0)->series == 0x2E070) ? 1 : -1];
typedef char CRaceObj_check_headBank[((unsigned)&((CB3Game *)0)->headBank == 0x2E190) ? 1 : -1];
typedef char CRaceObj_check_current[((unsigned)&((CB3Game *)0)->current == 0x2E1D0) ? 1 : -1];
typedef char CRaceObj_check_frameDt[((unsigned)&((CB3Game *)0)->frameDt == 0x2e210) ? 1 : -1];
typedef char CRaceObj_check_state[((unsigned)&((CB3Game *)0)->state == 0x2e214) ? 1 : -1];

extern struct CAppState g_app;  // 0x004A4B90
#define g_paused IN_OBJECT(g_app, 0, bool *)  // 0x004A4B90 (first byte of another global)
#define g_special IN_OBJECT(g_game, 0x2d5f8, CLink *)  // 0x004D4798
extern CB3Game g_game;                 // 0x004A71A0

#endif
