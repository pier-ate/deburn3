// render_006 (config/tu_split.csv, 0x32930-0x340E0): lens flare quad set-up and drawing.
// 0x32930, 0x32DC0 and 0x33270 are not decompiled yet.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/matrix.h"
#include <xtl.h>
#include "core/conv.h"
#include "rw/rwcore.h"
#include "render/flare.h"
#include "render/graphicsmgr.h"
#include "game/gameobj.h"
#include "render/radialblur.h"

// The file's own constants, in the game's order (row 66 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "world/skytexture.h"           // krSkyDomeStart 0x004D920C, krSkyTop 0x004D93E4, krMirrorV0 0x004D93F4, krLowerSkyV1 0x004D93FC
const float krFlarePixelCentre = 0.53125f;                              // half a pixel and a 32nd

const float krLensDim = 50.0f / 255.0f * krUnitScale;                   // 0x004D93F8 0.196078 our reading of 0.196078; nothing reads it

// The styles of the car light trails (read by CStreak::Init, render_007.cpp). The compiler does not fold a product with
// krUnitScale, so everything behind the first one is filled at start-up (0x25EE20).
#include "render/trails.h"
CStreakDef g_streakDefs[24] = {                                         // 0x004182A0
#include "streakdefs.inc"
};

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (declared in hud/hudwidget.h)

struct CFlareUV { float u, v; };

extern const float g_k395BE0;  // 0x00395BE0
#include "core/rdataconst.h"            // g_k3B168C (1.0f, opaque pool read)

// ---- 0x33130 FlushFlareA: the sun's occlusion test (MVP draft mvp_loop45, matched in match_m13) ----
#include "world/environment.h"
#include "debug/entitymgr.h"                // SVehicleFlags::Func_1A9C40, the folded empty constructor

// Round 45 drafts (sun flare occlusion, effects pass, blob shadows). Gated behind B3_MVP_FLARE until
// mvp_loop48 fixed the shadow (DrawShadow 0x19A7C0 scale/alpha/segment), the test quad's UV set and
// FlushFlareC's colour conversion, and ran them 150+ s of race without a fault.
// (esc230) The B3_MVP SpawnFlare forwarder that was here is gone: environment.cpp calls SetupFlareA 0x32DC0
// itself (SpawnFlare was a trap in the final link). The includes, the history type and 0x38200 below are
// harness-visible (p565).

// ---- 0x17F7E0: the effects' draw pass after CB3EffectsManager::Render (MVP draft, mvp_loop45) ----
#include "physics/corona.h"
#include "render/trails.h"
#include "render/sparkpool.h"
#include "render/glowpool.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "core/ftoi.h"                      // FloatToInt (DrawLightTrails' colour packing)
#include "vehicle/collisionhull.h"          // Vec4Min (DrawLightTrails' 255 clamp)
#include "core/normaliseone.h"
#define g_752D81 IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81 (gamemodes/modes007.h; a blue screen tint when set)

// ---- 0x38200 / 0x367C0: the particle trails (CTrail, fx+0x39DD0 x6; trail 0 takes the wall-scrape points
// of FxBurst182CB0 through CTrail::AddPoint 0x365D0). MVP drafts from the disassembly (mvp_loop57).
// Per view a history of 18 camera matrices (g_graphicsManager+0x500) with the time each was taken; 0x38200
// shifts it every 1/96 s, 0x367C0 draws each trail point as a quad between its positions at two history
// times, each seen through that time's camera (motion-blurred streaks), in immediate mode.
#include "render/trailcamhist.h"        // g_trailCamHist (k1t: shared with corona.cpp's 0x17EE00)
CFlareVertex g_flareVerts[4];                            // 0x004D9240


// FUNCTION: 0x00032930
// i6b 196 -> MATCH: the elements are read through the by-value accessors GetX() .. GetZ() and written in their natural order (196 -> 30: VC
// then multiplies in the written order), plain literals instead of the opaque g_k3B168C / g_k3B16C0 (30 -> 4), the translation in a local (4 -> 0).
// Superseded notes (i1b 203 -> 196, a climb over statement order and parentheses. h16b: 203 holds, ~150 more climber builds with the products written as the game multiplies them (row references, all sum forms): best 232. h9b: 203 holds, 146 climber builds of a rewrite in the natural order, best 235. h2f 236 -> 203: the rows copy-constructed (`CVec4 a(m->row[0])`), inv declared after the first scale, det summed with `+=` in the game's y, z, x order; 196 with x before z, not landed because it is not the game's sum. ~390 climber builds of element order, operand order, sign-vector order. w51k re-measured 236, no change: det's three products in any source order (`a.x*row0.x + y*b.x + z*c.x`, operands swapped, all identical asm: VC canonicalises the commutative order, the game's y,z,x vs ours z,x,y follows from ours hoisting c.x into XMM1 early) and swapping the one/neg declaration order (only the .rdata layout moves) change nothing; the game's inv lives in the slot [esp+0xc] that the later `operator*=(float)` temporaries reuse (stores xmm3 back to it), i.e. its range is split by pressure at the det (a.y/a.z in XMM4/5 there, b.y/c.y/b.z/c.z in XMM0-3); ours loads b.y,b.z right after the b copy (game: b.z, c.y, c.z, b.y in use order) and so frees no register for it; slot order a/b/c = 0x10/0x20/0x30 in the game, b/c/a in ours (all nine elements are read once after value numbering: a tie by last use, not a source form found); w49o 242 -> 236: the sign vectors and inv take their 1.0f / -1.0f from the opaque pool objects `g_k3B168C[0]` / `g_k3B16C0` (harness/render/render_006.consts.nogl.cpp): the game loads both into XMM0/XMM1 at entry, a literal -1.0f was loaded late into XMM4. Left: the row copies sit at 0x30/0x10/0x20 in ours, 0x10/0x20/0x30 in the game (declaration order of a/b/c does not move them; a separate `CVec4 a; a = row0;` is 367), inv in a stack slot, the divide's 1.0 reloaded from memory (`g_k3B168C[0] / det` scored the same). older: esc426 246 -> 242: `float inv = 1.0f; if (!IsNearZero(det)) inv = 1.0f / det;` (the game stores 1.0 into inv's slot at entry with the sign vectors and divides over it); still left: the game keeps inv in a STACK slot (ours XMM4; CONV_EXPOSE(inv) 244, worse), row copies a/b/c at 0x10/0x20/0x30 (ours 0x30/0x10/0x20); structure right (cofactors, sign vectors, det/IsNearZero, operator*=(float), operator-) but schedule/regs differ: game loads b.z,c.y,c.z,b.y into regs right after the row copies, ours reloads from memory and puts a/b/c at other slots; tried: row copy order, sp/sn first, float locals, inv first)
// In-place inverse of an affine matrix (rows 0-2 by adjugate / determinant, row 3 = -(t * R^-1)); `this` in EAX.
extern inline void MatrixInverse(CMatrix *m)     // h1f: a COMDAT in the game: 0x33130 reloads EAX = &m after it
{
    CVec4 sp, sn;
    CVec4 a(m->row[0]);
    CVec4 b(m->row[1]);
    CVec4 c(m->row[2]);
    sp.x = 1.0f;
    sp.y = -1.0f;
    sp.z = 1.0f;
    sn.x = -1.0f;
    sn.y = 1.0f;
    sn.z = -1.0f;
    float inv = 1.0f;

    m->row[0].x = b.GetY() * c.GetZ() - b.GetZ() * c.GetY();
    m->row[0].y = a.GetY() * c.GetZ() - a.GetZ() * c.GetY();
    m->row[0].z = a.GetY() * b.GetZ() - a.GetZ() * b.GetY();
    m->row[0] *= sp;
    float det = m->row[0].y * b.GetX();
    det += c.GetX() * m->row[0].z;
    det += m->row[0].x * a.GetX();
    if (!IsNearZero(det))
        inv = 1.0f / det;
    m->row[0] *= inv;

    m->row[1].x = b.GetX() * c.GetZ() - b.GetZ() * c.GetX();
    m->row[1].y = a.GetX() * c.GetZ() - a.GetZ() * c.GetX();
    m->row[1].z = a.GetX() * b.GetZ() - a.GetZ() * b.GetX();
    m->row[1] *= sn;
    m->row[1] *= inv;

    m->row[2].x = b.GetX() * c.GetY() - b.GetY() * c.GetX();
    m->row[2].y = a.GetX() * c.GetY() - a.GetY() * c.GetX();
    m->row[2].z = a.GetX() * b.GetY() - a.GetY() * b.GetX();
    m->row[2] *= sp;
    m->row[2] *= inv;

    CVec4 pos = Vec4Add(Vec4Add(m->row[0] * m->row[3].x, m->row[1] * m->row[3].y), m->row[2] * m->row[3].z);
    m->row[3] = -pos;
}

