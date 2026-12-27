// The Crash Breaker object in the world (g_world + 0x12B260 = 0x739C60, table 0x003B122C): which cars each racer hit in a crash and how
// near the racer is to a Crash Breaker.
#ifndef FX_BREAKERSTATE_H
#define FX_BREAKERSTATE_H

// Vtable 0x003B122C (slots 0, 2, 3, 4 = NullFunction; slot 1 = Init 0x17D790). The same object as CBreakerState (fx/fxtypes.h,
// g_breakerState, 0x739C60), whose m_00 is the vptr and whose m_awards[5][5], m_4a8 and m_numAwards
// are wrong: they are really awards[2][5], the ring of recent hits and flag bytes per slot.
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
