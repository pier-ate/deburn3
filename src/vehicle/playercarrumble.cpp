// Player car simulation, small members (provisional; config/tu_split.csv tu 379, 0x117240-0x120800).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"
#include "net/netsession_min.h"
#include "vehicle/vehiclesim.h"

// The tail of the network player record (CNetPlayer is 0x4DB0 bytes; netsession_min.h stops at +0x4D8C).
struct SPlayerTail
{
    char pad000[0x4D99];
    bool m_4D99;                // +0x4D99
    char pad4D9A[0x4DA0 - 0x4D9A];
    int  m_4DA0;                // +0x4DA0
};

// FUNCTION: 0x001176f0
void ResetPeerStates(CNetSession *session)
{
    for (int i = 0; i < session->m_numPlayers; i++) {
        SPlayerTail *p = (SPlayerTail *)session->m_players[i];
        if (p) {
            p->m_4DA0 = 5;
            p->m_4D99 = true;
        }
    }
}

// FUNCTION: 0x00118e10
void CVehicle::MarkRacerFlag()
{
    if (m_racer->m_1171)
        m_flags1353 |= 2;
}

// FUNCTION: 0x00118e30
void CVehicle::Func_118E30(int a, int b)
{
    Func_118E60(m_partState, m_3A80);
    Func_11FC60(a, b);
}

// FUNCTION: 0x0011a470
void CVehicle::ClearTarget()
{
    m_220 = 0;
    m_224 = -1.0f;
}

// FUNCTION: 0x0011a7b0
void CListCursor::Next()
{
    if (m_index >= 0 && m_index < m_count) {
        m_index++;
        m_5C = 1;
        m_58 = 0.35f;
    }
}

// FUNCTION: 0x0011a7e0
void CListCursor::Prev()
{
    if (m_index >= 2) {
        m_index--;
        m_5C = 1;
        m_58 = 0.35f;
    }
}

// FUNCTION: 0x0011a8b0
void CTuningBank::Release(CVehicleTuning *tuning)
{
    for (int i = 0; i < 6; i++) {
        if (m_slots[i] == tuning) {
            m_slots[i]->Unregister();
            m_slots[i] = 0;
            return;
        }
    }
}

// FUNCTION: 0x0011fc10
void CVehicle::Refresh()
{
    m_216 = WorldSectionAt(&g_worldStreams[m_217], &m_matrix->row[3]);
    Func_11BC60(0);
    Func_1239C0();
    Func_123FD0(g_frameTime);
}

// FUNCTION: 0x00120470
void CVehicle::SetVelocityRatios(const CVec4 &v)
{
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_0C = speed / m_wheels[i].m_00;
}
