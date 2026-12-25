// CVec2: 2D float vector, 8-byte aligned.
//
// The 8-byte alignment is what gives the EBP frame without `and esp` seen in 0x2DDC0/0x2DD80
// (an __m64 member or a double would do the same; the MMX-using caller at 0x51970 hints at an
// __m64 union, unconfirmed). Results are built in a named local, which VC 7.1 copies out through
// two integer registers (no NRVO). Out-of-line copies: operator- at 0x2DD80 (this on the stack,
// operand in ECX, return slot in EAX, ret 4), operator* at 0x2DDC0 (this in ECX, s in XMM0).
// See research/phase1/harness/flags/flags_vec2.cpp and harness/core/maths.verify.cpp.
#ifndef CORE_VEC2_H
#define CORE_VEC2_H

struct __declspec(align(8)) CVec2
{
    float x, y;

    CVec2() {}
    CVec2(float ax, float ay) : x(ax), y(ay) {}

    // In-place set. Inlined, `this` keeps its thiscall preference for ECX: the game copies the
    // pointer (`mov ecx,esi; movss [ecx],..; movss [ecx+4],..`) at each call (0x2DF00).
    void Set(float ax, float ay)
    {
        x = ax;
        y = ay;
    }

    // No out-of-line copy found yet; placed first, as in the render pilot's header (header order is address order).
    CVec2 operator+(const CVec2 &o) const
    {
        CVec2 r;
        r.x = x + o.x;
        r.y = y + o.y;
        return r;
    }

    // 0x0002DD80
    CVec2 operator-(const CVec2 &o) const
    {
        CVec2 r;
        r.x = x - o.x;
        r.y = y - o.y;
        return r;
    }

    // m55x (from m49x's 0xDB4E0): members, not free functions (a free operator== gives the caller other symbol numbers: 33 rows there).
    bool operator==(const CVec2 &o) const { return x == o.x && y == o.y; }
    bool operator!=(const CVec2 &o) const { return x != o.x || y != o.y; }

    // Componentwise +=, in place (0xDAED0 adds the layout box position into the point it built).
    CVec2 &operator+=(const CVec2 &o)
    {
        x += o.x;
        y += o.y;
        return *this;
    }

    // Componentwise -=, in place.
    CVec2 &operator-=(const CVec2 &o)
    {
        x -= o.x;
        y -= o.y;
        return *this;
    }

    // 0x0002DDC0
    CVec2 operator*(float s) const
    {
        CVec2 r;
        r.x = x * s;
        r.y = y * s;
        return r;
    }
};

// Component-wise product (from the HUD pilot). Used as `size * CVec2(1.0f, 0.5f)` in sprite
// placement: x*1 folds away, but the operand is still built in memory and copied, which is the
// pattern at 0x51790/0x50300. No out-of-line copy found.
inline CVec2 operator*(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    return r;
}

// Component-wise quotient (p156_cg1, 0x1C35B0: (point - origin) / scale).
inline CVec2 operator/(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = a.x / b.x;
    r.y = a.y / b.y;
    return r;
}

#endif
