// World environment state reset by 0x0018B150 (wave 1, world_003). The object lives at
// +0x1265C0 inside the large world object constructed by 0x1A99F0 (caller 0x1A9DD7, this in EAX);
// 0x18B250 (the next function, this EDI) switches on m_mode (1..0x18) once m_589 and m_58A are
// set. Every name is a placeholder; only the fields the reset touches are declared.
#ifndef WORLD_WORLDENV_H
#define WORLD_WORLDENV_H

struct CEnvSlot                         // 0x10 bytes
{
    int  m_00;
    int  m_04;
    char m_08;
    char m_09;
    char m_0A;                          // reset to -1
    char m_0B[5];
};

struct CEnvChannel                      // 0x70 bytes
{
    char m_00[0x60];
    int  m_60;
    char m_64[0x0C];
};

struct CEnvTimer                        // 0x10 bytes
{
    int  m_00;
    int  m_04;
    int  m_08;
    bool m_0C;

    void Reset()
    {
        m_08 = 0;
        m_0C = false;
        m_04 = 0;
        m_00 = 0;
    }
};

struct CEnvPair
{
    int m_00;
    int m_04;
};

class CWorldEnv
{
public:
    void Reset();                       // 0x0018B150 (this EAX)

    CEnvSlot    m_slots[20];            // +0x000
    CEnvChannel m_channels[5];          // +0x140
    int         m_370[6];               // +0x370
    CEnvTimer   m_timers[4];            // +0x388
    CEnvPair    m_pairs[12];            // +0x3C8
    char        m_428[0x584 - 0x428];
    int         m_mode;                 // +0x584 (1..0x18; see 0x18B250)
    bool        m_588;
    bool        m_589;
    bool        m_58A;
    bool        m_58B;
};

#endif
