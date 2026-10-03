// Crash-physics object accessors (config/tu_split.csv: 0x10C3B0-0x10EDF0).
#include "core/defs.h"
#include "vehicle/crashprops.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"
#include "net/netsession_min.h"

void __stdcall Func_114D10(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)
extern CEntityTable g_carMgr;                                   // 0x0064B310

// FUNCTION: 0x0010c520
CVec4 CCrashProp::GetVec() const
{
    return m_c0;
}

// FUNCTION: 0x0010c5b0
void CNetSession::Func_10C5B0(unsigned char b)
{
    struct CPlayerInput { char pad[0x4D9C]; unsigned char m_4d9c; char pad4d9d[3]; int m_4da0; };
    for (int i = 0; i < m_numPlayers; i++) {
        CPlayerInput *p = (CPlayerInput *)m_players[i];
        if (p) {
            p->m_4da0 = 5;
            p->m_4d9c = b;
        }
    }
}

// FUNCTION: 0x0010e510
void CCrashState::CopyTo(CCrashState *out) const
{
    out->a.v = a.v;
    out->b.v = b.v;
    out->c.v = c.v;
    out->s30 = s30;
    out->i34 = i34;
    out->i38 = i38;
    out->d.v = d.v;
    out->e.v = e.v;
}

// FUNCTION: 0x0010e550
void ClearRecordSpeed(int index, CCrashRecords *records)
{
    records->rec[index].f[0] = -1.0f;
    Func_114D10(&g_carMgr, index);
}
