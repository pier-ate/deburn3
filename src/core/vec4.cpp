// Small maths functions of the headers in include/core (maths.h, vec4.h, matrix.h, colour.h) that the game also has as
// functions of their own (0x114E0-0x11FA8). A HEADER_INLINE line (core/defs.h) only names the address; the code is in the
// header. src/app/mathcopies.cpp has more of them.
#include "core/defs.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "core/colour.h"

// FUNCTION: 0x000114e0 ?Min@@YAHHH@Z
HEADER_INLINE(int Min(int a, int b))

// FUNCTION: 0x00011510 ?Max@@YAHHH@Z
HEADER_INLINE(int Max(int a, int b))

// FUNCTION: 0x00011540 ?GetX@CVec4@@
HEADER_INLINE(float CVec4::GetX() const)

// FUNCTION: 0x00011550 ?GetY@CVec4@@
HEADER_INLINE(float CVec4::GetY() const)

// FUNCTION: 0x00011560 ?SetY@CVec4@@
HEADER_INLINE(void CVec4::SetY(float a))

// FUNCTION: 0x00011570 ??GCVec4@@
HEADER_INLINE(CVec4 CVec4::operator-() const)

// FUNCTION: 0x000115c0 ??XCVec4@@QAE?AU0@M@Z
HEADER_INLINE(CVec4 CVec4::operator*=(float s))

// FUNCTION: 0x00011610 ??DCVec4@@QBE?AU0@M@Z
HEADER_INLINE(CVec4 CVec4::operator*(float s) const)

// FUNCTION: 0x00011640 ?Normalise@CVec4@@
HEADER_INLINE(void CVec4::Normalise())

// FUNCTION: 0x000116a0 ??4CVec4@@
HEADER_INLINE(CVec4 CVec4::operator=(const CVec4 &o))

// FUNCTION: 0x000116d0 ?GetZ@CVec4@@
HEADER_INLINE(float CVec4::GetZ() const)

// FUNCTION: 0x000116e0 ??DCMatrix@@
HEADER_INLINE(CMatrix CMatrix::operator*(const CMatrix &b) const)

// FUNCTION: 0x000117e0 ??XCMatrix@@
HEADER_INLINE(CMatrix CMatrix::operator*=(const CMatrix &b))

// FUNCTION: 0x00011900 ?Rotation@CMatrix@@
HEADER_INLINE(CMatrix CMatrix::Rotation(const CVec4 &axis, float degrees))

// FUNCTION: 0x00011af0 ??4CMatrix@@
HEADER_INLINE(CMatrix &CMatrix::operator=(const CMatrix &o))

// FUNCTION: 0x00011b10 ?GetQuat@CMatrix@@
HEADER_INLINE(void CMatrix::GetQuat(CVec4 &q) const)

// FUNCTION: 0x00011d90 ?QuatRight@@
HEADER_INLINE(CVec4 QuatRight(const CVec4 &q))

// FUNCTION: 0x00011e50 ?QuatUp@@
HEADER_INLINE(CVec4 QuatUp(const CVec4 &q))

// FUNCTION: 0x00011f10 ?Set@CRGBA@@
HEADER_INLINE(void CRGBA::Set(const CVec4 &colour))
