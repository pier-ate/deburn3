// A unit quaternion (x, y, z, w) with its rotation matrix as a member.
//
// MERGE ITEM (include/core/matrix.h): QuatToMatrix (out-of-line copy 0x13D10) is a member
// function of a quaternion type: written as `q.ToMatrix()` (this = q in EDX, return slot in EAX)
// callers set up the slot pointer first (`lea eax,[slot]; lea edx,[q]`), as at 0x166F03 and
// 0x13E64; written as the free function QuatToMatrix(q) they set up EDX first. This should
// replace QuatToMatrix in matrix.h (and fixes CQuatPos::ToMatrix 0x13E50's NONMATCHING).
#ifndef RACE_QUAT_H
#define RACE_QUAT_H

#include "core/matrix.h"

struct CQuat : CVec4
{
    CQuat() {}
    CQuat(__m128 m) : CVec4(m) {}

    // 0x00013D10 (app_001): same body as QuatToMatrix.
    CMatrix ToMatrix() const;
};

inline CMatrix CQuat::ToMatrix() const
{
    CVec4 s = *this * SQRT2;
    float xx = s.x * s.x;
    float yz = s.z * s.y;
    float xy = s.y * s.x;
    float wx = s.w * s.x;
    float xz = s.z * s.x;
    float wz = s.w * s.z;
    float wy = s.w * s.y;
    float yy = s.y * s.y;
    float zz = s.z * s.z;
    CMatrix m;
    m.row[0].x = 1.0f - yy - zz;
    m.row[0].y = wz + xy;
    m.row[0].z = xz - wy;
    m.row[1].x = xy - wz;
    m.row[1].y = 1.0f - xx - zz;
    m.row[1].z = wx + yz;
    m.row[2].x = wy + xz;
    m.row[2].y = yz - wx;
    m.row[2].z = 1.0f - xx - yy;
    return m;
}

#endif
