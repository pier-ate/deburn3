// Harness driver for src/gamemodes/gamemodes_003.cpp.
#include "core/conv.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/carparts.h"

CPlayerSlot g_playerSlots[4];
CRaceState  g_raceState;
static int  g_det1, g_det2;
float       g_sink3;

static void (*volatile g_fp)();

// 0x12B280: this=ESI, car=EAX, three stack arguments, ret 0xC.
void CPartEffects::FlashPart(CCarEntity *car, int part, float intensity, float duration)
{
    CONV_STACK(part); CONV_STACK(intensity); CONV_STACK(duration);
    m_car = car;
    g_fp();
    m_a = m_b;
    m_c = m_a;
    g_sink3 = intensity + duration;
}

// 0x12AD60: this=EBX, car=EAX, four stack arguments, ret 0x10.
// (NOT yet reproduced: this lands in EDI/ESI here; see docs/research/wave4-gameplay.md.)
void CPartEffects::PlayEffect(CCarEntity *car, int a, int b, float intensity, float duration)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(intensity); CONV_STACK(duration);
    m_b = car;
    g_fp();
    __asm { xor esi, esi }              // uses ESI and EDI itself, so `this` is homed in EBX
    __asm { xor edi, edi }
    m_a = m_b;
    m_c = m_a;
    g_sink3 = intensity + duration;
}

// 0x125A50: car on the stack, part in ESI, ret 4.
void __stdcall DetachPart(CCarEntity *car, int part)
{
    CONV_STACK(car);
    g_fp();
    g_det1 = part;
    g_det2 = part + 1;
    g_fp();
    g_det1 += part;
}

void DetachNextPart(CRacer *racer);
void UpdateCarParts();

// The game's sites (OnV25+0x89, V25+0x89) load the racer from a mode block: mov eax,[edi+0x13f4].
struct SDetachOwner { char pad[0x13F4]; CRacer *racer; };
static __declspec(noinline) void DetachFromOwner(SDetachOwner *owner)
{
    DetachNextPart(owner->racer);
    g_fp();
}
// The game has two such sites (OnV25 in gamemodes_007, V25 in gamemodes_013).
static __declspec(noinline) void DetachFromOwner2(SDetachOwner *owner)
{
    DetachNextPart(owner->racer);
    g_fp();
    g_det2 = 0;
}
extern "C" __declspec(dllexport) void HarnessEntry(SDetachOwner *owner)
{
    DetachFromOwner(owner);
    DetachFromOwner2(owner);
    UpdateCarParts();
}
