// Game-mode rule classes (vtable family F01, 65-68 slots; docs/research/classes.md section 4,
// subsystems.md section 4) as used by the wave-1 TUs gamemodes_004/006/010/014.
//
// Only the slots these TUs define or call are declared; the slot numbers in the comments are the
// real ones (config/vtable_slots.csv). Names are placeholders.
//
// MERGE ITEM: include/gamemodes/gamemode.h declares the same base (CGameMode with Slot63 and
// DrainBoost) against a smaller CRacer. This header can't include it (two CRacer layouts), so it
// re-declares the base; the integrator should fold both into one header built on
// include/gamemodes/racer.h.
#ifndef GAMEMODES_MODERULES_H
#define GAMEMODES_MODERULES_H

#include "gamemodes/racer.h"

// Argument of slot 57; only +0x4C is known.
struct CModeQuery
{
    char m_pad00[0x4C];
    int  m_value;                       // +0x4C
};

class CGameMode
{
public:
    // slot 57, 0x241D0 (shared by 0x3A9048, 0x3A9528, 0x3A9770, 0x3A9D50, 0x3A9FB8, 0x3AA240).
    // `this` and the first argument are unused (ret 0xC).
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);
    virtual bool Slot63();                              // 0x23C10 (base: return false)
    // slot 65, 0x243A0 (0x3A9B18, 0x3A9FB8): 1 when neither racer has a nonzero kind. Returns
    // int, not bool: the game sets EAX (`mov eax,1` / `xor eax,eax`).
    virtual int  BothKindZero(const CRacer *a, const CRacer *b);
};

// Group B intermediate base (classes.md 4: V022 0x3A9770 ~ V040 0x3A9FB8, V025 0x3A99A8 ~ V030 0x3A9B18).
class CGameModeB : public CGameMode
{
public:
    virtual int  BothKindZero(const CRacer *a, const CRacer *b);
};

// Group C modes (65 slots; classes.md 4). Each overrides slot 63 with "state == 8".
class C_vt_003A9280 : public CGameMode     // g_raceObj+0x2DED0
{
public:
    virtual bool Slot63();                              // 0x28440

    char m_pad04[0x60 - 0x04];
    int  m_state;                                       // +0x60
};

class C_vt_003A98A0 : public CGameMode     // g_raceObj+0x2DF44
{
public:
    virtual bool Slot63();                              // 0x2C070

    char m_pad04[0x68 - 0x04];
    int  m_state;                                       // +0x68
};

// 0x241A0: refill a racer's boost bar and notify its slot object (callers 0x25623, 0x256DD;
// racer in EDX, tail call to slot 3).
void RefillBoost(CRacer *racer);

#endif
