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

// A camera/replay request (16 bytes at CPlayerFlow+0x50), filled by the flow states.
struct CFlowCamera
{
    int  target;                        // +0x00
    int  time;                          // +0x04
    int  mode;                          // +0x08
    bool active;                        // +0x0C

    void Start();                       // 0x166F80 (not decompiled; this=EBX)
    void Update();                      // 0x167040 (not decompiled; this=EAX)
};

// Bits of CPlayerFlow::m_flags.
enum { PLAYERFLOW_FLAG_400 = 0x400 };

// MERGE ITEM (include/game/raceobj.h): CRaceObj member array at +0x28980.
struct CPlayerFlow : CStateMachine
{
    CPlayerFlowPart  m_part;            // +0x18
    char             m_pad34[0x50 - 0x18 - sizeof(CPlayerFlowPart)];
    CFlowCamera      m_camera;          // +0x50
    char             m_pad60[0xB70 - 0x60];
    int              m_b70;             // +0xB70 racer index (copied from m_racer)
    char             m_padB74[0xB80 - 0xB74];
    int              m_b80;             // +0xB80
    char             m_padB84[0xC20 - 0xB84];
    unsigned __int64 m_flags;           // +0xC20 (cleared by 0x1680E5)
    char             m_padC28[0xC30 - 0xC28];
    int              m_index;           // +0xC30 (0x1680FF: stride 0x1050 records at 0x737710)
    int              m_racer;           // +0xC34 index into g_raceState.racers / g_racerSlots
    char             m_padC38[0xC47 - 0xC38];
    bool             m_c47;             // +0xC47 set while the 0x3A9C3C state runs
    char             m_padC48[0xC50 - 0xC48];

    bool TestFlag(int bit) const;       // 0x36220 (this=ESI, bit=ECX; src/render/render_007.cpp)
    void Func_167CE0(int what);         // 0x167CE0 (not decompiled; this=ESI, what on the stack, ret 4)
};
typedef char CheckSize_CPlayerFlow[sizeof(CPlayerFlow) == 0xC50 ? 1 : -1];

extern CPlayerFlow g_playerFlows[2];    // 0x004CFB20 (g_raceObj+0x28980)

#endif
