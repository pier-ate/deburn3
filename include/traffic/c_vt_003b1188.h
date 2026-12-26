// The object with vtable C_vt_003B1188 (0x3B1188; slots 2 and 3 are 0x125B30 and 0x125BF0, which
// override CVtCar::Arm and CVtCar::Reset). Same layout as CCarView (traffic/carview.h) but seen
// as a CVtCar. Placeholder names. Added by batch p3_trf.
#ifndef TRAFFIC_C_VT_003B1188_H
#define TRAFFIC_C_VT_003B1188_H

#include "vehicle/vtcar.h"
#include "gamemodes/carparts.h"

// A state block the car keeps at +0x220: five pointers into its own arrays, two counters and the
// arrays themselves (0x600 bytes). 0x122C20 copies it member by member.
struct CTrailState
{
    struct Hdr { void *arr[5]; int a, b; } m_hdr;   // +0x00 five pointers to the arrays below, two counters
    struct E3 { char a, b, c; } m_a[40];            // +0x1C
    char  pad94[0xA0 - 0x94];
    struct E16 { int a, b, c, d; } m_b[40];         // +0xA0
    CVec4 m_c[22];                      // +0x320
    short m_d[60];                      // +0x480
    struct E12 { float x, y, z; } m_e[22];          // +0x4F8
};

// 0x00122C20 (stdcall, dst then src, returns dst).
CTrailState *__stdcall CopyTrailState(CTrailState *dst, const CTrailState *src);

class C_vt_003B1188 : public CVtCar
{
public:
    // Slot 2 (0x125B30, ret 8) and slot 3 (0x125BF0): the virtuals are declared non-virtual
    // like CVtCar's (the 16-aligned members would pad the vptr).
    void Arm(char value, int unused);
    void Reset();

    char          pad4D0[0xCA0 - 0x4D0];
    void         *m_CA0;                // +0xCA0
    char          padCA4[0xCB0 - 0xCA4];
    void         *m_CB0;                // +0xCB0
    char          padCB4[0xCC0 - 0xCB4];
    CCarDef      *m_def;                // +0xCC0
    CCarDamage   *m_damage;             // +0xCC4
    char          padCC8[0x1169 - 0xCC8];
    signed char   m_numWheels;          // +0x1169
    char          pad116A;
    char          m_116B;               // +0x116B
    float         m_116C;               // +0x116C

    CTrailState *Trail() { return (CTrailState *)((char *)this + 0x220); }
};

// The traffic car, vtable C_vt_003B11EC (0x3B11EC, 6 slots; 64 instances of 0x2430 bytes at
// 0x60EA00+0x70090). In the game it derives from C_vt_003B1188 (ctor 0x1A99F0, config/vtables.csv);
// here it is declared on its own with a real vptr, because CVtCar keeps its virtuals non-virtual
// (its 16-aligned members would pad the vptr). Slot 1's body (0x1213A0) is also slot 14 of
// C_vt_003AC6F8 (ICF). Formerly include/traffic/c_vt_003b11ec.h (p139_tiny).
class C_vt_003B11EC
{
public:
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03();
    // q30x: the slots above are the interface only; the table (debug/entitymgr_types.h g_vtPoolCar) holds these two as slots 1 and 3.
    void Func_1213A0();                 // 0x1213A0 (this=ECX): calls slot 3 (jmp [eax+0xC])
    void Func_1213B0();                 // 0x1213B0 (this=ECX): when armed, runs C_vt_003B1188::Reset

    char m_pad04[0x210 - 4];
    bool m_armed;                       // +0x210 (CVtCar::m_armed)
};

#endif
