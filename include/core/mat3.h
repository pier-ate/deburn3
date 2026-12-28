// CMat3: a 3x3 matrix in three 16-byte rows (w lanes unused).
#ifndef CORE_MAT3_H
#define CORE_MAT3_H

#include "core/vec4.h"

// A rotation or an inertia tensor, where a CMatrix would carry a place that nobody needs.
struct CMat3
{
    CVec4 row[3];
    CMat3() {}
    CMat3 &operator=(const CMat3 &o) { row[0] = o.row[0]; row[1] = o.row[1]; row[2] = o.row[2]; return *this; }
};

#endif