// FUNCTION: 0x00032c40
// dst[i] = src[i].xyz * m (rotation rows only, no translation). cdecl: everything on the stack,
// since the asm names the parameters.
// HAND-ASM: 0x32C40 has an EBP frame with no locals, the rows pinned in XMM4-XMM6 and a
// `dec ecx; jnz` loop over ESI/EDI (VC 7.1 counts up and compares); sibling of
// TransformPointsSSE 0x38C00.
void TransformVec3Array(const CVec4 *m, CVec4 *dst, const CVec4 *src, int n)
{
#if defined(_M_IX86)
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        mov     esi, src
        mov     edi, dst
        mov     ecx, n
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
#else
    do
    {
        __m128 t = _mm_mul_ps(_mm_load1_ps(&src->x), m[0].v);
        t = _mm_add_ps(t, _mm_mul_ps(_mm_load1_ps(&src->y), m[1].v));
        t = _mm_add_ps(t, _mm_mul_ps(_mm_load1_ps(&src->z), m[2].v));
        dst->v = t;
        dst++;
        src++;
    } while (--n);
#endif
}

static __forceinline CFlareUV FlareUV(float u, float v)
{
    CFlareUV r;
    r.u = u;
    r.v = v;
    return r;
}

static __forceinline void FlareUV(CFlareVertex &v, float u, float w)
{
    *(CVec2 *)&v.u = CVec2(u, w);
}

// FUNCTION: 0x00032ca0
// i9t: the pairs are plain CFlareUVs, not CVec2s. With CVec2 (8-aligned) this counted as one more aligned callee of
// CB3World::Construct 0x1A9C50, which then stopped merging the `add esp` of its two BuildEffectDome calls (link only).
// The zero stores come first: a zero use in the entry stretch pulls the zero register (EAX) over the whole body, so the CVec2 round trips use ECX/EDX.
void InitFlareQuad()
{
    g_flareTex = 0;
    g_flareArg = 0;
    *(CFlareUV *)&g_flareVerts[0].u = FlareUV(0.0f, 0.0f);
    *(CFlareUV *)&g_flareVerts[1].u = FlareUV(1.0f, 0.0f);
    *(CFlareUV *)&g_flareVerts[2].u = FlareUV(1.0f, 1.0f);
    *(CFlareUV *)&g_flareVerts[3].u = FlareUV(0.0f, 1.0f);
    g_flareCorners[0].x = 0.0f; g_flareCorners[0].y = 0.0f;
    g_flareCorners[1].x = 1.0f; g_flareCorners[1].y = 0.0f;
    g_flareCorners[2].x = 1.0f; g_flareCorners[2].y = 1.0f;
    g_flareCorners[3].x = 0.0f; g_flareCorners[3].y = 1.0f;
    g_flareFrame = 0;
}

// FUNCTION: 0x00032d80
bool SetFlareTextures(CTexture *tex, int arg, void *tex2)
{
    CONV_STACK(tex2);
    g_flareTex = (C2DTexture *)tex;
    g_flareArg = arg;
    g_flareTex2 = tex2;
    g_flareQueryIdx = 0;
    g_flareFrame = 0;
    g_flareSunTex = g_hudTextures->Find("envmapsun");
    return true;
}

// 0x00033130 FlushFlareA is further down (after FlushFlareC), with its own includes.

// 0x00033F20: queues the flare-B render states and draws the four corner vertices.
extern int g_rsCount;                   // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// The 4 vertices drawn by FlushFlareB (0x4D9198, stride 0x18); g_flareCorners is a view of their u, v.
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; CFlareQuadVertex() {} };  // (q34x) the constructor: LTCG's block of start-up objects
CFlareQuadVertex g_flareQuad[4];                         // 0x004D9198

// Flare globals written by 0x32DC0 (placeholder names; defined by the harness driver / datadefs).
extern bool  g_flareBehind;             // 0x0045D168 (the sun is behind the camera)
extern float g_flareSizeX;              // 0x0045D16C
extern int   g_flareWidth;              // 0x0045D12C
extern int   g_flareHeight;             // 0x0045D130
extern float g_flareSizeY;              // 0x0045D134
extern float g_flareAspect;             // 0x0045D178
extern float g_flareInvFov;             // 0x0045D17C
extern CVec2 g_flareScreen;             // 0x004D9200 the screen's size
extern CVec4 g_flareSunA;               // 0x004D9220
extern CVec4 g_flareSunB;               // 0x004D9300
extern CVec2 g_flareProj;               // 0x004D9408 the sun's place on it (0..1)

static inline int   GmInt(int off)   { return *(int *)((char *)&g_graphicsManager + off); }
static inline float GmFloat(int off) { return *(float *)((char *)&g_graphicsManager + off); }
struct CFlareXYZ { float x, y, z; };
static __forceinline void SetFlareXYZ(CFlareQuadVertex &q, const CVec4 &v)
{
    *(CFlareXYZ *)&q.x = *(const CFlareXYZ *)&v.x;      // a struct copy: integer moves
}

static __forceinline CVec4 FlareRight(const CVec4 &p)
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    CVec4 right = Vec4Cross(p, up);
    right.Normalise();
    return right;
}

// Stores one value of the flare's screen projection.
static __forceinline void SetFlareValue(float &out, float value) { out = value; }
static __forceinline void SetFlareValue(int &out, int value) { out = value; }

// FUNCTION: 0x00032dc0 ?SetupFlareA@@YAXPBUCVec4@@0MM@Z (MATCH, i5b 8 -> 0: the screen and projection globals are stored through SetFlareValue; the inlined references move the `*a` load in front of the size*2 and 128.0 loads (four of the stores are enough: ScreenW, InvFov, Height, ProjY; with SizeX as well it is 8 again). Older: prologue/convention (a=EAX->ESI, p=EDI, two stack floats) and TransformDirection out-of-line call match, r.z lands in XMM4 (game XMM3), the game holds a*128 in XMM4 and stores the globals later (frame 0x4c vs ours 0x5c: one slot too many); tried: CVec4 r; r = ..., right *= 6000, helper for the up/cross, w/h loads first; esc298 (score 20 left: the game loads *a before size*2 and computes ProjY as movss xmm2,[r.y]; mulss xmm2,xmm0): an `inv = 1/r.z` local in any operand order fixes ProjY but hoists the r.x load for ProjX (still 20), py precomputed (20), (1/r.z)*r.y (20); f4c 20 -> 8: ProjX keeps the expression, then `r.z = 1.0f / r.z` and ProjY = r.y * r.z (the reciprocal as a stored member, not a temp, is what keeps it in XMM0 and loads r.y into its own register; VC folds every pure-expression or named-local form to `mulss xmm0,[r.y]`). Left (2 rows, 8): `movaps xmm4,[a]` is the block's first instruction in the game, ours puts it after the size*2 and 128.0 loads; 40 forms: SunA before SizeX gives a, 128, size (27), a CVec4 copy/assign of *a before SizeX, `=` then `*=`, a `sun` temp, size *= 2, 2.0f * size, a 128 local, a reference: all 8 or worse; none of the flare globals has its address taken in the XBE, so it is not an alias barrier)
// f37c (8, unchanged): the two rows are the esc579 class (one independent load placed by the post-RA scheduler).
// Same code (8) with `col.v = a->v` read before SizeX and used for SunA, the same through a one-element __m128 array,
// `col *= 128.0f` on that copy, `g_flareSunA.v = a->v` before SizeX then `g_flareSunA *= 128.0f`. Worse: a CVec4[1]
// copy 38, a `sunA` local stored after SizeX 52, a `sizeX` local stored after SunA 27. With SunA's statement first
// the order is 128, a, .., size (27): inside one statement the constant is loaded before *a, so the game's
// a, size, 128 is not a statement order.
// Sets up the sun flare for FlushFlareA: projects the sun direction `p` into the view, fills the
// screen-size globals and builds the four corner positions (right/up from p, far-plane offsets).
// a = EAX, p = EDI, the two floats are on the stack (ret 0 / caller-pop).
// esc656: the parameter order is the header's (p, a). Until then this definition named them (a, p) while
// render/flare.h and the callers used (p, a): same mangled name, so every build linked, and the MVP scaled the
// sun's direction by 128 as its colour (a blood red sun) and projected the colour as the direction.
void SetupFlareA(const CVec4 *p, const CVec4 *a, float height, float size)
{
    CVec4 r;
    r = TransformDirection(*(const CMatrix *)((char *) & g_graphicsManager + 0x620), *p);
    if (r.z <= 0.01f) {
        g_flareBehind = true;
    } else {
        g_flareSizeX = size * 2.0f;
        g_flareSunA = *a * 128.0f;
        g_flareSunB = *a * 128.0f;
        int w = GmInt(0x998);
        int h = GmInt(0x99C);
        SetFlareValue(g_flareScreen.x, (float) w);
        SetFlareValue(g_flareScreen.y, (float) h);
        float aspect = g_flareScreen.y / g_flareScreen.x;
        aspect *= (1.0f / GmFloat(0x9A4));
        SetFlareValue(g_flareAspect, aspect * GmFloat(0x9A0));
        SetFlareValue(g_flareInvFov, 1.0f / GmFloat(0x9A0));
        SetFlareValue(g_flareSizeY, g_flareInvFov * height);
        SetFlareValue(g_flareProj.x, (1.0f / r.z) * r.x);
        g_flareBehind = false;
        SetFlareValue(g_flareWidth, w);
        SetFlareValue(g_flareHeight, h);
        r.z = 1.0f / r.z;
        SetFlareValue(g_flareProj.y, r.y * r.z);
    }
    {
        CVec4 right = FlareRight(*p);
        CVec4 upv = Vec4Cross(*p, right);
        upv.Normalise();
        CVec4 c = *(const CVec4 *)((char *) & g_graphicsManager + 0x660);
        CVec4 far8 = *p * 8000.0f;
        right *= 6000.0f;
        upv *= 6000.0f;
        SetFlareXYZ(g_flareQuad[0], Vec4Add(Vec4Add(Vec4Add(right, upv), c), far8));
        SetFlareXYZ(g_flareQuad[1], Vec4Add(Vec4Add(Vec4Add(-right, upv), c), far8));
        SetFlareXYZ(g_flareQuad[2], Vec4Add(Vec4Add(Vec4Sub(-right, upv), c), far8));
        SetFlareXYZ(g_flareQuad[3], Vec4Add(Vec4Add(Vec4Sub(right, upv), c), far8));
    }
}

