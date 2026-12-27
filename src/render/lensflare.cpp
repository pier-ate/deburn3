// The sun's lens flare, the light trails that particles leave behind (seen through the last camera positions), and the draw pass
// of all effects of a view (CoronaFxDraw).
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

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
#include "world/skytexture.h"           // krSkyDomeStart 0x004D920C, krSkyTop 0x004D93E4, krMirrorV0 0x004D93F4, krLowerSkyV1 0x004D93FC
const float krFlarePixelCentre = 0.53125f;                              // half a pixel and a 32nd

const float krLensDim = 50.0f / 255.0f * krUnitScale;                   // 0x004D93F8 0.196078 our reading of 0.196078; nothing reads it

// The styles of the car light trails (read by CStreak::Init, streaks.cpp). The compiler does not fold a product with
// krUnitScale, so everything behind the first one is filled at start-up (0x25EE20).
#include "render/trails.h"
CStreakDef g_streakDefs[24] = {                                         // 0x004182A0
#include "streakdefs.inc"
};

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (declared in hud/hudwidget.h)

struct CFlareUV { float u, v; };

extern const float g_k395BE0;  // 0x00395BE0
#include "core/rdataconst.h"            // g_k3B168C (1.0f, opaque pool read)

#include "world/environment.h"
#include "debug/entitymgr.h"                // SVehicleFlags::Func_1A9C40, the folded empty constructor

#include "physics/corona.h"
#include "render/trails.h"
#include "render/sparkpool.h"
#include "render/glowpool.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "core/ftoi.h"                      // FloatToInt (DrawLightTrails' colour packing)
#include "vehicle/collisionhull.h"          // Vec4Min (DrawLightTrails' 255 clamp)
#include "core/normaliseone.h"
#define g_aftermathTint IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81 (gamemodes/offlinemodes.h; a blue screen tint when set)

// ---- 0x38200 / 0x367C0: the particle trails (CTrail, fx+0x39DD0 x6; trail 0 takes the wall-scrape points
// of FxBurst182CB0 through CTrail::AddPoint 0x365D0) ----
// Per view a history of 18 camera matrices (g_graphicsManager+0x500) with the time each was taken; 0x38200
// shifts it every 1/96 s, 0x367C0 draws each trail point as a quad between its positions at two history
// times, each seen through that time's camera (motion-blurred streaks).
#include "render/trailcamhist.h"        // g_trailCamHist (0x17EE00 uses it too)


// FUNCTION: 0x00032930
// In-place inverse of an affine matrix (rows 0-2 by adjugate / determinant, row 3 = -(t * R^-1)).
// The elements must be read through GetX() .. GetZ(): only then the products are formed in the written order.
extern inline void MatrixInverse(CMatrix *m)     // must stay `extern inline`: FlushFlareA 0x33130 depends on it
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
// dst[i] = src[i].xyz * m (rotation rows only, no translation). The game's own code is assembly here too, as in its sibling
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
// Texture coordinates of the flare's rectangles and an empty state.
// The pairs must be plain CFlareUVs, not CVec2s: with CVec2 the caller, CB3World::Construct 0x1A9C50, changes. The two zero
// stores must come first.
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

extern int g_rsCount;                 // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// The 4 vertices drawn by FlushFlareB (0x4D9198, stride 0x18); g_flareCorners is a view of their u, v.
// The type is in render/flare.h; the vertices, g_flareVerts and g_flareSunVerts are defined in flarevertices.cpp.

// Written by SetupFlareA.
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

// Stores one value of the flare's screen projection. ONLY-MATCHING: stored directly, `*a` is loaded later in SetupFlareA.
static __forceinline void SetFlareValue(float &out, float value) { out = value; }
static __forceinline void SetFlareValue(int &out, int value) { out = value; }

// FUNCTION: 0x00032dc0 ?SetupFlareA@@YAXPBUCVec4@@0MM@Z
// Sets up the sun flare for FlushFlareA: projects the sun direction `p` into the view, fills the
// screen-size globals and builds the four corner positions (right/up from p, far-plane offsets). a: the sun's colour.
// p and a have the same type: do not exchange them, the sun turns blood red.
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
        r.z = 1.0f / r.z;           // must be stored in r.z, not in a new local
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

extern float g_flareFade;               // 0x0045D180 (fade, scaled by the visible fraction)
extern bool  g_flareNoZ;                // 0x0045D188
extern CTexture *g_rwXbStageTexture1;   // 0x0075DB74
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (environment.cpp)
class __single_inheritance Unk;
void __stdcall func_00011000(Unk *base, int stride, int count, void (Unk::*callback)());  // `vector constructor iterator'

