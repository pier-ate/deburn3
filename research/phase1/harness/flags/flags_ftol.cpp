// Flags case: float -> short conversions (x87 + _ftol2), and an inline-asm atan.
// 0xF3170 / 0xF31B0: this in ESI, two floats on the stack, callee-pop (ret 8).
//   (unsigned short)(f * k) is computed on x87 and converted with _ftol2 (0x244DF0), even under
//   /arch:SSE, whereas a conversion to a signed type uses cvttss2si.
// 0xBFAE0: atan via inline asm (fld y; fld x; fpatan; fstp r), times 180/pi. Float arg on the
//   stack (asm takes its address), result in XMM0.
// TARGET 0x000f3170 ?SetAngles@CSprite@@
// TARGET 0x000f31b0 ?SetScale@CSprite@@
// TARGET 0x000bfae0 ?AtanDeg@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif

extern "C" __declspec(naked) void _ftol2() { __asm ret }

struct CSprite
{
    char  pad[0x2c];
    unsigned short angle0, angle1;  // +0x2C, +0x2E (unsigned: forces x87 + _ftol2)
    unsigned short scale0, scale1;  // +0x30, +0x32
    void SetAngles(float a, float b);
    void SetScale(float a, float b);
};

// The two multiplies stay separate in the original. Written as one expression,
// `a * (1.0f / 180.0f) * 65535.0f` is folded into a single fmul by 182.04 (even with /Op);
// splitting it into two statements keeps both.
NOINL void CSprite::SetAngles(float a, float b)
{
    float pitch = a * (1.0f / 180.0f);
    float yaw = b * (1.0f / 360.0f);
    angle0 = (unsigned short)(pitch * 65535.0f);
    angle1 = (unsigned short)(yaw * 65535.0f);
}

NOINL void CSprite::SetScale(float a, float b)
{
    scale0 = (unsigned short)(a * 65535.0f);
    scale1 = (unsigned short)(b * 65535.0f);
}

inline float ATan2(float y, float x)
{
    float r;
    __asm fld y
    __asm fld x
    __asm fpatan
    __asm fstp r
    return r;
}

NOINL float AtanDeg(float t)
{
    return ATan2(t, 1.0f) * 57.29578f;
}

struct CThing { char pad[0x20]; CSprite *sprite; char pad2[0x60 - 0x24]; float v60; float v64; };
CThing g_things[4];
float g_f[4];

extern "C" __declspec(dllexport) void HarnessEntry(int i, float x, int e)
{
    CThing *t = &g_things[i];
    t->sprite->SetAngles(10.0f, t->v64);
    t->sprite->SetScale(1.0f, *(float *)&e);
    g_things[1].sprite->SetAngles(x, g_f[1]);
    g_things[1].sprite->SetScale(x, g_f[2]);
    float r = 1.0f / g_f[0];
    g_f[3] = 0.0f - AtanDeg(r * x);
}