// ---- 0x33740: draws the sun flare quad and its ghost sprites (called from EntityMgr_Prepare 0x1AE5F7) ----
// Globals read/written (placeholder names; defined by the harness driver / datadefs).
extern float g_flareFade;               // 0x0045D180 (fade, scaled by the visible fraction)
extern bool  g_flareNoZ;                // 0x0045D188
extern CTexture *g_rwXbStageTexture1;   // 0x0075DB74
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (environment.cpp)
class __single_inheritance Unk;
void __stdcall func_00011000(Unk *base, int stride, int count, void (Unk::*callback)());  // `vector constructor iterator'

// FUNCTION: 0x00033130
// t5x 19 -> MATCH: natural statement order, only blue's load in equal arms: that gives green one use more than blue, so green is
// coloured first (ECX) and blue second (EDX), and both masks stay in the last block, behind the first vertex's x.
// Superseded notes: (19; m18r 60 forms, unchanged, 6 in scratch (build/agent_m18r/l33.py z1), all registers right, only `and edx,0xff` stands in front of `addss xmm0,xmm4`: `tex` = g_flareTex volatile, `tex2` = g_flareTex2 plain, blue plain, store tex, red plain, store tex2, green volatile, `int hi; if (green > red) hi = (red << 8) | green; else hi = (red << 8) | green;`, vertex 0's x, `colour = hi << 8 | blue`. The equal arms give green ECX and blue EDX; blue's mask in the last expression 108, the vertex's x further up 71-145; m16r unchanged, 54 forms: both textures volatile into locals, blue plain, red and green volatile between the two binds gives every register at 23, only blue's conversion sinks behind green; m15r unchanged, 23 forms: the second bind right after g_2dBoundTexture and the vertex's x after the colour gives every register and the bind's place, left there only blue joined to the colour before green (33; equal arms on blue / green 34); m8r unchanged, ~59 forms: volatile second bind + red + green with a plain blue 29 (only blue's conversion sinks), blue volatile too 46 (only ECX / EDX exchanged between blue and the bind); m4b unchanged, 58 forms: the second bind loaded first 42 in every order of the colour parts, volatile red + green + bind 29, volatile blue 27;m2b: 10 forms, 42 at best; h2f: 101 climber builds over statement order and operand forms, none under 19. h1f 99 -> 19: skyU as a reference (-37), MatrixInverse and BlurSlotSet as
// COMDATs (-7, -17: the game reloads EAX = &m and ECX = 0 after them), the first vertex x before the colour and the
// second texture bind after it (-14). Left (5 moved rows): the game loads and stores the second bind through ECX
// before the green conversion takes ECX, ours the reverse. Tried: 9 colour forms (nested ARGB, by-reference / by-value
// helpers, steps: identical code), 24 positions of the binds and vertex statements (19-118). The notes below on the
// colour, the reloads and the u2 sums are solved. esc521 217 -> 134: the game's second `vector constructor iterator` call
// (0x33305, CVec2-sized elements x4) is an unused CVec2[4] local: declared, frame 0xb8 -> the game's 0xd8;
// tried: SKY_U + angle[i] operand order (same). Older: score 208, structure and calls as the game; left: the colour-pack schedule, TransformVec3Array reuses EAX=&m after MatrixInverse and the last BlurSlotSet pair reuses ECX=0 (the game reloads both: its callees act as COMDAT/clobber-all, R6b), the u2 sums load angle[i] first (game: skyU register copy + memory), and the hr==0 branch hoists the g_flareQueryIdx/g_flareNoZ stores above the unsigned-convert branch (game: after the fidiv); tried: iw/ih/skyU locals vs CSE'd expressions (the dir part now matches), operand order, fade local)
// The sun's occlusion test: draws the sun's screen rectangle (set up by SetupFlareA 0x32DC0) at the far
// depth inside a visibility test, textured with the sky texture at the sun's direction, and turns the
// visible-pixel count of an earlier frame's test into g_flareFade (0x45D180), which FlushFlareC 0x33740
// then uses for the flare's strength. Query indices cycle mod 10.
void FlushFlareA()
{
    if (g_flareBehind)
        return;
    float hw = g_flareSizeY;
    float cx = g_flareProj.x * g_flareScreen.x;     // b4x: the operands in the order the game loads them (the harness masks it)
    float hh = g_flareAspect * hw;
    float cy = g_flareProj.y * g_flareScreen.y;
    float left = cx - hw;
    float right = cx + hw;
    float top = cy - hh;
    float bottom = cy + hh;
    if (right <= 0.0f || left >= (float)g_flareWidth || bottom <= 0.0f || top >= (float)g_flareHeight)
        return;
    const float o = krFlarePixelCentre;
    const float z = 16775537.0f;
    g_2dBoundTexture = g_flareTex;
    g_rwXbStageTexture1 = (CTexture *)g_flareTex2;
    int red = (int)g_flareSunA.x;
    int green = (int)g_flareSunA.y;
    int blue;
    if (green > red)                        // t5x: equal arms, needed for the MATCH (register choice)
        blue = (int)g_flareSunA.z;
    else
        blue = (int)g_flareSunA.z;
    g_flareVerts[0].x = left + o;
    int colour = (((red | -256) << 8) | (green & 0xFF)) << 8 | (blue & 0xFF);
    g_flareVerts[0].y = top + o;    g_flareVerts[0].z = z; g_flareVerts[0].rhw = 1.0f;
    g_flareVerts[1].x = left + o;   g_flareVerts[1].y = bottom + o;  g_flareVerts[1].z = z; g_flareVerts[1].rhw = 1.0f;
    g_flareVerts[2].x = right + o;  g_flareVerts[2].y = bottom + o;  g_flareVerts[2].z = z; g_flareVerts[2].rhw = 1.0f;
    g_flareVerts[3].x = right + o;  g_flareVerts[3].y = top + o;     g_flareVerts[3].z = z; g_flareVerts[3].rhw = 1.0f;
    g_flareVerts[0].colour = colour;
    g_flareVerts[1].colour = colour;
    g_flareVerts[2].colour = colour;
    g_flareVerts[3].colour = colour;
    CVec4 dir[4];
    // esc521: an unused CVec2[4] local; the game still builds it with the vector constructor iterator
    // (0x33305: ctor 0x1A9C40, count 4, size 8), which is all that is left of it.
    CVec2 unusedUV[4];
    float angle[4], radial[4];
    dir[0].x = 1.0f / (float)g_flareWidth * g_flareVerts[0].x;  dir[0].y = 1.0f / (float)g_flareHeight * g_flareVerts[0].y;  dir[0].z = 1.0f;
    dir[1].x = 1.0f / (float)g_flareWidth * g_flareVerts[1].x;  dir[1].y = 1.0f / (float)g_flareHeight * g_flareVerts[1].y;  dir[1].z = 1.0f;
    dir[2].x = 1.0f / (float)g_flareWidth * g_flareVerts[2].x;  dir[2].y = 1.0f / (float)g_flareHeight * g_flareVerts[2].y;  dir[2].z = 1.0f;
    dir[3].x = 1.0f / (float)g_flareWidth * g_flareVerts[3].x;  dir[3].y = 1.0f / (float)g_flareHeight * g_flareVerts[3].y;  dir[3].z = 1.0f;
    CMatrix m;
    m = *(const CMatrix *)((char *)&g_graphicsManager + 0x620);
    MatrixInverse(&m);
    TransformVec3Array(m.row, dir, dir, 4);
    dir[0].Normalise();
    dir[1].Normalise();
    dir[2].Normalise();
    dir[3].Normalise();
    EnvDirToAngle(&angle[0], &dir[0].x, &radial[0]);
    EnvDirToAngle(&angle[1], &dir[1].x, &radial[1]);
    EnvDirToAngle(&angle[2], &dir[2].x, &radial[2]);
    EnvDirToAngle(&angle[3], &dir[3].x, &radial[3]);
    // matching: a reference, so the sum starts from the sky value (`movaps xmm0,xmm1; addss xmm0,[angle]`)
    const float &skyU = *(const float *)((char *)&g_environment + 0x134);
    g_flareVerts[0].u2 = (angle[0] + skyU) * 2.0f;  g_flareVerts[0].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[0].y;
    g_flareVerts[1].u2 = (angle[1] + skyU) * 2.0f;  g_flareVerts[1].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[1].y;
    g_flareVerts[2].u2 = (angle[2] + skyU) * 2.0f;  g_flareVerts[2].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[2].y;
    g_flareVerts[3].u2 = (angle[3] + skyU) * 2.0f;  g_flareVerts[3].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[3].y;
    RwXbSetRenderStateOOL(0x3b, 1);
    RwXbSetRenderStateOOL(0x3c, 1);
    RwXbSetRenderStateOOL(0x3a, 0x204);
    RwXbSetRenderStateOOL(0x3d, 0x35);
    RwXbSetRenderStateOOL(0x40, 0);
    RwXbSetRenderStateOOL(0x8f, 1);
    RwXbSetRenderStateOOL(0x42, 0x1d01);
    RwXbSetRenderStateOOL(0x93, 0);
    BlurSlotSet(0, 0xb, 0);
    BlurSlotSet(0, 1, 3);
    BlurSlotSet(1, 1, 3);
    RwXbSetVertexShader(GmInt(0x458));
    RwXbSetPixelShader(GmInt(0x45C));
    D3DDevice_BeginVisibilityTest();
    RwXbDrawWithState(8, 4, (int)g_flareVerts, 0x30);
    g_flareFrame = g_flareFrame % 10;
    D3DDevice_EndVisibilityTest(g_flareFrame);
    g_flareQueryIdx = g_flareQueryIdx % 10;
    UINT visible;
    HRESULT hr = D3DDevice_GetVisibilityTestResult(g_flareQueryIdx, &visible, 0);
    if (hr == 0) {
        g_flareFade = (float)visible / (float)(((int)bottom - (int)top) * ((int)right - (int)left));
        g_flareQueryIdx++;
        g_flareNoZ = true;
    } else if (hr == (HRESULT)0x88760828) {
        g_flareFade = 1.0f;
        g_flareNoZ = false;
    }
    g_flareFrame++;
    BlurSlotSet(0, 0xb, 0);
    BlurSlotSet(0, 1, 1);
    BlurSlotSet(1, 1, 1);
    g_2dBoundTexture = 0;
    g_rwXbStageTexture1 = 0;
}
extern int   g_flareAlpha;              // 0x0045D170 (alpha byte of the ghost colours)
extern CFlareVertex g_flareSunVerts[4]; // 0x004D9320 (stride 0x30)
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (debug/entitymgr.h)
// 0x0034C750 `?DestroyResource@D3D@@YGXPAUD3DResource@@@Z` in d3d8ltcg.lib (resource in EDI under LTCG), declared by
// its library name so that the whole-program link binds it (f41b / f41c).
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }

