// World environment state reset by 0x0018B150 (wave 1, world_003). The object lives at
// +0x1265C0 inside the large world object constructed by 0x1A99F0 (caller 0x1A9DD7, this in EAX);
// 0x18B250 (the next function, this EDI) switches on m_mode (1..0x18) once m_589 and m_58A are
// set. Every name is a placeholder; only the fields the reset touches are declared.
#ifndef WORLD_WORLDENV_H
#define WORLD_WORLDENV_H

// The environment's file reader (only slot 7 is used here).
class CEnvFile
{
public:
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03();
    virtual void V04();
    virtual void V05();
    virtual void V06();
    virtual int  Poll();                // slot 7
};

struct CEnvSlot                         // 0x10 bytes
{
    int  m_00;
    int  m_04;
    char m_08;
    char m_09;
    char m_0A;                          // reset to -1
    char m_0B[5];

    void Update(float time);            // 0x0017C170 (this and time on the stack, ret 8)
};

struct CEnvChannel                      // 0x70 bytes
{
    char m_00[0x60];
    int  m_60;
    char m_64[0x0C];

    void Update(float *a, float *b, int numRacers);    // 0x0017D0F0 (this EAX, ret 0xC)
    bool Setup(const char *rec);                      // 0x0017CE70 (this EAX, rec ECX; realigns the stack)
};

// The environment's data block (+0x56C; only the channel count is known).
struct CEnvData
{
    char m_pad[0x3FC];
    int  m_numChannels;                 // +0x3FC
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

// Added by batch p419_mix: helpers of CEnvChannel::Update (0x17D0F0).
struct CSlotCar;
#include "core/inobject.h"
#ifndef OWN_g_envSlotValue
#define g_envSlotValue IN_OBJECT(g_world, 0x1269e8, int (*)[])  // 0x007353E8 (per racer slot; g_vehicleModelSet+0x428; read as the finish kind by 0x11BE50: 2, 3 = crash finishes)
#else
extern int g_envSlotValue[];  // 0x007353E8 (config/inobject_keep.txt)
#endif
// 0x00125790 (src/traffic/C_vt_003B1188.cpp): flag=AL, ch=EDI, car=ESI, target on the stack, ret 4.
void __stdcall EnvChannelApply(bool flag, CEnvChannel *ch, CSlotCar *car, void *target);

class CB3GameData
{
public:
    void Reset();                       // 0x0018B150 (this EAX)

    CEnvSlot    m_slots[20];            // +0x000
    CEnvChannel m_channels[5];          // +0x140
    int         m_370[6];               // +0x370
    CEnvTimer   m_timers[4];            // +0x388
    CEnvPair    m_pairs[12];            // +0x3C8
    char        m_428[0x560 - 0x428];
    int         m_560;                  // +0x560
    char        m_564[0x578 - 0x564];
    CEnvFile   *m_file;                 // +0x578 (slot 7 = Poll, 1 when idle)
    int         m_kind;                 // +0x57C 0..5 (see Configure)
    int         m_580;                  // +0x580
    int         m_mode;                 // +0x584 (1..0x18; see 0x18B250)
    bool        m_588;
    bool        m_589;
    bool        m_58A;
    bool        m_58B;

    void Shutdown();                    // 0x0018BD60 (this EAX; pickups.cpp)
    void Configure(int kind, int value, bool flag);     // 0x0018BED0 (this EAX, kind ECX, value EDX)
    bool IsIdle();                      // 0x0018BF50 (this EAX)
    bool Prepare();                     // 0x0018B250 (this EDI): the load state machine

    // Added for 0x18BC90 (TODO(header): +0x428/+0x42C/+0x56C are fields inside the pads above).
    unsigned char m_numSlots;           // +0x58C slots updated per frame
    CEnvData *&Data() { return *(CEnvData **)&m_564[0x56C - 0x564]; }
    int      &Field428() { return *(int *)&m_428[0]; }
    int      &Field42C() { return *(int *)&m_428[4]; }
    void Update();                      // 0x0018BC90 (this ESI)
};

// The globals Shutdown clears (pickup counters around 0x73A164).
#ifndef OWN_g_pickupState
#define g_pickupState IN_OBJECT(g_world, 0x12b764, int (*)[10])  // 0x0073A164
#else
extern int g_pickupState[10];  // 0x0073A164 (config/inobject_keep.txt)
#endif

#endif
