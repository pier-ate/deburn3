// Flags case: 2D vector operators that return by value through EBP frames.
// 0x2DDC0 CVec2::operator*(float) const: this in ECX, scale in XMM0, return slot in EAX.
// 0x2DD80 CVec2::operator-(const CVec2&) const: this on the stack (!), operand in ECX,
//         return slot in EAX, ret 4.
// Both build the result in an 8-byte local and copy it out through integer registers.
// TARGET 0x0002ddc0 ??DCVec2@@
// TARGET 0x0002dd80 ??GCVec2@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif

// align(8) is what produces the EBP frame (push ebp / mov ebp,esp / sub esp,8, without an
// `and esp`). Without it the same code uses ESP addressing. Building into a named local is
// what produces the local + integer-register copy: VC 7.1 has no NRVO.
struct __declspec(align(8)) CVec2
{
    float x, y;
    CVec2() {}
    CVec2(float ax, float ay) : x(ax), y(ay) {}
    CVec2 operator*(float s) const;
    CVec2 operator-(const CVec2 &o) const;
};

NOINL CVec2 CVec2::operator*(float s) const
{
    CVec2 r;
    r.x = x * s;
    r.y = y * s;
    return r;
}

NOINL CVec2 CVec2::operator-(const CVec2 &o) const
{
    CVec2 r;
    r.x = x - o.x;
    r.y = y - o.y;
    return r;
}

struct CBody { CVec2 pos; CVec2 vel; };
struct COwner { char pad[0x2c]; CBody *body; char pad2[0x3c - 0x30]; float rate; };

COwner g_owners[4];
float g_out;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    COwner *w = &g_owners[i];
    float s = w->rate * 0.5f;
    CBody *b = w->body;
    b->pos = b->pos - b->vel * s;
    g_out = s + 1.0f;
    CBody *c = g_owners[0].body;
    c->pos = c->pos - c->vel * g_out;
}