// One ghost of the flare (0x18 bytes at 0x386A70): position along the sun axis, size, rgb scale, uv set.
struct SFlareGhost { float pos, size, r, g, b; int uvSet; };
extern const SFlareGhost g_flareGhostTab[12];       // 0x00386A70
struct SFlareUVSet { CVec2 uv[4]; };                // the four corners' uv pairs (0x20 bytes)
extern SFlareUVSet g_flareGhostUV[8];               // 0x003FB9E0

// The rectangle's corners except v[0].x, which each caller stores first (matching: m9r).
static __forceinline void FlareCorners(CFlareVertex *v, float x0, float y0, float x1, float y1, float z, float w)
{
    v[0].y = y0; v[0].z = z; v[0].rhw = w;
    v[1].x = x0; v[1].y = y1; v[1].z = z; v[1].rhw = w;
    v[2].x = x1; v[2].y = y1; v[2].z = z; v[2].rhw = w;
    v[3].x = x1; v[3].y = y0; v[3].z = z; v[3].rhw = w;
}

// FUNCTION: 0x00033740
// m9r 128 -> MATCH, all in the ghost loop: `(r ? r : r) * scale` gives the copy of r (the plain product copies scale) and
// volatile reads of g and b the other two; v[0].x stored before `top` is formed; 0.9f and 1.0f of the loop as volatile reads of
// their pool objects behind uvSet (then every other use of the two values must read the same objects); `gh->pos * one` in px
// turns the last XMM pair. No BLOCK_BORDER: one behind the v[0].x store helped (84) until the constants were right.
// Older notes (m3b 128: 0.9f from g_k3A69C0 no change; other copies of r 148-228. The game keeps r in EBX and reloads it from its slot on the back edge, and stores a corner's x before the uv copy. m2b lead, not kept because it stays above 0 (91, ~58 forms): `int scale = flicker << 6;` after flicker; `(int)(r * scale)`, and for g and b `(int)(*(MATCH_VOLATILE unsigned int *)&g * scale)` (that gives the game's channel copies); uvSet read after cb; sx / sy as `CVec2 s(gh->size * halfW * 0.5f, gh->size * halfH * 0.5f)`; left and top named before the corners call. Volatile on r too: every instruction of the products is the game's but the reload of r (111). Left: the game copies r out of EBX, reads halfH before halfW and stores the first corner's x in front of the uv copy (a volatile store there 170-242). i2b 131 -> 128: the ghost's half width before its y (64 climber builds over order and operands). h14b 141 -> 131: the ghost quad's top edge named before the corners call. Older: h13b 189 -> 141: the ghost loop's flicker is kept unshifted and shifted at each
// product (`r * (flicker << 6)`), the screen centre and the corners written in place, uvSet read before the blue channel.
// Left: the game multiplies a copy of each channel by the flicker, ours a copy of the flicker by the channel (26 forms of
// the product, helpers and channel types: all 141 or worse). h1f 389 -> 356: BlurSlotSet as a COMDAT gives the `xor ecx,ecx` reloads; w19b 630 -> 447 (433 of the game's 441 instructions): the ghost colours are `signed char` (a float -> int cast whose only use is `& 0xff` narrows to the x87 + _ftol2 unsigned-char conversion; the game has cvttss2si + `and ecx,0xff`; `short` also gives cvttss2si and a plain `and` but scores 565 vs 546 here), the ghost uv table is an 8-int-word set copied word by word (the game's load/store pairs through one register, not a CVec2 pair copy), `CVec4 col(g_flareSunB.v)` is one movaps (the CVec4 copy-ctor is four integer moves: -76), the z-enable is `zEnable = TRUE; if (g_flareNoZ) zEnable = FALSE;` (the ternary / if-else form becomes setcc, the game branches: -23); left: r/g/b live in ESI/EDI/EBX where the game has EBX/ESI/EDI (the whole ghost loop is rotated: gh in ESI, scale EDI), the head's rect-corner schedule (right = cx + halfW in place), `xor ecx,ecx` before each BlurSlotSet (the game treats the callee as clobber-all), deferred `add esp` after the shader calls; older: structure follows the game: clamps (cmovg, MinF), colour pack, ghost loop, inlined d3d palette release; schedule differs from the first load: the game loads the four screen/projection globals in a different interleaving and keeps rect corners in [esp+0x14..0x20] with frame 0x54 vs ours 0x64; the ghost/UV tables 0x386A70/0x3FB9E0 are assumed layouts; tried: ternary clamps, MinF for the visible fraction, hoisting the four rect floats before the range test)

