// Sorted list of the session's player ids, ordered relative to the host id: the host first, then
// ids above it, then ids below it (each ascending).
#include <stdlib.h>
#include "net/netsession_min.h"

static int s_sortPivot = -1;    // 0x003EBDB0

// qsort callback (address taken, so cdecl).
// FUNCTION: 0x000FEDB0
// the fall-through of its test, `return -1`/`return 1` shared by the later tests through
// backward jumps; VC here moves them to the end. Same instructions otherwise; ~13 shapes tried,
// see docs/research/wave1-net.md)
int ComparePlayerIds(const void *pa, const void *pb)     // not static: the final link's /ORDER needs the name, LNK4037
{
    int a = *(const int *) pa;
    if (a == s_sortPivot) {
        return -1;
    }
    int b = *(const int *) pb;
    if (b == s_sortPivot) {
        return 1;
    }
    if (a > s_sortPivot) {
        if (b < s_sortPivot) {
            return -1;
        }
    }
    if (a < s_sortPivot && b > s_sortPivot) {
        return 1;
    } else {
        if (a < b) {
            return -1;
        }
        return a > b;
    }
}

// FUNCTION: 0x000FEDF0
// Fills m_rankOrder with the sorted ids; every machine gets the same order. Unused places are -1.
void CNetSession::SortPlayerIds()
{
    int n = m_numPlayers;
    for (int i = 0; i < n; i++) {
        if (m_players[i])
            m_rankOrder[i] = m_players[i]->id;
        else
            m_rankOrder[i] = m_localPlayerId;
    }

    int pivot;
    if (m_isHost)
        pivot = m_hostPlayerId;
    else
        pivot = m_lobby.GetHostPlayerId();
    s_sortPivot = pivot;
    qsort(m_rankOrder, n, sizeof(int), ComparePlayerIds);
    s_sortPivot = -1;

    for (int i = n; i < NET_MAX_PLAYERS; i++)
        m_rankOrder[i] = -1;
}
