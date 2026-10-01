// Per-racer object as read by the game-mode rules (wave 1, F_world_modes_fe).
//
// Racers are 0x27E0 bytes; the pointer table is at 0x0073A1A8 (g_raceState.racers, see
// include/hud/racestate.h). Only the fields used by decompiled rule code are declared.
//
// MERGE ITEM: include/gamemodes/gamemode.h (CRacer: m_boostLocked +0x1170, m_boost +0x16C4) and
// include/hud/racestate.h (CRacer/CRaceProgress at +0x10D0: finished +0x1170, kind +0x1920) each
// declare a partial layout of the same object. This header is the union of the three; one shared
// racer header should replace all of them.
#ifndef GAMEMODES_RACER_H
#define GAMEMODES_RACER_H

struct CRacer
{
    char  m_pad0000[0x1170];
    bool  m_boostLocked;                // +0x1170 (tested by the override 0x29810; HUD: "finished")
    char  m_pad1171[0x16C4 - 0x1171];
    float m_boost;                      // +0x16C4 boost bar fill, 0..1
    char  m_pad16C8[0x1920 - 0x16C8];
    int   m_kind;                       // +0x1920 0 = human player? (HUD: 2 = AI-controlled)
    char  m_pad1924[0x19BC - 0x1924];
    char  m_slot;                       // +0x19BC index into g_racerSlots (signed char)
    char  m_pad19BD[0x27E0 - 0x19BD];
};

// Something with a vtable whose slot 3 takes no arguments; reached through g_racerSlots.
class CRacerSlotObject
{
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void OnBoostRefilled();     // slot 3 (placeholder name; called by 0x241A0)
};

// 0x0064B380: per-racer slot records, 0x30 bytes each, indexed by CRacer::m_slot.
struct CRacerSlot
{
    char              m_pad00[0x0C];
    CRacerSlotObject *m_object;         // +0x0C (0x0064B38C for slot 0); its +0xCC0 is read by 0x23CF0
    char              m_pad10[0x30 - 0x10];
};
extern CRacerSlot g_racerSlots[];       // 0x0064B380

#endif