// h9b (356 -> 189): everything outside the ghost loop has the game's instructions now. The screen centre is a CVec2, the
// uv helper assigns the CVec2 temporary directly (a named CVec2 copied through a struct cast inside the helper stopped VC
// from merging the `add esp` of the three draw calls; the same text as a macro did not), SetRenderState once per arm, the ghost colours are plain ints packed after the uv
// copy, the ghost's corners are locals. Left: the game multiplies copies of r / g / b by `scale` (kept in EDI), ours
// copies of `scale` (in ECX), and the registers that follow; operand order, int channels and a scale helper: 189-202.
// w49c: 447 -> 395: the ghost uv words are indexed `g_flareGhostUV[uvSet].w[..]` from an int `uvSet` read just before
// the k loop. A `const SFlareUVSet &uv` reference made ours hold the set pointer in ESI (+ `add esi, base`), pushing the
// gh pointer to EDI at +0x14; the game keeps gh in ESI at +4 and indexes the table by `eax + 0x3fb9e0`. Reading
// gh->uvSet first in the body moved the base to +0x14 again (404). Left: the game's cvttss2si + `and` for the ghost
// colours (ours `xor ebx,ebx; mov bl,cl` from `signed char`; `int` gives x87 544), the loop's colour/uv schedule,
// the head's rect-corner order (cx, halfW, cy, halfH source order: 463), zEnable branch arm order.
void FlushFlareC()
{
    if (g_flareBehind)
        return;
    CVec2 c(g_flareProj.x * g_flareScreen.x, g_flareProj.y * g_flareScreen.y);
    float halfW = g_flareSizeX * g_flareInvFov;
    float halfH = g_flareAspect * halfW;
    float left = c.x - halfW;
    float right = c.x + halfW;
    float top = c.y - halfH;
    float bottom = c.y + halfH;
    if ((-6.5f) >= c.x || (-6.5f) >= c.y || c.x >= (float)g_flareWidth + 6.5f || c.y >= (float)g_flareHeight + 6.5f)
        return;
    int x0 = (int)(c.x - 7.0f);
    int x1 = (int)(c.x + 7.0f);
    int y0 = (int)(c.y - 7.0f);
    int y1 = (int)(c.y + 7.0f);
    if (x0 < 0) x0 = 0;
    if (x1 > g_flareWidth) x1 = g_flareWidth;
    if (y0 < 0) y0 = 0;
    if (y1 > g_flareHeight) y1 = g_flareHeight;
    float vis = (float)((y1 - y0) * (x1 - x0)) * 0.0051020407f;
    vis = MinF(vis, g_k3B168C[0]);
    C2DTexture *tex = (C2DTexture *)g_flareArg;
    if (tex) {
        g_2dBoundTexture = tex;
        D3DDevice_SetPalette(0, tex->palette);
    } else {
        g_2dBoundTexture = 0;
        D3DDevice_SetPalette(0, 0);
    }
    g_flareSunVerts[0].x = left;
    FlareCorners(g_flareSunVerts, left, top, right, bottom, g_k3A69C0, g_k3B168C[0]);
    FlareUV(g_flareSunVerts[0], 0.0f, 0.0f);
    FlareUV(g_flareSunVerts[1], g_k3B168C[0], 0.0f);
    FlareUV(g_flareSunVerts[2], g_k3B168C[0], 0.5f);
    FlareUV(g_flareSunVerts[3], 0.0f, 0.5f);
    CVec4 col(g_flareSunB.v);
    g_flareFade = vis * g_flareFade;
    col *= g_flareFade;
    unsigned int r = (unsigned int)col.x;
    unsigned int g = (unsigned int)col.y;
    unsigned int b = (unsigned int)col.z;
    int a = (int)(unsigned int)(g_flareFade * 255.0f);
    unsigned int colour = ((a << 8 | (r & 0xff)) << 8 | (g & 0xff)) << 8 | (b & 0xff);
    g_flareSunVerts[3].colour = g_flareSunVerts[2].colour = g_flareSunVerts[1].colour = g_flareSunVerts[0].colour = colour;
    if (g_flareNoZ)
        RwXbSetRenderStateOOL(0x8f, D3DZB_FALSE);
    else
        RwXbSetRenderStateOOL(0x8f, D3DZB_TRUE);
    RwXbSetRenderStateOOL(0x3b, 1);
    RwXbSetRenderStateOOL(0x3c, 0);
    RwXbSetRenderStateOOL(0x3e, 1);
    RwXbSetRenderStateOOL(0x3f, 1);
    RwXbSetRenderStateOOL(0x93, 0);
    BlurSlotSet(0, 0xc, 5);
    BlurSlotSet(0, 0xe, 2);
    BlurSlotSet(0, 0xf, 0);
    BlurSlotSet(0, 0x10, 2);
    BlurSlotSet(0, 0x12, 0);
    RwXbSetVertexShader(0x144);
    RwXbSetPixelShader(0);
    RwXbDrawWithState(8, 4, (int)g_flareSunVerts, 0x30);
    static bool g_flareGhosts = true;   // 0x0041A4A4 (q34x: in the game's block of function statics; nothing writes it)
    if (g_flareGhosts) {
        float seed = g_worldTime * g_worldTime * 0.93456787f;
        seed = seed - (float)(int)seed;
        BlurSlotSet(0, 0xe, 2);
        BlurSlotSet(0, 0xf, 0);
        for (int i = 0; i < 12; i++) {
            const SFlareGhost *gh = &g_flareGhostTab[i];
            seed = (seed - 0.93456787f) * (seed - 0.93456787f);
            int bits = *(int *)&seed;
            int flicker = 0x3fc - (((bits >> 8 ^ bits) >> 8 ^ bits) & 0xff);
            int scale = flicker << 6;
            float one = 1.0f;               // matching: no instruction, orders the product's operands
            float px = (c.x - (float)(g_flareWidth / 2)) * (gh->pos * one) + (float)(g_flareWidth / 2);
            float py = (c.y - (float)(g_flareHeight / 2)) * gh->pos + (float)(g_flareHeight / 2);
            CVec2 s(gh->size * halfW * 0.5f, gh->size * halfH * 0.5f);
            // matching: equal arms on r, volatile reads of g and b (see above)
            int cr = (int)((float)((int)((r ? r : r) * scale) / 0xff00) * gh->r);
            int cg = (int)((float)((int)(*(MATCH_VOLATILE unsigned int *)&g * scale) / 0xff00) * gh->g);
            int cb = (int)((float)((int)(*(MATCH_VOLATILE unsigned int *)&b * scale) / 0xff00) * gh->b);
            float left = px - s.x;
            g_flareSunVerts[0].x = left;
            float top = py - s.y;
            int uvSet = gh->uvSet;
            float z = *(MATCH_VOLATILE const float *)&g_k3A69C0;        // 0.9f
            float w = *(MATCH_VOLATILE const float *)&g_k3B168C[0];     // 1.0f
            FlareCorners(g_flareSunVerts, left, top, px + s.x, py + s.y, z, w);
            for (int k = 0; k < 4; k++)
                *(CVec2 *)&g_flareSunVerts[k].u = g_flareGhostUV[uvSet].uv[k];
            unsigned int ghost = g_flareAlpha << 24 | (cr & 0xff) << 16 | (cg & 0xff) << 8 | (cb & 0xff);
            g_flareSunVerts[3].colour = g_flareSunVerts[2].colour = g_flareSunVerts[1].colour = g_flareSunVerts[0].colour = ghost;
            RwXbDrawWithState(8, 4, (int)g_flareSunVerts, 0x30);
        }
    }
    BlurSlotSet(0, 0xc, 1);
    BlurSlotSet(1, 0xc, 1);
    BlurSlotSet(1, 0x10, 1);
    RwXbSetRenderStateOOL(0x8f, 1);
    RwXbSetRenderStateOOL(0x93, 0x900);
    RwXbSetRenderStateOOL(0x3e, 0x302);
    RwXbSetRenderStateOOL(0x3f, 0x303);
    g_2dBoundTexture = 0;
    g_rwXbStageTexture1 = 0;
    char *dev = (char *)D3D__pDevice;       // 0x0035FB48 (b4x: the library's own name, one object)
    unsigned int *res = *(unsigned int **)(dev + 0xf98);
    if (res) {
        res[2] = *(unsigned int *)(dev + 0x2c);
        unsigned int *r2 = *(unsigned int **)(dev + 0xf98);
        if (((*r2 -= 0x80000) & 0x78ffff) == 0)
            D3D::DestroyResource((D3DResource *)r2);
    }
    *(unsigned int *)(dev + 0xf98) = 0;
}

#define QUEUE_RS(id)     if (!g_rsQueuedTab[id]) { g_rsList[g_rsCount] = (id); g_rsQueuedTab[id] = 1; g_rsCount++; }

void FlushFlareB();                     // 0x00033F20 (include/world/envlight.h)

