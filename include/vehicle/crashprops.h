// Placeholder views for the crash-physics object (src/vehicle/crashprops.cpp, 0x10C3B0-0x10EDF0).
// Only the fields the decompiled accessors touch are named.
#ifndef VEHICLE_CRASHPROPS_H
#define VEHICLE_CRASHPROPS_H

#include "core/matrix.h"

// 0x60-byte state block at +0x160 of the crash object.
struct CCrashState
{
    CVec4          a;                   // +0x00
    CVec4          b;                   // +0x10
    CVec4          c;                   // +0x20
    short          s30;                 // +0x30
    int            i34;                 // +0x34
    int            i38;                 // +0x38
    CVec4          d;                   // +0x40
    CVec4          e;                   // +0x50

    void CopyTo(CCrashState *out) const;    // 0x10E510 (this=ECX, out=EAX)
};

struct CCrashProp
{
    char           pad00[0xC0];
    CVec4          m_c0;                // +0xC0
    char           padD0[0x160 - 0xD0];
    CCrashState    m_state;             // +0x160

    CVec4 GetVec() const;               // 0x10C520 (this=ECX, result in EAX)
};

struct CEntityTable;
// 0x10E550 (index=EAX, table base=EDX): sets the 0x3C-byte record's float at +0x130 to -1, then calls 0x114D10.
struct CCrashRecord { float f[0x3C / 4]; };
struct CCrashRecords { char pad00[0x130]; CCrashRecord rec[1]; };
void ClearRecordSpeed(int index, CCrashRecords *records);

#endif
