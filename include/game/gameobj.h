// Small helpers owned by the game-object TU (src/game/gameobj.cpp, 0x15510-0x17750).
// New header (R1 game batch); only what the TU's own functions need.
#ifndef GAME_GAMEOBJ_H
#define GAME_GAMEOBJ_H

#include "core/inobject.h"
#include "cg1/unicode.h"
#include "core/vec2.h"

// 0x00015510: a small lagged-Fibonacci style generator (two words of state; this=EAX, the next
// value is returned in EAX). Called from 13+ sites (the debug/replay shuffles, 0x10E075 ...).
struct CRandomGen
{
    int m_a;                            // +0x00
    int m_b;                            // +0x04

    int Next();                         // 0x00015510 (this=EAX)
};

// One local player's view slot at 0x004CFAD0 (stride 0x24; the second at 0x004CFAF4): the pad
// (g_racePad / g_racePad2 in app/racetask.h), a nine-character name and the player index.
struct CPad;
struct CViewSlot
{
    CPad  *m_pad;                       // +0x00
    UTF16  m_name[9];                   // +0x04 (8 characters + terminator)
    char   m_pad16[2];
    char   m_localPlayer;               // +0x18 (g_raceLocalPlayer)
    char   m_pad19[3];
    float  m_startTime;                 // +0x1C
    bool   m_reset;                     // +0x20 (0x004CFAF0)
    char   m_pad21[3];

    void SetName(const UTF16 *name);    // 0x00015530 (this=EAX, name=ECX)
};

// RenderWare Xbox driver state cache (rw/rwcore.h): 0x00015750 stores a render-state value and
// queues the state on the dirty list the first time it changes after a flush.
void RwXbSetRenderStateOOL(unsigned state, unsigned value);    // 0x00015750 (state=EAX, value=EDX)

// Screen position adjustment (the options screen's TV alignment): the pair at 0x004D6198 is
// input/options.h's g_screenOffsetX/Y; CB3Game::RenderCurrent folds its changes into the running
// sum and remembers the value it last saw.
extern CVec2  g_screenOffset;           // 0x004D6198
extern CVec2  g_screenLast;             // 0x004D61A0
extern float  g_screenAccumX;           // 0x004D618C
extern float  g_screenAccumY;           // 0x004D6190

#define g_taskFlag649B9B IN_OBJECT(g_world, 0x3b19b, char *)  // 0x00649B9B copy of the current task's byte at +0x1B4
extern bool  g_feFlag_55927D;           // 0x0055927D (frontend/screenmgr.h)
extern int   g_netClock;                // 0x004A1D84 (net/netmsg.h)

// p79_game additions.
// 0x0060EA28 (once g_entityClockFlag) is g_raceClock.m_running (CRaceClock +0x28, gamemodes/modec.h): esc315
// retired the alias; write the field so the clock and its callers share one latch.
extern struct CLock g_audioLockB;  // 0x003FA69C
#define g_audioLockState IN_OBJECT(g_audioLockB, 0, int *)  // 0x003FA69C (CLock g_audioLockB's value; audio/soundmgr.cpp)
extern void *g_audioBufA;               // 0x003FA6AC (contiguous audio buffers freed on shutdown)
extern void *g_audioBufB;               // 0x003FA6B0
extern void *g_audioBufC;               // 0x003FA6B4

// 0x00015900: vtable stores of one CPlayerFlow (this=ECX); 0x00015790 CB3Game's constructor body.
struct CB3Game;
void ConstructPlayerFlow(char *p);
// 0x00015900 as a member (this=ECX like the original); raw storage of one CPlayerFlow.
struct CPlayerFlowStorage { CPlayerFlowStorage *Construct(); };
CB3Game *ConstructRaceObj(CB3Game *self);     // this=ESI

#endif
