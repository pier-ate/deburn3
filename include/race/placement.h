// A place for a camera, from the game's data: a position with a packed rotation. The camera that stands there is
// CB3BehaviourKeyFrame (camera/placedcamera.h).
#ifndef RACE_PLACEMENT_H
#define RACE_PLACEMENT_H

#include "core/matrix.h"         // CQuat

// 0x117520: unit quaternion from a 32-bit packed rotation (return slot
// in EAX, packed in EDI).
CQuat UnpackQuat(unsigned packed);
// 0x117240 (cdecl, quaternion pointer on the stack): the inverse of UnpackQuat.
unsigned PackQuat(const CQuat *q);

// One place in a recorded camera move (a .kfs file). The kind says whether m_pos is in the world or in the frame of a player's car.
// The same record as CCamKey (race/playerflow.h), which names what the track reads of it: the time and the upper bits of the flags.
struct CPlacement
{
    int      m_pad00;                   // CCamKey::time
    float    m_pos[3];                  // +0x04
    unsigned m_rot;                     // +0x10 packed rotation (UnpackQuat)
    unsigned m_flags;                   // +0x14 low 4 bits: EPlacementKind
    unsigned char m_player;             // +0x18 index into g_playerSlots
    unsigned char m_fovByte;            // +0x19 field of view, 0..255 -> 0..120 degrees

    CMatrix GetMatrix() const;          // 0x166EE0 (race/placement; this=EAX, return slot pushed, ret 4)
};

#endif