// FUNCTION: 0x00033f20
// Draws the sun flare quad with the sun texture: additive-style render states, then restores blend states.
void FlushFlareB()
{
    g_2dBoundTexture = (C2DTexture *)g_flareSunTex;
    g_flareQuad[0].colour = -1;
    g_flareQuad[1].colour = -1;
    g_flareQuad[2].colour = -1;
    g_flareQuad[3].colour = -1;
    QUEUE_RS(0x8f);
    g_rsValueTab[0x8f] = 1;
    QUEUE_RS(0x3b);
    g_rsValueTab[0x3b] = 1;
    QUEUE_RS(0x3c);
    g_rsValueTab[0x3c] = 0;
    QUEUE_RS(0x3e);
    g_rsValueTab[0x3e] = 1;
    QUEUE_RS(0x3f);
    g_rsValueTab[0x3f] = 1;
    RwXbSetVertexShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x450));
    RwXbSetPixelShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x454));
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(8, 4, (int)g_flareQuad, 0x18);
    QUEUE_RS(0x4a);
    g_rsValueTab[0x4a] = 0x8006;
    QUEUE_RS(0x3e);
    g_rsValueTab[0x3e] = 0x302;
    QUEUE_RS(0x3f);
    g_rsValueTab[0x3f] = 0x303;
}
static bool s_trailSparksOn;            // 0x0045D192
static int  s_trailView;                // 0x0045D198
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0 (g_game+0x2E210)
#define g_fe_4D537C IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C
#define g_4D53BC IN_OBJECT(g_game, 0x2e21c, char *)  // 0x004D53BC (g_game+0x2E21C)
#define g_flowFlagsC20 IN_OBJECT(g_game, 0x295a0, unsigned char (*)[])  // 0x004D0740 (g_game+0x295A0 = g_playerFlows[n]+0xC20): per view 0xC50 bytes
extern const CVec4 g_549280;            // 0x00549280 (just before g_trailCamHist; dotted with the camera's third row)
void Mvp_TrailHistory_38200(int view, bool sparksOn)
{
    CONV_STACK(sparksOn);
    const CVec4 *cam = (const CVec4 *)((char *)&g_graphicsManager + 0x500);
    float dt = g_raceFrameTime;
    __m128 c2 = cam[2].v;
    float now = g_worldTime;
    __m128 c0 = cam[0].v;
    __m128 c1 = cam[1].v;
    __m128 c3 = cam[3].v;
    char reset = (char)g_flowFlagsC20[view * 0xC50 + 0x26];
    float facing = g_549280.Dot(cam[2]);
    (void)facing;
    s_trailSparksOn = sparksOn;
    s_trailView = view;
    if (g_fe_4D537C != -1) {
        if (*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 1) {
            for (int i = 0; i < 18; i++) {
                CVec4 *r = g_trailCamHist[view][i].row;
                r[0].v = c0;
                r[1].v = c1;
                r[2].v = c2;
                r[3].v = c3;
                g_trailCamHist[view][i].time = now;
                now = now - dt;
            }
        }
    } else if (reset) {
        for (int i = 0; i < 18; i++) {
            STrailCamHist *e = &g_trailCamHist[view][i];
            e->row[0].v = c0;
            e->row[1].v = c1;
            e->row[2].v = c2;
            e->row[3].v = c3;
            e->time = now;
        }
    } else {
        if (now - g_trailCamHist[view][1].time >= 0.010416667f) {
            for (int i = 17; i > 0; i--) {
                STrailCamHist *d = &g_trailCamHist[view][i];
                const STrailCamHist *s = &g_trailCamHist[view][i - 1];
                d->row[0].v = s->row[0].v;
                d->row[1].v = s->row[1].v;
                d->row[2].v = s->row[2].v;
                d->row[3].v = s->row[3].v;
                d->time = s->time;
            }
        }
        g_trailCamHist[view][0].row[0].v = c0;
        g_trailCamHist[view][0].row[1].v = c1;
        g_trailCamHist[view][0].row[2].v = c2;
        g_trailCamHist[view][0].row[3].v = c3;
        g_trailCamHist[view][0].time = now;
        if (!g_4D53BC || !g_paused) {
            float half = dt * 0.5f;
            for (int i = 1; i < 18; i++)
                g_trailCamHist[view][i].time -= half;
        }
    }
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    RwXbSetStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    RwXbSetStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_ENABLE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    D3DMATRIX identity;
    identity.m[0][1] = identity.m[0][2] = identity.m[0][3] =
    identity.m[1][0] = identity.m[1][2] = identity.m[1][3] =
    identity.m[2][0] = identity.m[2][1] = identity.m[2][3] =
    identity.m[3][0] = identity.m[3][1] = identity.m[3][2] = 0.0f;
    identity.m[0][0] = identity.m[1][1] = identity.m[2][2] = identity.m[3][3] = 1.0f;
    D3DDevice_SetTransform(D3DTS_WORLD, &identity);
    D3DDevice_SetTransform(D3DTS_VIEW, &identity);
    D3DDevice_SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    D3DDevice_SetPixelShader(0);
}

// A trail point at `age`: pos + vel*age + g*age^2 (w carries the bounce height), y no lower than w.
// CVec4 / scalar: divps by a splat (0x36BBD..0x36BD1; core/vec4.h has no operator/).
static __forceinline CVec4 TrailVec4Div(const CVec4 &a, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(a.v, _mm_load1_ps(&t));
    return r;
}

// Packed SSE in the game (0x36D5B..0x36DB6): g*age*age first, then pos + vel*age + that; y = MaxF(y, w).
// q is the caller's scratch vector: one for every call in both pools (f26a: the game's frame has one slot for
// it, a local here gets one per pool expansion: frame 0x224 -> the game's 0x204).
static __forceinline void TrailPointAt(const CTrailPoint &p, float age, const CVec4 &g, CVec4 &out, CVec4 &q)
{
    q = Vec4Add(Vec4Add(p.pos, p.vel * age), g * age * age);
    float y = MaxF(q.y, q.w);           // the max comes before the x store (0x36DE1..0x36E2F)
    out.x = q.x;
    out.y = y;
    out.z = q.z;
}

// 1/|n.xyz| * n: the squared length's sqrt goes through a CVec4 local (0x36FFD..0x37013).
static __forceinline CVec4 TrailNormalised(const CVec4 &n)
{
    __m128 sq = _mm_mul_ps(n.v, n.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    CVec4 t;
    t.v = _mm_add_ss(len, zwxy);
    t.v = _mm_sqrt_ss(t.v);
    __m128 inv = _mm_div_ss(NormaliseOne(), t.v);       // q27x
    CVec4 r;
    r.v = _mm_mul_ps(n.v, _mm_shuffle_ps(inv, inv, 0));
    return r;
}

// One ring's live points for history interval k (cameras h[k], h[k+1]) as quads: the side vector is
// p0 x (p1 - p0), normalised and scaled by the def's width (+0x58); uv (ua,1) (ua,0) (ub,0) (ub,1).
// The cameras are re-indexed from s_trailView per point (0x36F2B..0x36F3E); the group count is re-read
// per group (0x3756F cdq/sar).
template <bool big>
static __forceinline void DrawTrailRing(const CTrailRing &ring, float life, int k, float ta, float tb,
                          const CVec4 &g, float minAge, const CTrail *trail, D3DCOLOR col, float ua, float ub,
                          CVec4 &c, CVec4 &p0, CVec4 &p1, CVec4 &n, CVec4 &v0, CVec4 &v1, CVec4 &v2,
                          CVec4 &v3, CVec2 &uv0, CVec2 &uv1, CVec2 &uv2, CVec2 &uv3, CVec4 &q,
                          int &gi, int &j, const CTrailGroup *&grp)
{
    for (gi = 0; gi < ring.count / 4; gi++) {
        grp = &ring.groups[gi];
        for (j = 0; j < 4; j++) {
            float age = ta - grp->time[j];
            if (age >= life || minAge >= age)
                continue;
            TrailPointAt(grp->points[j], age, g, p0, q);
            TrailPointAt(grp->points[j], tb - grp->time[j], g, p1, q);
            p0 = TransformPoint((const CMatrix &)g_trailCamHist[s_trailView][k], p0);
            p1 = TransformPoint((const CMatrix &)g_trailCamHist[s_trailView][k + 1], p1);
            // width re-read from the def per point (0x370BB..0x370C1); constructed in place (esc615)
            n.CVec4::CVec4(TrailNormalised(Vec4Cross(p0, Vec4Sub(p1, p0))) *
                           *(const float *)((const char *)trail->def + 0x58));
            v0.CVec4::CVec4(Vec4Add(p0, n));
            v1.CVec4::CVec4(Vec4Sub(p0, n));
            v2.CVec4::CVec4(Vec4Sub(p1, n));
            v3.CVec4::CVec4(Vec4Add(p1, n));
            // uvs built through CVec2 temporaries (float store, dword copy: 0x37148..0x371F0)
            uv0 = CVec2(ua, 1.0f);
            uv1 = CVec2(ua, 0.0f);
            uv2 = CVec2(ub, 0.0f);
            uv3 = CVec2(ub, 1.0f);
            // The big pool divides the colour local by 128 again per point (0x37C8D, [esp+0x20], never read
            // for output: a dead computation the game keeps because `c` is address-taken). A template flag
            // (esc492): as a plain bool parameter the history search above stops being unrolled x8 (1320).
            if (big)
                c = TrailVec4Div(c, 128.0f);
            // esc493: register 0 (D3DVSDE_POSITION), not D3DVSDE_VERTEX: the game's push header is 0x101A00
            // (NV097_SET_VERTEX_DATA4F_M slot 0, 0x372B6); d3d8ltcg writes 0x101518 (SET_VERTEX4F) for VERTEX.
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv0.x, uv0.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,v0.x, v0.y, v0.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv1.x, uv1.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,v1.x, v1.y, v1.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv2.x, uv2.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,v2.x, v2.y, v2.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv3.x, uv3.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,v3.x, v3.y, v3.z, 1.0f);
        }
    }
}

// ARGB from four FloatToInt conversions (alpha first, 0x36C8D / 0x3771D), each lane masked to a byte.
static __forceinline D3DCOLOR TrailPackColour(float a, const CVec4 &c)
{
    int ia = FloatToInt(a);
    int ir = FloatToInt(c.x);
    int ig = FloatToInt(c.y);
    int ib = FloatToInt(c.z);
    return ((ia & 0xFF) << 24) | ((ir & 0xFF) << 16) | ((ig & 0xFF) << 8) | (ib & 0xFF);
}

// The colour clamp to 255 per lane (0x36C16..0x36C4D). The 255 vector is a local of this inlined helper, not of
// DrawLightTrails: as a caller local it sat mid-frame (every float temp 0x10 low, 401); as an inline expansion's
// local it ranks at the top of the frame below g like the game's (262, w59c).
static __forceinline void TrailClamp255(CVec4 &v)
{
    CVec4 k255;
    k255.x = 255.0f;    // stored x first (0x36C16..0x36C31)
    k255.y = 255.0f;
    k255.z = 255.0f;
    k255.w = 255.0f;
    v = Vec4Min(v, k255);
}

