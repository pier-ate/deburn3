// Vehicle model / racer object accessors (config/tu_split.csv: 0x18C2C0-0x18E820).
#include <new>
#include "core/defs.h"
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodel.h"

extern const int g_vehicleCategory[0x43];                   // 0x0039FEA8 (frontend/online/screens_C_vt_003ABECC.h)

// Placement new without the null check (the original constructs straight into the caller's result slot).
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}

// Views of the C_vt_003B1204 members that aidriver.h leaves as padding.
struct CAIDriverView
{
    char    pad00[0x40];
    int     m_40[4];                    // +0x40
    char    pad50[0x54 - 0x50];
    float   m_54, m_58, m_5c, m_60;     // +0x54
};
struct CAIDriverView2
{
    char    pad00[0x19AB];
    bool    m_19ab;                     // +0x19AB
};
// What the racer-id check reads of another racer.
struct CRacerIdView
{
    char    pad00[0x18C4];
    int     m_18c4;                     // +0x18C4
    short   m_18c8;                     // +0x18C8
};

// FUNCTION: 0x0018c6c0
void C_vt_003B11A0::Slot2()
{
    m_2410 = 0xFF;
    ((C_vt_003B1204 *)this)->Func_18DD20();
    m_2464 = 0x18;
    m_27d9 = false;
}

// FUNCTION: 0x0018c7d0
void C_vt_003B11A0::Slot3(int a)
{
    m_19ab = false;
    m_54 = 0.0f;
    m_58 = 1.0f;
    m_5c = 0.0f;
    m_60 = 1.0f;
    m_18fa = true;
    g_hud.players[m_27d0].SetState(2);
}

// FUNCTION: 0x0018ca70
CVec4 C_vt_003B11A0::Slot5()
{
    if (m_27d9)
        return *(CVec4 *)(g_playerFlows[m_27d0].m_context + 0x30);
    return m_40;
}

// FUNCTION: 0x0018cac0
int C_vt_003B11A0::Slot6()
{
    if (m_27d9 && !g_752D80)
        return m_18f0;
    return m_18d0;
}

// FUNCTION: 0x0018dfd0 ?Slot5@C_vt_003B1204@@UAEXH@Z (NONMATCHING the original copies through ESI with the result pointer in EAX/EDX, i.e. a CVec4 return; aidriver.h declares Slot5(int); tried: int-array copy, CVec4 placement new (null check), int struct temp)
void C_vt_003B1204::Slot5(int a)
{
    struct SInt4 { int v[4]; };
    SInt4 t = *(const SInt4 *)((char *)this + 0x40);
    *(SInt4 *)a = t;
}

// FUNCTION: 0x0018e010
void C_vt_003B1204::Slot3(int a)
{
    ((CAIDriverView2 *)this)->m_19ab = false;
    CAIDriverView *v = (CAIDriverView *)this;
    v->m_54 = 0.0f;
    v->m_58 = 1.0f;
    v->m_5c = 0.0f;
    v->m_60 = 1.0f;
    m_18fa = true;
}

// FUNCTION: 0x0018e2a0 (NONMATCHING id arrives in EBX in the original but is loaded from the stack ([esp+8]) here, so ret 8 vs ret 4 and an extra push ebx; tried: free fn / __stdcall, 5 parameter orders, early-return vs result flag)
bool __stdcall IsRacerIdFree(CRacer *self, int id, short stamp)
{
    bool free = true;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (i == self->progress.slot)
            continue;
        CRacerIdView *r = (CRacerIdView *)g_raceState.racers[i];
        if (r->m_18c4 == id && r->m_18c8 == stamp) {
            free = false;
            break;
        }
    }
    return free;
}

// FUNCTION: 0x0018e670
void C_vt_003B11A0::SetCar(CgsID id)
{
    m_1970 = (int)id;
    m_1974 = (int)(id >> 32);
    int index = FindCarIndex(id);
    if (index == -1)
        m_1980 = 0;
    else
        m_1980 = g_vehicleCategory[index];
}
