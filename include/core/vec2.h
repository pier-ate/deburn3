// CVec2: 2D float vector, used for screen positions and sizes.
//
// Must stay 8-byte aligned (seen in 0x2DDC0 and 0x2DD80; the original may have had a union with an __m64).
// Results are built in a named local. Separate copies: operator- at 0x2DD80, operator* at 0x2DDC0.
#ifndef CORE_VEC2_H
#define CORE_VEC2_H

struct __declspec(align(8)) CVec2
{
    float x, y;

    CVec2() {}
    CVec2(float ax, float ay) : x(ax), y(ay) {}

    // In-place set. Not the same code as writing x and y directly (0x2DF00 needs the call).
    void Set(float ax, float ay)
    {
        x = ax;
        y = ay;
    }

    // No separate copy found.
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

    // Must be members, not free functions (0xDB4E0 shows it).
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

// Component-wise product. Used as `size * CVec2(1.0f, 0.5f)` to place sprites (0x51790, 0x50300).
inline CVec2 operator*(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    return r;
}

// Component-wise quotient (0x1C35B0: (point - origin) / scale).
inline CVec2 operator/(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = a.x / b.x;
    r.y = a.y / b.y;
    return r;
}

#endif
