// Declarations shared by the group C mode objects' TUs (gamemodes_009 / 011 / 013; vtable
// 0x3A9280 and its siblings; the online race flow). Names are placeholders; the addresses are in
// the comments. Only what the decompiled functions touch.
#ifndef GAMEMODES_MODEC_H
#define GAMEMODES_MODEC_H

#include "core/defs.h"
#include "cg1/raceclock.h"
#include "gamemodes/gamemode.h"
#include "net/netsession_min.h"
#include "gamemodes/racestats.h"
#include "vehicle/carentity.h"
#include "game/input.h"
#include "race/playerflow.h"
#include "rw/rwcore.h"

// The front-end object at 0x557880 (a larger object than screenmgr.h's CFeFade view).
struct CFeObject
{
    char  m_pad00[0x1F0];
    void *m_screen;                     // +0x1F0 the current screen (0x557A70)

    void Reset();                       // 0x63670 (this=EAX)
    void Func_636D0();                  // 0x636D0 (this=ESI; R1: called by CRaceObj::BeginTask)
    bool CloseScreen();                 // 0x27D20 (this=EAX): resets the front end if a screen is up
};
extern CFeObject g_feObject;            // 0x00557880

extern CRaceClock g_raceClock;          // 0x0060EA00 (the clock object at the start of the entity manager)
extern bool g_752D30;                   // 0x00752D30
extern bool g_752D31;                   // 0x00752D31
extern bool g_752D80;                   // 0x00752D80
extern bool g_5A3759;                   // 0x005A3759
extern bool g_5A375A;                   // 0x005A375A
extern int  g_race2E1F0;                // 0x004D5390 (app/racetask.h)


// The lobby client as the game modes call it: through its vtable (0x3AC6F8). The calls aren't
// devirtualised in the game even though g_netSession.m_lobby has a known type, so they were made
// through a base; CLobbyClient has none, so this view declares the slots that are used. Cast with
// LobbyIface().
class CLobbyIface
{
public:
    virtual void Slot00();
    virtual void Slot01();
    virtual void Slot02();
    virtual void Slot03();
    virtual void Slot04();
    virtual void Slot05();
    virtual void Slot06();
    virtual void Slot07();
    virtual void Slot08();
    virtual void Slot09();
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
    virtual void Slot13();
    virtual void Slot14();
    virtual void Slot15();
    virtual void Slot16();
    virtual void Slot17();
    virtual void Slot18();
    virtual void Slot19();
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    virtual void Slot23();
    virtual void Slot24();
    virtual void Slot25();
    virtual void Slot26();
    virtual void Slot27();
    virtual void Slot28();
    virtual void Slot29();
    virtual void Slot30();
    virtual void Slot31();
    virtual void Slot32();
    virtual void Slot33();
    virtual void Slot34();
    virtual void Slot35();
    virtual void Slot36();
    virtual void Slot37();
    virtual void Slot38();
    virtual void Slot39();
    virtual void Slot40();
    virtual bool IsGameOwner();                                 // slot 41, 0x1BC7D0
    virtual void Slot42();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    virtual void Slot46();
    virtual void Slot47();
    virtual void Slot48();
    virtual void Slot49();
    virtual void Slot50();
    virtual void Slot51();
    virtual bool IsConnected();                                 // slot 52, 0x1BC7F0
};
inline CLobbyIface &LobbyIface() { return reinterpret_cast<CLobbyIface &>(g_netSession.m_lobby); }


// A racer's 16-bit value at +0x18C8 (copied into the mode's per-player table by 0x2BFE0).
inline short &RacerPoints(CRacer *racer) { return *(short *)((char *)racer + 0x18C8); }
// The racer's pointer at +0x1348 (an effect object; tested by 0x29D10 and 0x28FF0).
inline void *&RacerEffect(CRacer *racer) { return *(void **)((char *)racer + 0x1348); }
void Func_17ACE0(void *effect);        // 0x0017ACE0 (effect=EAX)

bool ModeReturnTrue();                  // 0x00029800 (ICF'd `return true` override)

// Comparator of two ranking entries (0x2B330).
struct SRankEntry { int m_key; int m_pad; int m_tie; };
int CompareRankEntries(const SRankEntry *a, const SRankEntry *b);

extern unsigned char g_playerOrder[8];  // 0x003C84C0 (0..7)
extern int g_playerScore[8];            // 0x004A1CD4

// Local-player records (0x667E90, 0x677FB0; +0x218 holds a player id) and the counts that say
// whether each exists (0x731F90, 0x731F98). Placeholder names.
struct CLocalSlot
{
    char m_pad[0x218];
    char m_id;                          // +0x218
};
extern CLocalSlot g_localSlotA;         // 0x00667E90
extern CLocalSlot g_localSlotB;         // 0x00677FB0
extern int        g_localCountA;        // 0x00731F90
extern int        g_localCountB;        // 0x00731F98

#endif
