// The Crash Breaker object in the world (g_world + 0x12B260 = 0x739C60, table 0x003B122C; from fx/fxtypes.h, q30x: debug/entitylayout.h
// needs the class without the effects' other types).
#ifndef FX_BREAKERSTATE_H
#define FX_BREAKERSTATE_H

// ---- added by batch p419_mix: the polymorphic view of the Crash Breaker object (vtable 0x003B122C,
// slots 0, 2, 3, 4 = NullFunction; slot 1 = Init 0x17D790). Same object as CBreakerState (g_breakerState,
// 0x739C60); +0 is the vptr, which CBreakerState calls m_00. CBreakerState's m_awards[5][5] / m_4a8 / m_numAwards
// are wrong views of what is really awards[2][5], the recent-hit ring and per-slot flag bytes. ----
class C_vt_003B122C
{
public:
    virtual void V00() {}
    virtual bool Init();                         // 0x0017D790 (this=ECX, slot 1)
    virtual void V02() {}
    virtual void V03() {}
    virtual void V04() {}

    int            m_04, m_08;
    int            m_override;                   // +0x0C (-1: none)
    int            m_10, m_14;                   // +0x10 / +0x14 (constants set by Init)
    int            m_cars[0x42];                 // +0x018
    int            m_ids[0x42];                  // +0x120
    float          m_times[2][0x42];             // +0x228
    int            m_awards[2][5];               // +0x438
    int            m_460[2];                     // +0x460
    int            m_recentCars[8];              // +0x468 ring of the last eight hits
    float          m_recentTimes[8];             // +0x488
    unsigned char  m_recentHead;                 // +0x4A8
    bool           m_flags3[2][3];               // +0x4A9
    unsigned char  m_numCars;                    // +0x4AF
    bool           m_hit[0x42];                  // +0x4B0
    unsigned char  m_4f2[2], m_4f4[2], m_4f6[2]; // +0x4F2
    bool           m_4f8, m_4f9, m_4fa, m_4fb;   // +0x4F8
};
typedef char CheckSize_C_vt_003B122C[sizeof(C_vt_003B122C) == 0x4fc ? 1 : -1];

#endif
