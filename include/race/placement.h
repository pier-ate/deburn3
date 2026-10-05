// A position with a packed rotation (placeholder name). Read by the camera behaviour 0x15DA10
// (vtable 0x3A9384) through its +0x08 pointer: kind in the low 4 bits of +0x14, player slot in +0x18.
#ifndef RACE_PLACEMENT_H
#define RACE_PLACEMENT_H

#include "core/matrix.h"         // CQuat (was race/quat.h)

// 0x117520 (vehicle/playercarrumble): unit quaternion from a 32-bit packed rotation (return slot
// in EAX, packed in EDI).
CQuat UnpackQuat(unsigned packed);
// 0x117240 (vehicle/playercarrumble; cdecl, quaternion pointer on the stack, aligned frame): the inverse of UnpackQuat.
unsigned PackQuat(const CQuat *q);

struct CPlacement
{
    int      m_00;
    float    m_pos[3];                  // +0x04
    unsigned m_rot;                     // +0x10 packed rotation (UnpackQuat)
    unsigned m_flags;                   // +0x14 low 4 bits: kind
    unsigned char m_player;             // +0x18 index into g_playerSlots
    unsigned char m_fovByte;            // +0x19 field of view, 0..255 -> 0..120 degrees

    CMatrix GetMatrix() const;          // 0x166EE0 (race_002; this=EAX, return slot pushed, ret 4)
};

#endif