// FUNCTION: 0x000367c0 DrawLightTrails (MATCH, m4b 12 -> 0: one interval counter k for both pools. Older: 12; m2b unchanged, 32 forms of aggregate counts (rule 45), helper temporaries and loop indices; i5b 18 -> 12: pool 2's colour through a pointer stepped at the end of the loop body (`src++` in the for header 18, both pointers 35-43). Left: gi and the packed colour swap slots (0x70 / 0x7C); names, declaration order, reference or value parameter, loop forms do not move them. h18b 262 -> 18: gi, j, grp, life and the packed colour declared once in the caller and passed by reference, as esc617 did for the vectors: the two inline copies then share their slots as in the game (each alone gives 239-270). Left: gi and the shifted colour temp swap slots (0x64 / 0x70), and pool 2's two strides (colour +0x10, ring +0x14) step in the other order at +0x1881; 28 forms of declarations, loops and copies hold 18. Older: h9b: 262 holds, 118 climber builds over how the ring reaches the loops (reference, pointer, indexed at each use, its two fields) and how c is written. score 262 (w59c, was 401: the 255 vector is the local of an inlined helper TrailClamp255, which puts it at the top of the frame below g as the game's; left 262: the game's ring pointer (12 refs, a real local) sits below c (9), ours above c (a compiler spill); tried, no better: a walking `rp++` ring pointer in both pools / pool 1 / pool 2 (296 / 283 / 275), c block-scoped per pool (581), a separate c2 for pool 2 (442), DrawTrailRing taking the ring by pointer (262, same); w52c, was 442: the interval's ta/tb/ua/ub are function-level floats assigned in both pools' k loops, so the two pools share one set of four slots like the game (the game's slots 0xbc/0xb8/0x104/0xcc are stored in pool 1 and re-read in pool 2); left: the frame still differs by the slot ORDER: the game's k255 (CVec4, 5 refs) sits at the very top of the frame directly below g, ours in the middle (0x74..0x80), which pushes every float temp 0x10 down; k255 at function level (before or after g, before `def`) or in the k loop: 577 / 401, no change of the slot; a `const CTrailRing *` local assigned per ring is optimised away (401); declaring c / ta.. in another order: no change; slot map game->ours: c is at the game's raw +0x20 (ours +0x10), the ring pointer at +0x1c (ours +0x2c, above c); f26a, was 459: TrailPointAt's sum vector `q` is one function-level scratch passed by reference like esc617's quad locals: the frame is now the game's 0x204 (was 0x224); the same for TrailNormalised's sqrt local is neutral (it already shared); left: 334 stack-slot rows, the slot ORDER (game slot 0x1c = the ring pointer is ours 0x2c/0x60, the game's 0x50/0x60/0x98..0xdc each hold values ours keeps in 2-4 different slots), 47 jump/operand rows that follow them); w29a 459, no change; 1369 insns vs 1370, frame 0x224 vs 0x204: the game keeps the ring pointer in a real local slot [esp+0x1c] just below `g` (12 refs), ours spills it above all locals ([esp+0x2c]); a `const CTrailRing *` local, a function-level pointer assigned per ring, a CVec4-returning TrailSplat255() temporary for the 255 clamp (528, frame 0x234): no better; the game's k255 sits at the very top of its frame, ours mid-frame; stmtsweep: none better; esc617 551 -> 459: DrawTrailRing's quad locals p0..v3/uv0..uv3 declared once here and passed by reference (frame 0x234 -> 0x224, game 0x204); a struct of them 1101; left: the rest of each expansion's temporaries (TransformPoint results, TrailNormalised/TrailPointAt locals) still get a slot per pool, the game's one; esc493: SetVertexData4f(D3DVSDE_POSITION), the game's 0x101A00 header; esc492 559; esc488 776, from 2900): only stack slots and loop-head padding are left, frame 0x234 vs the game's 0x204: the game gives both pools' DrawTrailRing copies the same slots, ours lays them out separately; esc492: ring.life copied to a local before the colour (776 -> 640), k255 stored x first, MaxF before the x store (603), the big pool's dead per-point colour /128 as a template flag (559; a bool param 1320, a pointer param 1496: the history search stops unrolling))
// trail on the stack (ret 4). Normal pool: one quad list over every history interval younger than the
// def's max age (+0x5C), rings still live, colour = colour*colour.w/128 (max 255, alpha 255). Big pool
// (only while sparksOn, the crash state): one quad list per interval, colour bytes as stored, no live test.
void __stdcall DrawLightTrails(CTrail *trail)
{
    const CTrailDef *def = trail->def;
    CVec4 g;
    g.x = 0.0f;
    g.y = def->gravity * 0.5f;
    g.z = 0.0f;
    g.w = g.y;
    float now = g_worldTime;
    float minAge = g_frameTime * 2.0f;
    g_rwXbStageTexture[0] = *(void **)((char *)trail + 0xEC);
    RwXbFlushRenderStates();
    const CTrailDef *d2 = trail->def;
    int n = 0;
    while (n < 17) {
        if (g_trailCamHist[s_trailView][0].time - g_trailCamHist[s_trailView][n].time >=
                *(const float *)((const char *)d2 + 0x5C) ||
            g_trailCamHist[s_trailView][n].time == g_trailCamHist[s_trailView][n + 1].time)
            break;
        n++;
    }
    float maxAge = *(const float *)((const char *)d2 + 0x5C);
    float t0 = g_trailCamHist[s_trailView][0].time;
    float invMax = 1.0f / maxAge;
    // esc617: the per-point quad locals of both pools' DrawTrailRing expansions, declared once here: the game
    // gives both ring loops the same frame slots, and VC7.1 never shares slots between two inline expansions'
    // aggregate locals (a struct of them instead: 1101; per-expansion locals: 551).
    CVec4 p0, p1, nrm, v0, v1, v2, v3, q;
    CVec2 uv0, uv1, uv2, uv3;
    CVec4 c;                            // one colour slot for both pools ([esp+0x20])
    float ta, tb, ua, ub;               // one interval's times / u range for both pools (the game shares the slots)
    // h18b: the same for the scalars: group / point indices, group pointer, ring life and packed colour (262 -> 18)
    // matching (m4b): one interval counter for both pools; a `k` in each for header swaps the slots of gi and col
    int gi, j, k;
    const CTrailGroup *grp;
    float life;
    D3DCOLOR col;
    D3DDevice_Begin(D3DPT_QUADLIST);
    for (k = 0; k < n; k++) {
        ta = g_trailCamHist[s_trailView][k].time;
        tb = g_trailCamHist[s_trailView][k + 1].time;
        ua = (t0 - ta) * invMax;
        ub = (t0 - tb) * invMax;
        for (int r = 0; r < 4; r++) {
            const CTrailRing &ring = trail->pools[0].ring[r];
            if (now - ring.lastTime >= ring.life)
                continue;
            life = ring.life;           // copied before the colour (0x36BAF..0x36BB4, [esp+0xd4])
            // colour / 128 scaled by its own alpha (w * 128 after the divide), clamped to 255 per lane
            // (0x36BD1 divps, 0x36BFB mulps, 0x36C4D minps); alpha 255.
            c = TrailVec4Div(trail->colour[r], 128.0f);
            c = c * (c.w * 128.0f);
            TrailClamp255(c);
            col = TrailPackColour(255.0f, c);
            DrawTrailRing<false>(ring, life, k, ta, tb, g, minAge, trail, col, ua, ub, c,
                                 p0, p1, nrm, v0, v1, v2, v3, uv0, uv1, uv2, uv3, q, gi, j, grp);
        }
    }
    D3DDevice_End();
    if (!s_trailSparksOn)
        return;
    for (k = 0; k < n; k++) {
        D3DDevice_Begin(D3DPT_QUADLIST);
        ta = g_trailCamHist[s_trailView][k].time;
        tb = g_trailCamHist[s_trailView][k + 1].time;
        ua = (t0 - ta) * invMax;
        ub = (t0 - tb) * invMax;
        const CVec4 *colour = trail->colour;    // i5b: steps before the ring at the loop's end, as in the game (+0x1881)
        for (int r = 0; r < 4; r++) {
            const CTrailRing &ring = trail->pools[1].ring[r];
            life = ring.life;
            c = *colour;
            col = TrailPackColour(c.w, c);
            DrawTrailRing<true>(ring, life, k, ta, tb, g, minAge, trail, col, ua, ub, c,
                                p0, p1, nrm, v0, v1, v2, v3, uv0, uv1, uv2, uv3, q, gi, j, grp);
            colour++;
        }
        D3DDevice_End();
    }
}
void BeginSparks();                     // 0x00044470 (render_020.cpp)
void EndSparks();                       // 0x00044A20 (render_020.cpp)
void BeginShapeParticles();             // 0x00043020 (render_018.cpp)
void EndShapeParticles();               // 0x00043280 (render_018.cpp)
void ResetEffectStates();               // 0x000389E0 (render_008.cpp)
// FUNCTION: 0x00038200 ?Mvp_TrailHistory_38200@@
// view=ECX, sparksOn on the stack (ret 4). Updates the camera history, then the trail pass's states:
// texture * diffuse with alpha kill, clamped uv, additive, z test without z write, identity world/view,
// FVF xyz|diffuse|tex1, no pixel shader.
void __fastcall Mvp_TrailHistory_38200(int view, int, bool sparksOn);

