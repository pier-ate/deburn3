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

    char       pad004[0x1B8 - 4];
    CGameMode *mode;                    // +0x1B8
    CTask     *owner;                   // +0x1BC (e.g. CRaceObj::sub, C_vt_003A962C)
};

struct CEventInfo
{
    char             pad[8];
    unsigned __int64 id;                // 0x08
};

// +0x2E070: an I05 task in the game (C_vt_003A962C, gamemodes/task.h); declared without its
// vtable here, so the comparisons with CLink::owner cast its address.
struct CSub
{
    char        pad[0xC];
    CEventInfo *event;                  // +0x0C (0x4D521C)
};

struct CRaceObj
{
    char        pad0[0x706C];
    CInput      input;                  // 0x706C (0x004AE20C)
    char        pad1[0x2e070 - 0x706C - sizeof(CInput)];
    CSub        sub;                    // 0x2e070 (0x004D5210)
    char        pad2[0x2e0d0 - 0x2e070 - sizeof(CSub)];
    CLapCounter lapCounter;             // 0x2e0d0 (0x004D5270)
    char        pad3[0x2e1d0 - 0x2e0d0 - sizeof(CLapCounter)];
    CLink      *current;                // 0x2e1d0 (0x004D5370)
    CFeLoader  *thing;                  // 0x2e1d4 (pending task; set to &g_feLoader)
    char        pad4[0x2e214 - 0x2e1d8];
    int         state;                  // 0x2e214
    int         mode;                   // 0x2e218
    bool        flag;                   // 0x2e21c

    int  Check2d0();
    void Set2f0(CFeLoader *t);
    bool IsShowingReplay();             // 0x00017310 (this=EAX, ret AL); placeholder name
    bool Is370();
    bool Is390();
};

extern bool     g_paused;               // 0x004A4B90 (first byte of another global)
extern CLink    g_special;              // 0x004D4798
extern CRaceObj g_race;                 // 0x004A71A0

#endif
