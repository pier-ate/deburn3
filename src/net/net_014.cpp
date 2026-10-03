// Online session helpers (config/tu_split.csv tu 358, 0xFE320-0xFEDB0): the player slot table at
// session+0x30800, error/event text ids and the clock-sync checks.
#include "net/netsession_min.h"
#include "core/conv.h"

// FUNCTION: 0x000fe760
// Text id for a lobby event kind (this is a plain function, kind in EAX).
int LobbyEventTextId(int kind)
{
    switch (kind) {
    case 4:
        return 0x77;
    case 5:
    case 6:
        return 0x7A;
    case 3:
        return 0x78;
    case 2:
        return 0x79;
    case 8:
        return 0x7B;
    case 9:
        return 0x7C;
    case 10:
        return 0xF90;
    case 7:
        return 0x7D;
    default:
        return 0x43D;
    }
}

// FUNCTION: 0x000fece0
int LobbyErrorTextId(int code)
{
    switch (code) {
    case 0:
        return 0x7D;
    case 1:
        return 0x7D;
    case 2:
        return 0x43D;
    case 3:
        return 0x441;
    case 4:
        return 0x47A;
    case 6:
        return 0x464;
    case 7:
        return 0x43E;
    case 12:
        return 0x446;
    case 13:
        return 0x46B;
    case 14:
        return 0x497;
    case 15:
        return 0x7D;
    case 16:
        return 0x7D;
    case 17:
        return 0x7D;
    }
    return 0x7D;
}

// FUNCTION: 0x000fed70
bool IsReliableMsgType(int type)
{
    switch (type) {
    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        return false;
    case 8:
        return true;
    case 9: case 10: case 11:
        return false;
    case 12:
        return true;
    case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        return false;
    case 20:
        return true;
    }
    return false;
}

// FUNCTION: 0x000fe520 (NONMATCHING instructions identical; the loop pointer is anchored at slot+0x16 in the original, slot+0x14 here. Not explained by field order, indexing form or array layout of +0x14..+0x17)
void CNetSession::ResetSlots()
{
    for (int i = 0; i < NET_MAX_PLAYERS; i++) {
        SNetSlot *slot = &m_slots[i];
        slot->id = -1;
        slot->m_04 = 0;
        slot->m_14 = 0;
        slot->m_15 = 0;
        slot->m_16 = 0;
        slot->m_17 = 0;
        slot->m_18 = 0;
        slot->m_1C = 0.0f;
        slot->m_20 = 0.0f;
        slot->m_24 = 0;
        slot->m_30 = 0;
        slot->m_2C = 0;
        slot->m_34 = 0;
        slot->m_38 = 0;
        slot->m_3C = 0;
        slot->m_3D = 0;
        slot->m_40 = 0;
        slot->m_44 = 0;
        slot->m_48 = 0;
        slot->m_4C = 0;
        slot->m_4D = 0;
    }
    m_numSlots = 0;
}

// FUNCTION: 0x000fe590
SNetSlot *CNetSession::FindSlot(int id)
{
    for (int i = 0; i < m_numSlots; i++) {
        if (id == m_slots[i].id)
            return &m_slots[i];
    }
    return 0;
}

// FUNCTION: 0x000fe6f0 (NONMATCHING float register roles/compare orientation: original keeps sum in XMM0 with `sum = f + sum` through XMM1 and tests `avg > 0.05` via comiss mem; tried: pointer walk, count-down byte, early return, negated conditions)
bool CNetSession::IsClockStable()
{
    if (IsGameOwner())
        return true;
    float sum = 0.0f;
    if (m_30D80 >= 8) {
        unsigned char n = m_30D85;
        for (int i = 0; i < n; i++)
            sum += m_30D70[i];
        float avg = sum / n;
        if (avg <= 0.05f && avg >= -0.05f)
            return true;
    }
    return false;
}

// FUNCTION: 0x000fe5c0
void CNetSession::Func_FE5C0()
{
    for (int n = m_numPlayers, i = 0; i < n; i++) {
        if (m_players[i])
            *((unsigned char *)m_players[i] + 0x4d79) = 3;   // player state byte (placeholder)
    }
}

// FUNCTION: 0x000fe4d0
void CNetSession::Func_FE4D0(bool full)
{
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->Func_1002F0();
    }
    if (full)
        Func_1B8750();
    ResetSlots();
}
