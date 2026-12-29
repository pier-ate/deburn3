// Small helpers of the main game object's code (src/game/gameobj.cpp, 0x15510-0x17750).
#ifndef GAME_GAMEOBJ_H
#define GAME_GAMEOBJ_H

#include "core/inobject.h"
#include "cg1/unicode.h"
#include "core/vec2.h"

// The random generator CRandom (core/random.h) once more, with its step Int() as a function that is called, 0x00015510 (this=EAX, the
// next value is returned in EAX). Its 13 callers are crash effects, the sounds of the traffic and the placing of traffic.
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
    float  m_lastInputTime;             // +0x1C g_audioTime when the player last pressed a button (CB3Game::Update, slot0Time)
    bool   m_active;                    // +0x20 (0x004CFAF0) slot0Active: set when a race with this player starts
    char   m_pad21[3];

    void SetName(const UTF16 *name);    // 0x00015530 (this=EAX, name=ECX)
};

// RenderWare Xbox driver state cache (rw/rwcore.h): 0x00015750 stores a render-state value and
// queues the state on the dirty list the first time it changes after a flush.
void RwXbSetRenderStateOOL(unsigned state, unsigned value);    // 0x00015750 (state=EAX, value=EDX)

// Screen position adjustment (the options screen's TV alignment): the pair at 0x004D6198 is
// input/options.h's g_graphicsManager.m_screenOffset.x/Y; CB3Game::RenderCurrent folds its changes into the running
// sum and remembers the value it last saw.

#define g_trafficActive IN_OBJECT(g_world, 0x3b19b, char *)  // 0x00649B9B copy of the current task's byte at +0x1B4
extern int   g_netClock;                // 0x004A1D84 (net/netmsg.h)

// The flag at 0x0060EA28 is g_raceClock.m_running (CRaceClock +0x28, gamemodes/onlinemodeglobals.h).

struct CB3Game;
void ConstructPlayerFlow(char *p);         // no such function any more: the next line's Construct is it
// 0x00015900 (this=ECX): constructs one player's CB3PlayerCameraManager with its cameras and states, in raw storage.
struct CPlayerFlowStorage { CPlayerFlowStorage *Construct(); };
CB3Game *ConstructGame(CB3Game *self);     // 0x00015790 (this=ESI): the constructor of g_game

#endif
