// Flags investigation: source-shape variants (the evidence behind the rules of thumb in
// docs/research/flags-investigation.md). Only the variants marked "matches" match; that's
// expected, so this case always exits non-zero.
//
// 0x19FB0 fabs: intrinsic fabsf (no) vs inline-asm Abs (matches)
// TARGET 0x00019fb0 ?NearZeroIntrinsic@@
// TARGET 0x00019fb0 ?NearZeroAsm@@
// 0xF31B0 float -> 16-bit: signed short (cvttss2si, no) vs unsigned short (x87 + _ftol2, matches)
// TARGET 0x000f31b0 ?ScaleSigned@CSpriteS@@
// TARGET 0x000f31b0 ?ScaleUnsigned@CSprite@@
// 0xF3170 constant multiplies: one expression (folded, no) vs two statements (matches)
// TARGET 0x000f3170 ?AnglesOneExpr@CSprite@@
// TARGET 0x000f3170 ?AnglesSplit@CSprite@@
// 0x2DDC0 vec2 * float: unaligned + return temporary (no), unaligned + named local (no),
// align(8) + named local (matches, given a caller with a 16-aligned frame)
// TARGET 0x0002ddc0 ??DCVec2U@@
// TARGET 0x0002ddc0 ??DCVec2N@@
// TARGET 0x0002ddc0 ??DCVec2A@@
// 0x10FBC0 switch: `default:` (table 0..4, no) vs cases 5..7 listed without default (matches)
// TARGET 0x0010fbc0 ?CatDefault@CEntity@@
// TARGET 0x0010fbc0 ?CatListed@CEntity@@

#include <math.h>

// ---- fabs ----
inline float Abs(float x)
{
    __asm fld x
    __asm fabs
    __asm fstp x
    return x;
}
bool NearZeroIntrinsic(float v) { if (fabsf(v) <= 1.52587890625e-05f) return true; return false; }
bool NearZeroAsm(float v)       { if (Abs(v) <= 1.52587890625e-05f) return true; return false; }

// ---- float -> 16-bit ----
extern "C" __declspec(naked) void _ftol2() { __asm ret }
struct CSprite
{
    char pad[0x2c];
    unsigned short a0, a1, s0, s1;
    void ScaleUnsigned(float a, float b);
    void AnglesOneExpr(float a, float b);
    void AnglesSplit(float a, float b);
};
// Only the destination type matters: (short) stored into an unsigned short field still
// goes through x87 + _ftol2.
struct CSpriteS { char pad[0x30]; short s0, s1; void ScaleSigned(float a, float b); };
void CSpriteS::ScaleSigned(float a, float b)
{ s0 = (short)(a * 65535.0f); s1 = (short)(b * 65535.0f); }
void CSprite::ScaleUnsigned(float a, float b)
{ s0 = (unsigned short)(a * 65535.0f); s1 = (unsigned short)(b * 65535.0f); }
void CSprite::AnglesOneExpr(float a, float b)
{ a0 = (unsigned short)(a * (1.0f / 180.0f) * 65535.0f); a1 = (unsigned short)(b * (1.0f / 360.0f) * 65535.0f); }
void CSprite::AnglesSplit(float a, float b)
{ float p = a * (1.0f / 180.0f); float y = b * (1.0f / 360.0f);
  a0 = (unsigned short)(p * 65535.0f); a1 = (unsigned short)(y * 65535.0f); }

// ---- vec2 by value ----
struct CVec2U { float x, y; CVec2U() {} CVec2U(float a, float b) : x(a), y(b) {}
    CVec2U operator*(float s) const; };
CVec2U CVec2U::operator*(float s) const { return CVec2U(x * s, y * s); }
struct CVec2N { float x, y; CVec2N operator*(float s) const; };
CVec2N CVec2N::operator*(float s) const { CVec2N r; r.x = x * s; r.y = y * s; return r; }
struct __declspec(align(8)) CVec2A { float x, y; CVec2A operator*(float s) const; CVec2A operator-(const CVec2A &o) const; };
CVec2A CVec2A::operator*(float s) const { CVec2A r; r.x = x * s; r.y = y * s; return r; }
CVec2A CVec2A::operator-(const CVec2A &o) const { CVec2A r; r.x = x - o.x; r.y = y - o.y; return r; }

// ---- switch ----
struct COwner { char pad[0x242b]; char team; };
struct CEntity { char kind; char pad[0xb]; COwner *owner; int CatDefault() const; int CatListed() const; };
char g_localTeam;
int CEntity::CatDefault() const
{
    int t = g_localTeam;
    switch (kind) {
    case 0: case 2: return 0;
    case 1: return 1;
    case 3: return 2;
    case 4: return owner->team == t ? 3 : 5;
    default: return 6;
    }
}
int CEntity::CatListed() const
{
    int t = g_localTeam;
    switch (kind) {
    case 0: case 2: return 0;
    case 1: return 1;
    case 3: return 2;
    case 4: return owner->team == t ? 3 : 5;
    case 5: case 6: case 7: return 6;
    }
    return 6;
}

float g_f[8]; volatile int g_sink; CSprite *g_spr[2]; CSpriteS *g_sprs[2];
struct CBodyU { CVec2U p, v; } g_bu; struct CBodyN { CVec2N p, v; } g_bn; struct CBodyA { CVec2A p, v; } g_ba;
CEntity g_ents[2];

// Call sites matter for the aligned variant: with the two `p - v * s` chains below (the shape
// of flags_vec2 and of the original caller 0x51970) the operator has no `and esp,-8`, like
// the original. With a single call site, or with the result stored straight to a global, the
// compiler adds `and esp,-8` (mechanism not pinned down; see flags-investigation.md).
const bool g_tab[7][7] = { { true } };
CBodyA *g_pba[2];
void StepA(float s)
{
    CBodyA *b = g_pba[0];
    b->p = b->p - b->v * s;
    g_f[7] = s + 1.0f;
    CBodyA *c = g_pba[1];
    c->p = c->p - c->v * g_f[7];
}

extern "C" __declspec(dllexport) void HarnessEntry(int i, float x, int e)
{
    if (!NearZeroIntrinsic(g_f[i] * x)) g_sink = 1;
    if (!NearZeroAsm(g_f[i] * x)) g_sink = 2;
    g_sprs[i]->ScaleSigned(1.0f, *(float *)&e);  g_sprs[1]->ScaleSigned(x, g_f[2]);
    g_spr[i]->ScaleUnsigned(1.0f, *(float *)&e); g_spr[1]->ScaleUnsigned(x, g_f[2]);
    g_spr[i]->AnglesOneExpr(10.0f, g_f[3]);      g_spr[1]->AnglesOneExpr(x, g_f[2]);
    g_spr[i]->AnglesSplit(10.0f, g_f[3]);        g_spr[1]->AnglesSplit(x, g_f[2]);
    float s = g_f[4] * 0.5f;
    g_bu.v = g_bu.p * s; g_bn.v = g_bn.p * s; StepA(s);
    if (g_tab[g_ents[i].CatDefault()][g_ents[0].CatDefault()]) g_sink = 3;
    if (g_tab[g_ents[i].CatListed()][g_ents[0].CatListed()]) g_sink = 4;
}