// FUNCTION: 0x00033130
// The sun's occlusion test: draws the sun's screen rectangle (set up by SetupFlareA 0x32DC0) at the far
// depth inside a visibility test, textured with the sky texture at the sun's direction, and turns the
// visible-pixel count of an earlier frame's test into g_flareFade (0x45D180), which FlushFlareC 0x33740
// then uses for the flare's strength. Query indices cycle mod 10.
void FlushFlareA()
{
    if (g_flareBehind)
        return;
    float hw = g_flareSizeY;
    float cx = g_flareProj.x * g_flareScreen.x;     // the order of the factors must stay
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
    if (green > red)                        // ONLY-MATCHING: equal arms, for the choice of registers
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
    // Unused, but must stay: the game constructs these four vectors too (0x33305).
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
    // ONLY-MATCHING: a reference: the sums below then start from the sky's value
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
// 0x0034C750, an internal function of the Direct3D library. The name must be the library's own.
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }

#include "render/flareghost.h"           // g_flareGhostTab (flareghosts.cpp)
struct SFlareUVSet { CVec2 uv[4]; };                // the four corners' uv pairs (0x20 bytes)
extern SFlareUVSet g_flareGhostUV[4];               // 0x003FB9E0

// The rectangle's corners except v[0].x, which each caller must store first.
static __forceinline void FlareCorners(CFlareVertex *v, float x0, float y0, float x1, float y1, float z, float w)
{
    v[0].y = y0; v[0].z = z; v[0].rhw = w;
    v[1].x = x0; v[1].y = y1; v[1].z = z; v[1].rhw = w;
    v[2].x = x1; v[2].y = y1; v[2].z = z; v[2].rhw = w;
    v[3].x = x1; v[3].y = y0; v[3].z = z; v[3].rhw = w;
}

