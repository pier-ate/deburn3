// The damage state of a car as a player's car saves it before a crash and puts it back afterwards (vehicle/localplayercar.cpp):
// CCarSimState is SCarDamage of physics/cardamage.h, and CCarStateBlock, the 0x190 bytes at its +0x300, is the damage solver
// SCarPartFx. Look there for what the members are. These two only exist for their assignment operators, which copy member by
// member, with the members in the sizes that the game's copy uses; so most are named by offset.
#ifndef VEHICLE_CARSTATE_H
#define VEHICLE_CARSTATE_H

#include "core/vec4.h"
#include "core/matrix.h"

struct __declspec(align(16)) CCarStateBlock
{
    int           i00, i04, i08, i0C, i10, i14, i18, i1C, i20, i24, i28, i2C, i30, i34, i38, i3C, i40;   // +0x00
    char          c44, c45, c46, c47;           // +0x44
    char          pad48[0x50 - 0x48];
    CVec4         v50;                          // +0x50
    CVec4         v60;                          // +0x60
    int           i70;                          // +0x70
    char          pad74[0x80 - 0x74];
    CVec4         v80;                          // +0x80
    CVec4         v90;                          // +0x90
    char          cA0;                          // +0xA0
    char          padA1[0xB0 - 0xA1];
    CVec4         vB0;                          // +0xB0
    CVec4         vC0;                          // +0xC0
    char          cD0;                          // +0xD0
    char          padD1[0xE0 - 0xD1];
    CVec4         vE0;                          // +0xE0
    CVec4         vF0;                          // +0xF0
    char          c100;                         // +0x100
    char          pad101[0x110 - 0x101];
    CVec4         v110;                         // +0x110
    CVec4         v120;                         // +0x120
    char          c130;                         // +0x130
    char          pad131[0x140 - 0x131];
    CVec4         hitPos;                         // +0x140
    CVec4         hitDir;                         // +0x150
    int           i160, i164, i168, i16C, i170, i174, i178, i17C, i180;   // +0x160
    char          c184, c185;                   // +0x184
    char          pad186[0x188 - 0x186];
    int           i188, i18C;                   // +0x188

    CCarStateBlock &operator=(const CCarStateBlock &o);     // 0x00119A10 (this=EAX, o=ECX): member-wise copy
};
typedef char CheckSize_CCarStateBlock[sizeof(CCarStateBlock) == 0x190 ? 1 : -1];

// One 0x18-byte record of CCarSimState (two arrays of two at +0xF00 / +0xF30). Must have its own assignment operator.
struct CCarSimSlot
{
    int i00, i04, i08, i0C, i10, i14;

    CCarSimSlot &operator=(const CCarSimSlot &o)
    {
        i00 = o.i00; i04 = o.i04; i08 = o.i08; i0C = o.i0C; i10 = o.i10; i14 = o.i14;
        return *this;
    }
};

// What CVehicle::m_damage points to. StartCrashingPlayer (0x118E30) saves it in CVehicle::m_savedSimState, StopCrashingPlayer
// (0x119C00) restores it. CCarPartState (entitytable.h) is a partial view of the same block.
struct __declspec(align(16)) CCarSimState
{
    CMatrix        m000[12];                    // +0x000
    CCarStateBlock m300;                        // +0x300
    CVec4          groundNormal;                        // +0x490
    int            i4A0, i4A4, i4A8;            // +0x4A0
    char           wheelState[12];                    // +0x4AC (+0x4B2: per-part state bytes)
    int            i4B8[18];                    // +0x4B8
    CMatrix        m500[16];                    // +0x500
    CMatrix        m900[12];                    // +0x900
    CMatrix        mC00[12];                    // +0xC00
    CCarSimSlot    sF00[2];                     // +0xF00
    CCarSimSlot    sF30[2];                     // +0xF30
    int            iF60[36];                    // +0xF60
    CVec4          vFF0;                        // +0xFF0
    CVec4          explosion;                       // +0x1000 where (x, y, z) and when the car exploded
    int            i1010;                       // +0x1010
    char           c1014[16];                   // +0x1014 SCarDamage::level to payloadDropped, all one byte each
    int            i1024, gear, engineRpm;         // +0x1024
    char           c1030[4];                    // +0x1030

    CCarSimState &operator=(const CCarSimState &o);     // 0x00118E60 (this=ESI, o=EDI): member-wise copy
};
typedef char CheckSize_CCarSimState[sizeof(CCarSimState) == 0x1040 ? 1 : -1];

#endif
