// The per-player flow objects: two 0xC50-byte state-machine owners at g_raceObj+0x28980
// (0x004CFB20, vtable 0x3AA0E0; classes.md section 3, constructed by 0x15900). Their I01 states
// receive the owner as the message context (e.g. the handler at 0x167F50).
// Names are placeholders.
#ifndef RACE_PLAYERFLOW_H
#define RACE_PLAYERFLOW_H

#include "cg1/statemachine.h"

struct CPlayerFlow;

// Embedded at CPlayerFlow+0x18.
struct CPlayerFlowPart
{
    char         m_pad00[0x0C];
    CPlayerFlow *m_flow;                // +0x0C
    char         m_pad10[0x33 - 0x10];
    bool         m_33;                  // +0x33

    void Reset();                       // 0x166EB0 (race_002; this=ECX)
};

// Bits of CPlayerFlow::m_flags.
enum { PLAYERFLOW_FLAG_400 = 0x400 };

// MERGE ITEM (include/game/raceobj.h): CRaceObj member array at +0x28980.
struct CPlayerFlow : CStateMachine
{
    CPlayerFlowPart  m_part;            // +0x18
    char             m_pad34[0xC20 - 0x18 - sizeof(CPlayerFlowPart)];
    unsigned __int64 m_flags;           // +0xC20 (cleared by 0x1680E5)
    char             m_padC28[0xC30 - 0xC28];
    int              m_index;           // +0xC30 (0x1680FF: stride 0x1050 records at 0x737710)
    char             m_padC34[0xC50 - 0xC34];
};
typedef char CheckSize_CPlayerFlow[sizeof(CPlayerFlow) == 0xC50 ? 1 : -1];

extern CPlayerFlow g_playerFlows[2];    // 0x004CFB20 (g_raceObj+0x28980)

#endif