// FUNCTION: 0x00033740
// Draws the sun's flare and its 12 ghosts (the coloured spots on the line through the screen's centre), called from
// RenderWorldView 0x1AE5F7. The strength is FlushFlareA's visible part of the sun, less where the sun leaves the screen; the
// ghosts flicker at random with the world's time.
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
    static bool g_flareGhosts = true;   // 0x0041A4A4 (nothing writes it)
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
            float one = 1.0f;               // ONLY-MATCHING: gives no instruction, only orders the product's factors
            float px = (c.x - (float)(g_flareWidth / 2)) * (gh->pos * one) + (float)(g_flareWidth / 2);
            float py = (c.y - (float)(g_flareHeight / 2)) * gh->pos + (float)(g_flareHeight / 2);
            CVec2 s(gh->size * halfW * 0.5f, gh->size * halfH * 0.5f);
            // ONLY-MATCHING: equal arms on r, volatile reads of g and b (and of z and w below)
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
    char *dev = (char *)D3D__pDevice;       // 0x0035FB48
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
#define g_pausedBy IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C
#define g_worldRunning IN_OBJECT(g_game, 0x2e21c, char *)  // 0x004D53BC (g_game+0x2E21C)
#define g_flowFlagsC20 IN_OBJECT(g_game, 0x295a0, unsigned char (*)[])  // 0x004D0740 (g_game+0x295A0 = g_playerFlows[n]+0xC20): per view 0xC50 bytes
extern const CVec4 g_549280;            // 0x00549280 (just before g_trailCamHist; dotted with the camera's third row)
void BeginTrailParticles(int view, bool sparksOn)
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
    if (g_pausedBy != -1) {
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
        if (!g_worldRunning || !g_paused) {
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
// q is the caller's scratch vector: one for every call in both pools (see DrawLightTrails).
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
    __m128 inv = _mm_div_ss(NormaliseOne(), t.v);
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
            // width re-read from the def per point (0x370BB..0x370C1); the vectors must be constructed in place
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
            // The game divides the big pool's colour by 128 again for every point (0x37C8D), but never uses the result.
            // `big` must be a template flag, not a parameter.
            if (big)
                c = TrailVec4Div(c, 128.0f);
            // The positions go to register 0 (D3DVSDE_POSITION), not to D3DVSDE_VERTEX (0x372B6).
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

// The colour clamp to 255 per lane (0x36C16..0x36C4D). The 255 vector must be a local of this helper, not of DrawLightTrails.
static __forceinline void TrailClamp255(CVec4 &v)
{
    CVec4 k255;
    k255.x = 255.0f;    // stored x first (0x36C16..0x36C31)
    k255.y = 255.0f;
    k255.z = 255.0f;
    k255.w = 255.0f;
    v = Vec4Min(v, k255);
}

// FUNCTION: 0x000367c0 DrawLightTrails
// Draws one trail of the current view. Normal pool: one quad list over every history interval younger than the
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
    // ONLY-MATCHING: all locals of DrawTrailRing and of the two loops below are declared once, here, and shared by both pools:
    // the game keeps both pools' values in the same places on the stack.
    CVec4 p0, p1, nrm, v0, v1, v2, v3, q;
    CVec2 uv0, uv1, uv2, uv3;
    CVec4 c;
    float ta, tb, ua, ub;               // one interval's times / u range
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
            life = ring.life;           // must be copied before the colour (0x36BAF..0x36BB4)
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
        const CVec4 *colour = trail->colour;    // must be a pointer that steps at the end of the loop's body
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
void BeginSparks();                     // 0x00044470 (sparkpool.cpp)
void EndSparks();                       // 0x00044A20 (sparkpool.cpp)
void BeginGlowSprites();             // 0x00043020 (glowstates.cpp)
void EndGlowSprites();               // 0x00043280 (glowstates.cpp)
void ResetEffectStates();               // 0x000389E0 (trailend.cpp)
// FUNCTION: 0x00038200 ?BeginTrailParticles@@
// Updates the camera history, then the trail pass's states:
// texture * diffuse with alpha kill, clamped uv, additive, z test without z write, identity world/view,
// FVF xyz|diffuse|tex1, no pixel shader.
void __fastcall BeginTrailParticles(int view, int, bool sparksOn);

#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)
struct CCarEntity;
#define g_playerCar IN_OBJECT(g_world, 0x12dc10, CCarEntity **)  // 0x0073C610 (the first racer's car; stride 0x27E0)
extern const float g_k3A69C4;  // 0x003A69C4

// When the view's player car last started the screen flash (0 = no flash).
static __forceinline float PlayerFlashTime(int view)
{
    return *(const float *)(*(char **)((char *)&g_playerCar + view * 0x27E0) + 0x3A74);
}

// FUNCTION: 0x0017f7e0 CoronaFxDraw
// Draws all effects of one view after CB3EffectsManager::Render: sparks (only in the crash state), the 24 car light streaks,
// the shape particles, the particle trails, then full-screen tints: a short flash after the player's car started one, and blue
// while g_aftermathTint is set.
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
            CVec4 env = g_environment.m_entries[g_environment.m_entry].m_sunDir;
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
    BeginGlowSprites();
    for (int i = 0; i < 3; i++)
        DrawGlowPool((CGlowPool *)(f + 0xC + i * 0xC), *(C2DTexture **)(f + 0x64560 + i * 4));
    EndGlowSprites();
    BeginTrailParticles(view, sparksOn);
    for (int i = 0; i < 6; i++)
        DrawLightTrails((CTrail *)(f + 0x39DD0 + i * 0xF0));
    ResetEffectStates();
    if (sparksOn && !(*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 0x2000)) {
        // The flash's time must be read twice, not kept in a local.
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
    if (g_aftermathTint) {
        CVec4 col;
        col.x = 0.0f;
        col.y = 0.0f;
        col.z = 1.0f;
        col.w = 0.1f;
        g_graphicsManager.DrawScreenQuad(&col, 1);
    }
    ((CScreenFade *)fx)->Update();
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_flareArg;                                          // 0x0045d138
void *g_flareTex2;                                       // 0x0045d164
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// The texture coordinates of the four kinds of ghosts. Must be vectors with their constructor and not const.
SFlareUVSet g_flareGhostUV[4] = {                        // 0x003FB9E0
    { CVec2(0.0f, 0.5f), CVec2(0.5f, 0.5f), CVec2(0.5f, 0.75f), CVec2(0.0f, 0.75f) },
    { CVec2(0.5f, 0.5f), CVec2(1.0f, 0.5f), CVec2(1.0f, 0.75f), CVec2(0.5f, 0.75f) },
    { CVec2(0.0f, 0.75f), CVec2(0.5f, 0.75f), CVec2(0.5f, 1.0f), CVec2(0.0f, 1.0f) },
    { CVec2(0.5f, 0.75f), CVec2(1.0f, 0.75f), CVec2(1.0f, 1.0f), CVec2(0.5f, 1.0f) },
};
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