#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)
struct CCarEntity;
#define g_playerCar IN_OBJECT(g_world, 0x12dc10, CCarEntity **)  // 0x0073C610 (the first racer's car; stride 0x27E0)
extern const float g_k3A69C4;  // 0x003A69C4

// When the view's player car last started the screen flash (0 = no flash).
static __forceinline float PlayerFlashTime(int view)
{
    return *(const float *)(*(char **)((char *)&g_playerCar + view * 0x27E0) + 0x3A74);
}

// FUNCTION: 0x0017f7e0 CoronaFxDraw (MATCH, h18b 10 -> 0, source unchanged: the harness now links the real render_007.cpp (render_006.streak.cpp); its Update stand-in kept the `dir` pointer. Older: h13b 16 -> 10: the flash time is read twice, no local. Left: 10 slot rows,
// the negation's temp and `dir` swapped (~80 forms of names, scopes and setters: none under 10). h2f:102 climber builds over statement order and operand forms, none under 16. esc582: 16: the negated environment colour's temp and `dir` swap
// homes (game temp 0x40, dir 0x50 shared with the quads' col) plus 5 scratch picks; `CVec4 dir = -..` / temp argument
// / `const CVec4 &env` 85, env copy + dir init 16, one function-level vector for dir and both cols 29, function-level
// col 25, permuter 600 s; f4c: 20 more forms, all 16 or 85 with the same two facts: (a) operator-'s result r and
// the copy passed to Update swap slots (game r 0x40, copy 0x50) whether the copy is a named dir, an initialised
// dir, a const dir, a bound reference, the argument temporary, or sits in its own block / at function level (the
// env copy is needed: without it 85); (b) the player's car pointer reuses EAX in the game (`mov eax,[eax+car]`),
// ours takes ECX and the two `lea` for &col rotate with it: a car local, pointer-to-pointer, array index and a
// shared racer-offset local all give the same code; draft; the streak draws 0x34130 are not drafted; esc75: promoted out of B3_MVP: compiled and called from the driver it costs no match in this TU)
// fx on the stack, view on the stack, ret 8. Not drafted yet (left out, not trapped):
//   0x34130 (draws one CStreakList: the car light streaks, edi = streak, list on the stack).
// 0x38200 and 0x367C0 x6 (fx+0x39DD0, stride 0xF0) are the drafts above (mvp_loop57).
void __stdcall CoronaFxDraw(CB3EffectsManager *fx, int view)
{
    char *f = (char *)fx;
    if (!g_graphicsManager.m_coronaPassOn)
        return;
    bool sparksOn = (&g_hudHidden)[view * 0x27E0];
    bool flag10 = true;
    if (!(*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 0x10))
        flag10 = false;
    if (sparksOn) {
        BeginSparks();
        for (int i = 0; i < 4; i++)
            DrawSparks((CSparkPool *)(f + 0x1890 + i * 0xE150));
        EndSparks();
    }
    BeginTrails(sparksOn, flag10);
    for (int i = 0; i < 0x18; i++) {
        CStreak *s = (CStreak *)(f + 0x90 + i * 0x100);
        CVec4 dir;
        {
            CVec4 env = g_environment.m_entries[g_environment.m_130].m_sunDir;
            dir = -env;
        }
        s->Update(*(const CVec4 *)(f + 0x64530), dir);
        if (((char *)s->Style())[0x5D] || !g_trailsPassA) {
            float now = g_worldTime;
            if (now - s->lists[0].lastTime < s->lists[0].interval)
                s->DrawList(&s->lists[0]);
            if (g_trailsPassB && now - s->lists[1].lastTime < s->lists[1].interval)
                s->DrawList(&s->lists[1]);
        }
    }
    EndTrails();
    BeginShapeParticles();
    for (int i = 0; i < 3; i++)
        DrawGlowPool((CGlowPool *)(f + 0xC + i * 0xC), *(C2DTexture **)(f + 0x64560 + i * 4));
    EndShapeParticles();
    Mvp_TrailHistory_38200(view, sparksOn);
    for (int i = 0; i < 6; i++)
        DrawLightTrails((CTrail *)(f + 0x39DD0 + i * 0xF0));
    ResetEffectStates();
    if (sparksOn && !(*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 0x2000)) {
        // h13b: read twice, as the game's schedule needs (a local `t0` costs 6 rows)
        if (PlayerFlashTime(view) > 0.0f) {
            float d = g_worldTime - PlayerFlashTime(view) - 0.025f;
            if (!(0.0f > d) && !(d >= 0.12f)) {
                float a = (0.12f - d) * 8.333334f;
                CVec4 col;
                col.x = 2.0f;
                col.y = 1.6f;
                col.z = 1.0f;
                col.w = a * a;
                g_graphicsManager.DrawScreenQuad(&col, 1);
            }
        }
    }
    if (g_752D81) {
        CVec4 col;
        col.x = 0.0f;
        col.y = 0.0f;
        col.z = 1.0f;
        col.w = 0.1f;
        g_graphicsManager.DrawScreenQuad(&col, 1);
    }
    ((CScreenFade *)fx)->Update();
}

// 0x19A580 (the cars' blob shadows, mvp_loop45 draft) is now DrawBlobShadows in score/score_007.cpp.

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_flareArg;                                          // 0x0045d138
void *g_flareTex2;                                       // 0x0045d164
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const SFlareGhost g_flareGhostTab[12] = {         // 0x00386A70
    { 1.48f, 0.12f, 0.25f, 0.2f, 0.25f, 2 }, { 1.4f, 0.09f, 0.18f, 0.27f, 0.38f, 2 }, { 0.5f, 0.2f, 0.18f, 0.15f, 0.13f, 0 },
    { 0.3f, 0.12f, 0.22f, 0.21f, 0.19f, 2 }, { 0.11f, 0.16f, 0.18f, 0.15f, 0.13f, 0 }, { 0.05f, 0.25f, 0.18f, 0.15f, 0.13f, 1 },
    { -0.16f, 0.12f, 0.18f, 0.15f, 0.13f, 0 }, { -0.3f, 0.1f, 0.18f, 0.15f, 0.13f, 2 }, { -0.4f, 0.2f, 0.18f, 0.15f, 0.13f, 0 },
    { -0.55f, 0.12f, 0.15f, 0.18f, 0.19f, 2 }, { -0.7f, 0.4f, 0.09f, 0.15f, 0.19f, 1 }, { -1.0f, 0.8f, 0.16f, 0.1f, 0.07f, 0 },
};
// (q33x: from core/gamedata.cpp; vectors with their constructor, not const: they lie among the constant vectors of .data)
SFlareUVSet g_flareGhostUV[8] = {                        // 0x003FB9E0
    { CVec2(0.0f, 0.5f), CVec2(0.5f, 0.5f), CVec2(0.5f, 0.75f), CVec2(0.0f, 0.75f) },
    { CVec2(0.5f, 0.5f), CVec2(1.0f, 0.5f), CVec2(1.0f, 0.75f), CVec2(0.5f, 0.75f) },
    { CVec2(0.0f, 0.75f), CVec2(0.5f, 0.75f), CVec2(0.5f, 1.0f), CVec2(0.0f, 1.0f) },
    { CVec2(0.5f, 0.75f), CVec2(1.0f, 0.75f), CVec2(1.0f, 1.0f), CVec2(0.5f, 1.0f) },
    { CVec2(1.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(0.0f, 1.0f), CVec2(0.0f, 0.0f) },
    { CVec2(0.0f, 0.0f), CVec2(1.0f, 0.0f), CVec2(1.0f, 0.0f), CVec2(0.0f, 0.0f) },
    { CVec2(0.0f, 1.0f), CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(1.0f, 0.0f) },
    { CVec2(0.0f, 0.0f), CVec2(0.0f, 1.0f), CVec2(1.0f, 0.0f), CVec2(0.0f, 0.0f) },
};
CFlareVertex g_flareSunVerts[4];                         // 0x004D9320 (q33x: with the next two from core/zerodata.cpp)
const CVec4 g_549280;                                    // 0x00549280
STrailCamHist g_trailCamHist[2][18];                     // 0x005492B0
C2DTexture *g_flareTex;                                  // 0x0045D128
int g_flareWidth;                                        // 0x0045D12C
int g_flareHeight;                                       // 0x0045D130
float g_flareSizeY;                                      // 0x0045D134
bool g_flareBehind;                                      // 0x0045D168
float g_flareSizeX;                                      // 0x0045D16C
int g_flareAlpha;                                        // 0x0045D170
int g_flareQueryIdx;                                     // 0x0045D174
float g_flareAspect;                                     // 0x0045D178
float g_flareInvFov;                                     // 0x0045D17C
float g_flareFade;                                       // 0x0045D180
CTexture *g_flareSunTex;                                 // 0x0045D184
bool g_flareNoZ;                                         // 0x0045D188
int g_flareFrame;                                        // 0x0045D18C
// ==== end of data ====
