// Score / award helpers (config/tu_split.csv tu 495, 0x190220-0x199D60; partial: n2_score).
// The CRaceProgress sub-object (racer+0x10D0) keeps a back pointer to its CRacer at +0xC8.
#include "game/racers.h"
#include "score/scorenet.h"

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

static inline void *RacerOf(CRaceProgress *p) { return RawAt<void *>(p, 0xC8); }

// FUNCTION: 0x00190270
void NetFlag10_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x10;
}

// FUNCTION: 0x001902a0
void NetFlag10_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x10;
}

// FUNCTION: 0x001902d0
void NetFlag08_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x08;
}

// FUNCTION: 0x00190300
void NetFlag08_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x08;
}

// FUNCTION: 0x001903d0
void NetFlag01_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x01;
}

// FUNCTION: 0x00190400
void NetFlag01_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x01;
}

// FUNCTION: 0x001941c0
// True if either racer has already met the other (flag byte per opposing slot at progress+0x5B9).
bool CRaceProgress::EitherMet(CRaceProgress *other)
{
    signed char otherSlot = RawAt<signed char>(RacerOf(other), 0x19BC);
    if (RawAt<char>(this, 0x5B9 + otherSlot) == 0) {
        signed char mySlot = RawAt<signed char>(RacerOf(this), 0x19BC);
        if (RawAt<char>(other, 0x5B9 + mySlot) == 0)
            return false;
    }
    return true;
}

// FUNCTION: 0x00197720
// Links this racer to `other` (racer): remembers it and the time it was seen.
void CRaceProgress::LinkRacer(CRacer *other)
{
    void *me = RacerOf(this);
    RawAt<bool>(me, 0x16B4) = true;
    RawAt<CRacer *>(me, 0x16B0) = other;
    RawAt<void *>(other, 0x16BC) = me;
    RawAt<float>(other, 0x16C0) = RawAt<float>(other, 0x10DC);
}

// FUNCTION: 0x00198190 (NONMATCHING branch layout: orig tests `0 > mark` -> false, then reloads mark, with `mov eax,ecx` re-basing; ours emits jbe/jb or an inverted layout; tried: cached local, >=, !(<), shared inline helper, char* view)
// True while the race time is within `margin` of the mark at racer+0x1598 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkA(float margin)
{
    char *r = (char *)RacerOf(this);
    if (!(0.0f > *(float *)(r + 0x1598)) && *(float *)(r + 0x10DC) <= *(float *)(r + 0x1598) + margin)
        return true;
    return false;
}

// FUNCTION: 0x001981d0 (NONMATCHING branch layout: orig tests `0 > mark` -> false, then reloads mark, with `mov eax,ecx` re-basing; ours emits jbe/jb or an inverted layout; tried: cached local, >=, !(<), shared inline helper, char* view)
// True while the race time is within `margin` of the mark at racer+0x1690 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkB(float margin)
{
    char *r = (char *)RacerOf(this);
    if (!(0.0f > *(float *)(r + 0x1690)) && *(float *)(r + 0x10DC) <= *(float *)(r + 0x1690) + margin)
        return true;
    return false;
}

// FUNCTION: 0x00198210 (NONMATCHING branch layout: orig tests `0 > mark` -> false, then reloads mark, with `mov eax,ecx` re-basing; ours emits jbe/jb or an inverted layout; tried: cached local, >=, !(<), shared inline helper, char* view)
// True while the race time is within `margin` of the mark at racer+0x1410 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkC(float margin)
{
    char *r = (char *)RacerOf(this);
    if (!(0.0f > *(float *)(r + 0x1410)) && *(float *)(r + 0x10DC) <= *(float *)(r + 0x1410) + margin)
        return true;
    return false;
}

// FUNCTION: 0x00194400 ?LapProgress@CRaceProgress@@QAEMXZ
// Out-of-line copy of the header inline CRaceProgress::LapProgress (include/game/racers.h);
// the harness driver forces it with inline_depth(0).
