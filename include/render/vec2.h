// 2D vector used by the HUD and 2D code. 8-byte aligned (EBP frames without `and esp`, see
// flags-investigation.md rules 7-9); operators build a named local, so results go through an
// 8-byte temporary and two integer registers (VC 7.1 has no NRVO).
// TODO(merge): same type as research case flags_vec2 (0x2DD80/0x2DDC0); move to include/core.
#ifndef RENDER_VEC2_H
#define RENDER_VEC2_H

struct __declspec(align(8)) CVec2
{
    float x, y;

    CVec2() {}
    CVec2(float ax, float ay) : x(ax), y(ay) {}

    CVec2 operator+(const CVec2 &o) const { CVec2 r; r.x = x + o.x; r.y = y + o.y; return r; }
    CVec2 operator-(const CVec2 &o) const { CVec2 r; r.x = x - o.x; r.y = y - o.y; return r; }
    CVec2 operator*(float s) const { CVec2 r; r.x = x * s; r.y = y * s; return r; }
};

#endif
