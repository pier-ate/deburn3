// A 0x190-byte block of the car record (+0x300 of the object copied by 0x118E60): scalars interleaved with
// CVec4 members. CVec4 has a user-written operator=, so the implicit assignment is member-wise (mov for the
// scalars, movaps for the vectors), which is what the out-of-line copy at 0x00119A10 does.
// Provisional: members are named by offset only.
#ifndef VEHICLE_CARSTATE_H
#define VEHICLE_CARSTATE_H

#include "core/vec4.h"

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
    CVec4         v140;                         // +0x140
    CVec4         v150;                         // +0x150
    int           i160, i164, i168, i16C, i170, i174, i178, i17C, i180;   // +0x160
    char          c184, c185;                   // +0x184
    char          pad186[0x188 - 0x186];
    int           i188, i18C;                   // +0x188

    CCarStateBlock &operator=(const CCarStateBlock &o);     // 0x00119A10 (this=EAX, o=ECX): member-wise copy
};
typedef char CheckSize_CCarStateBlock[sizeof(CCarStateBlock) == 0x190 ? 1 : -1];

#endif
