// The sun's lens flare, the flying sparks (DrawLightTrails: drawn as lines, as seen through the last camera positions), and the
// draw pass of all effects of a view (CoronaFxDraw).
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
#include "render/carmeshdraw.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
#include "world/skytexture.h"           // krSkyDomeStart 0x004D920C, krSkyTop 0x004D93E4, krMirrorV0 0x004D93F4, krLowerSkyV1 0x004D93FC
const float krFlarePixelCentre = 0.53125f;                              // half a pixel and a 32nd

const float krLensDim = 50.0f / 255.0f * krUnitScale;                   // 0x004D93F8 0.196078; nothing reads it, and 50 / 255 is our reading

// The types of particles: smoke, fire, dust, glass, debris (read by CParticleType::Init; render/trails.h lists them). The
// compiler does not fold a product with krUnitScale, so everything behind the first one is filled at start-up (0x25EE20).
#include "render/trails.h"
CParticleDef g_particleDefs[24] = {                                         // 0x004182A0
#include "streakdefs.inc"
};

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (declared in hud/hudwidget.h)

// A place in the flare's texture; not a CVec2, for the bytes (see g_flareVerts' set-up below).
struct CFlareUV { float u, v; };

extern const float g_k395BE0;  // 0x00395BE0
#include "core/rdataconst.h"

#include "world/environment.h"
#include "world/entitymgr.h"                // SEmptyRecord::EmptyConstructor, the folded empty constructor

#include "fx/effectsmanager.h"
#include "render/trails.h"
#include "render/sparkpool.h"
#include "render/glowpool.h"
#include "game/racers.h"
#include "vehicle/vehiclesim.h"             // CVehicle
#include "game/b3game.h"
#include "core/ftoi.h"                      // FloatToInt (DrawLightTrails' colour packing)
#include "vehicle/collisionhull.h"          // Vec4Min (DrawLightTrails' 255 clamp)
#include "core/normaliseone.h"
#define g_aftermathTint IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81 (gamemodes/offlinemodes.h; a blue screen tint when set)

// ---- the flying sparks (CTrailSparkType, six types in CB3EffectsManager::sparkTypes; type 0 gets those of SpawnSparkBurst) ----
// Per view a history of 18 camera matrices (g_graphicsManager.m_viewMatrix) with the time each was taken. BeginTrailParticles shifts it
// every 1/96 s; DrawLightTrails draws each spark as quads between its places at two times of the history, each seen through that time's
// camera, so that it looks like a line drawn by its movement.
#include "render/trailcamhist.h"        // g_trailCamHist (0x17EE00 uses it too)


// FUNCTION: 0x00032930
// In-place inverse of an affine matrix (rows 0-2 by adjugate / determinant, row 3 = -(t * R^-1)).
// The elements must be read through GetX() .. GetZ(): only then the products are formed in the written order.
extern inline void MatrixInverse(CMatrix *m)     // must stay `extern inline`: TestSunSeen 0x33130 depends on it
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
// Texture coordinates of the flare's rectangles and an empty state, once at the start.
// The pairs must be plain CFlareUVs, not CVec2s: with CVec2 the caller, CB3World::Construct 0x1A9C50, changes. The two zero
// stores must come first.
void InitFlareQuad()
{
    CB3SunRenderer::mpBlobTexture = 0;
    CB3SunRenderer::mpCoronaTexture = 0;
    *(CFlareUV *)&g_flareVerts[0].u = FlareUV(0.0f, 0.0f);
    *(CFlareUV *)&g_flareVerts[1].u = FlareUV(1.0f, 0.0f);
    *(CFlareUV *)&g_flareVerts[2].u = FlareUV(1.0f, 1.0f);
    *(CFlareUV *)&g_flareVerts[3].u = FlareUV(0.0f, 1.0f);
    g_flareCorners[0].x = 0.0f; g_flareCorners[0].y = 0.0f;
    g_flareCorners[1].x = 1.0f; g_flareCorners[1].y = 0.0f;
    g_flareCorners[2].x = 1.0f; g_flareCorners[2].y = 1.0f;
    g_flareCorners[3].x = 0.0f; g_flareCorners[3].y = 1.0f;
    CB3SunRenderer::mnWriteQuery = 0;
}

// FUNCTION: 0x00032d80
// The textures of a track's sun, when its environment has been loaded: the spot for TestSunSeen, the flare and the sky.
bool SetFlareTextures(CGtTexture *sunBlob, int flare, void *sky)
{
    CONV_STACK(sky);
    CB3SunRenderer::mpBlobTexture = (C2DTexture *)sunBlob;
    CB3SunRenderer::mpCoronaTexture = (CGtTexture *)flare;
    CB3SunRenderer::mpSkyTexture = sky;
    CB3SunRenderer::mnReadQuery = 0;
    CB3SunRenderer::mnWriteQuery = 0;
    CB3SunRenderer::mpEnvmapSunTexture = g_hudTextures->Find("envmapsun");
    return true;
}

extern int g_rsCount;                 // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// The 4 vertices drawn by DrawSunForReflections (0x4D9198, stride 0x18); g_flareCorners is a view of their u, v.
// The type is in render/flare.h; the vertices, g_flareVerts and g_flareSunVerts are defined in flarevertices.cpp.

// Written by SetupSunFlare.
extern CVec2 g_flareScreen;             // 0x004D9200 the screen's size
extern CVec4 g_flareSunA;               // 0x004D9220
extern CVec4 g_flareSunB;               // 0x004D9300
extern CVec2 g_flareProj;               // 0x004D9408 the sun's place on it (0..1)

// The first three floats of a position, copied together.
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

// Stores one value of the flare's screen projection. ONLY-MATCHING: stored directly, `*a` is loaded later in SetupSunFlare.
static __forceinline void SetFlareValue(float &out, float value) { out = value; }
static __forceinline void SetFlareValue(int &out, int value) { out = value; }

// FUNCTION: 0x00032dc0 ?SetupSunFlare@@YAXPBUCVec4@@0MM@Z
// Sets up the sun for TestSunSeen, DrawSunFlare and DrawSunForReflections: projects the sun's direction into the view, fills the
// screen-size globals and builds the four corner positions (right and down from the direction, far-plane offsets).
// testSize: half the width of TestSunSeen's test rectangle (CB3SunRenderer::mrBlobRadius, before the field of view); flareSize: CB3SunRenderer::mrCoronaRadius / 2.
// The first two parameters have the same type: do not exchange them, the sun turns blood red.
void SetupSunFlare(const CVec4 *sunDir, const CVec4 *sunColour, float testSize, float flareSize)
{
    CVec4 r;
    r = TransformDirection(*(const CMatrix *)g_graphicsManager.m_texProjMatrix, *sunDir);
    if (r.z <= 0.01f) {
        CB3SunRenderer::mbBehind = true;
    } else {
        CB3SunRenderer::mrCoronaRadius = flareSize * 2.0f;
        g_flareSunA = *sunColour * 128.0f;
        g_flareSunB = *sunColour * 128.0f;
        int w = g_graphicsManager.m_viewWidth;
        int h = g_graphicsManager.m_viewHeight;
        SetFlareValue(g_flareScreen.x, (float) w);
        SetFlareValue(g_flareScreen.y, (float) h);
        float aspect = g_flareScreen.y / g_flareScreen.x;
        aspect *= (1.0f / g_graphicsManager.m_viewWindowY);
        SetFlareValue(CB3SunRenderer::mrAspectRatio, aspect * g_graphicsManager.m_viewWindowX);
        SetFlareValue(CB3SunRenderer::mrFOVScale, 1.0f / g_graphicsManager.m_viewWindowX);
        SetFlareValue(CB3SunRenderer::mrBlobRadius, CB3SunRenderer::mrFOVScale * testSize);
        SetFlareValue(g_flareProj.x, (1.0f / r.z) * r.x);
        CB3SunRenderer::mbBehind = false;
        SetFlareValue(CB3SunRenderer::mnScreenSizeX, w);
        SetFlareValue(CB3SunRenderer::mnScreenSizeY, h);
        r.z = 1.0f / r.z;           // must be stored in r.z, not in a new local
        SetFlareValue(g_flareProj.y, r.y * r.z);
    }
    {
        CVec4 right = FlareRight(*sunDir);
        CVec4 down = Vec4Cross(*sunDir, right);
        down.Normalise();
        CVec4 eye = *(const CVec4 *)g_graphicsManager.m_eye;
        CVec4 far8 = *sunDir * 8000.0f;
        right *= 6000.0f;
        down *= 6000.0f;
        SetFlareXYZ(g_flareQuad[0], Vec4Add(Vec4Add(Vec4Add(right, down), eye), far8));
        SetFlareXYZ(g_flareQuad[1], Vec4Add(Vec4Add(Vec4Add(-right, down), eye), far8));
        SetFlareXYZ(g_flareQuad[2], Vec4Add(Vec4Add(Vec4Sub(-right, down), eye), far8));
        SetFlareXYZ(g_flareQuad[3], Vec4Add(Vec4Add(Vec4Sub(right, down), eye), far8));
    }
}

extern CGtTexture *g_rwXbStageTexture1;   // 0x0075DB74
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (environment.cpp)

// FUNCTION: 0x00033130
// The sun's occlusion test: draws the sun's screen rectangle (set up by SetupSunFlare 0x32DC0) at the far
// depth inside a visibility test, with the sun's spot as first texture and the sky's, at the sun's direction, as second, and turns the
// visible-pixel count of an earlier frame's test into CB3SunRenderer::mrVisibility (0x45D180), which DrawSunFlare 0x33740
// then uses for the flare's strength. Query indices cycle mod 10.
void TestSunSeen()
{
    if (CB3SunRenderer::mbBehind)
        return;
    float hw = CB3SunRenderer::mrBlobRadius;
    float cx = g_flareProj.x * g_flareScreen.x;     // the order of the factors must stay
    float hh = CB3SunRenderer::mrAspectRatio * hw;
    float cy = g_flareProj.y * g_flareScreen.y;
    float left = cx - hw;
    float right = cx + hw;
    float top = cy - hh;
    float bottom = cy + hh;
    if (right <= 0.0f || left >= (float)CB3SunRenderer::mnScreenSizeX || bottom <= 0.0f || top >= (float)CB3SunRenderer::mnScreenSizeY)
        return;
    const float o = krFlarePixelCentre;
    const float z = 16775537.0f;
    g_2dBoundTexture = CB3SunRenderer::mpBlobTexture;
    g_rwXbStageTexture1 = (CGtTexture *)CB3SunRenderer::mpSkyTexture;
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
    dir[0].x = 1.0f / (float)CB3SunRenderer::mnScreenSizeX * g_flareVerts[0].x;  dir[0].y = 1.0f / (float)CB3SunRenderer::mnScreenSizeY * g_flareVerts[0].y;  dir[0].z = 1.0f;
    dir[1].x = 1.0f / (float)CB3SunRenderer::mnScreenSizeX * g_flareVerts[1].x;  dir[1].y = 1.0f / (float)CB3SunRenderer::mnScreenSizeY * g_flareVerts[1].y;  dir[1].z = 1.0f;
    dir[2].x = 1.0f / (float)CB3SunRenderer::mnScreenSizeX * g_flareVerts[2].x;  dir[2].y = 1.0f / (float)CB3SunRenderer::mnScreenSizeY * g_flareVerts[2].y;  dir[2].z = 1.0f;
    dir[3].x = 1.0f / (float)CB3SunRenderer::mnScreenSizeX * g_flareVerts[3].x;  dir[3].y = 1.0f / (float)CB3SunRenderer::mnScreenSizeY * g_flareVerts[3].y;  dir[3].z = 1.0f;
    CMatrix m;
    m = *(const CMatrix *)g_graphicsManager.m_texProjMatrix;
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
    const float &skyU = g_environment.m_skyTime;
    g_flareVerts[0].u2 = (angle[0] + skyU) * 2.0f;  g_flareVerts[0].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[0].y;
    g_flareVerts[1].u2 = (angle[1] + skyU) * 2.0f;  g_flareVerts[1].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[1].y;
    g_flareVerts[2].u2 = (angle[2] + skyU) * 2.0f;  g_flareVerts[2].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[2].y;
    g_flareVerts[3].u2 = (angle[3] + skyU) * 2.0f;  g_flareVerts[3].v2 = 1.0f - 1.0f / krSkyDomeStart * dir[3].y;
    RwXbSetRenderStateOOL(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderStateOOL(D3DRS_ALPHATESTENABLE, TRUE);
    RwXbSetRenderStateOOL(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    RwXbSetRenderStateOOL(D3DRS_ALPHAREF, 0x35);
    RwXbSetRenderStateOOL(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderStateOOL(D3DRS_ZENABLE, D3DZB_TRUE);
    RwXbSetRenderStateOOL(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    RwXbSetRenderStateOOL(D3DRS_CULLMODE, D3DCULL_NONE);
    SetCarStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    SetCarStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SetCarStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetVertexShader(g_graphicsManager.m_sunTestVS);
    RwXbSetPixelShader(g_graphicsManager.m_sunTestPS);
    // Draw it counted, then read the oldest count that has not been read yet.
    D3DDevice_BeginVisibilityTest();
    RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)g_flareVerts, 0x30);
    CB3SunRenderer::mnWriteQuery = CB3SunRenderer::mnWriteQuery % 10;
    D3DDevice_EndVisibilityTest(CB3SunRenderer::mnWriteQuery);
    CB3SunRenderer::mnReadQuery = CB3SunRenderer::mnReadQuery % 10;
    UINT visible;
    HRESULT hr = D3DDevice_GetVisibilityTestResult(CB3SunRenderer::mnReadQuery, &visible, 0);
    if (hr == 0) {
        CB3SunRenderer::mrVisibility = (float)visible / (float)(((int)bottom - (int)top) * ((int)right - (int)left));
        CB3SunRenderer::mnReadQuery++;
        CB3SunRenderer::mbSeenThisFrame = true;
    } else if (hr == D3DERR_TESTINCOMPLETE) {
        CB3SunRenderer::mrVisibility = 1.0f;             // not counted yet: at full strength, but behind whatever covers it
        CB3SunRenderer::mbSeenThisFrame = false;
    }
    CB3SunRenderer::mnWriteQuery++;
    SetCarStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    SetCarStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    SetCarStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    g_2dBoundTexture = 0;
    g_rwXbStageTexture1 = 0;
}
extern CFlareVertex g_flareSunVerts[4]; // 0x004D9320 (stride 0x30)
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (world/entitymgr.h)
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
// RenderWorldView 0x1AE5F7. The strength is TestSunSeen's visible part of the sun, less where the sun leaves the screen; the
// ghosts flicker at random with the world's time.
void DrawSunFlare()
{
    if (CB3SunRenderer::mbBehind)
        return;
    CVec2 sun(g_flareProj.x * g_flareScreen.x, g_flareProj.y * g_flareScreen.y);
    float halfW = CB3SunRenderer::mrCoronaRadius * CB3SunRenderer::mrFOVScale;
    float halfH = CB3SunRenderer::mrAspectRatio * halfW;
    float left = sun.x - halfW;
    float right = sun.x + halfW;
    float top = sun.y - halfH;
    float bottom = sun.y + halfH;
    if ((-6.5f) >= sun.x || (-6.5f) >= sun.y || sun.x >= (float)CB3SunRenderer::mnScreenSizeX + 6.5f || sun.y >= (float)CB3SunRenderer::mnScreenSizeY + 6.5f)
        return;
    // How much of a square of 14 x 14 pixels round the sun is on the screen (1/196).
    int seenLeft = (int)(sun.x - 7.0f);
    int seenRight = (int)(sun.x + 7.0f);
    int seenTop = (int)(sun.y - 7.0f);
    int seenBottom = (int)(sun.y + 7.0f);
    if (seenLeft < 0) seenLeft = 0;
    if (seenRight > CB3SunRenderer::mnScreenSizeX) seenRight = CB3SunRenderer::mnScreenSizeX;
    if (seenTop < 0) seenTop = 0;
    if (seenBottom > CB3SunRenderer::mnScreenSizeY) seenBottom = CB3SunRenderer::mnScreenSizeY;
    float vis = (float)((seenBottom - seenTop) * (seenRight - seenLeft)) * 0.0051020407f;
    vis = MinF(vis, kUnity);

    // The flare itself, the upper half of the texture, round the sun.
    C2DTexture *tex = (C2DTexture *)CB3SunRenderer::mpCoronaTexture;
    if (tex) {
        g_2dBoundTexture = tex;
        D3DDevice_SetPalette(0, tex->palette);
    } else {
        g_2dBoundTexture = 0;
        D3DDevice_SetPalette(0, 0);
    }
    g_flareSunVerts[0].x = left;
    FlareCorners(g_flareSunVerts, left, top, right, bottom, kPoint9, kUnity);
    FlareUV(g_flareSunVerts[0], 0.0f, 0.0f);
    FlareUV(g_flareSunVerts[1], kUnity, 0.0f);
    FlareUV(g_flareSunVerts[2], kUnity, 0.5f);
    FlareUV(g_flareSunVerts[3], 0.0f, 0.5f);
    CVec4 col(g_flareSunB.v);
    CB3SunRenderer::mrVisibility = vis * CB3SunRenderer::mrVisibility;
    col *= CB3SunRenderer::mrVisibility;
    unsigned int r = (unsigned int)col.x;
    unsigned int g = (unsigned int)col.y;
    unsigned int b = (unsigned int)col.z;
    int a = (int)(unsigned int)(CB3SunRenderer::mrVisibility * 255.0f);
    unsigned int colour = ((a << 8 | (r & 0xff)) << 8 | (g & 0xff)) << 8 | (b & 0xff);
    g_flareSunVerts[3].colour = g_flareSunVerts[2].colour = g_flareSunVerts[1].colour = g_flareSunVerts[0].colour = colour;
    if (CB3SunRenderer::mbSeenThisFrame)
        RwXbSetRenderStateOOL(D3DRS_ZENABLE, D3DZB_FALSE);
    else
        RwXbSetRenderStateOOL(D3DRS_ZENABLE, D3DZB_TRUE);
    RwXbSetRenderStateOOL(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderStateOOL(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderStateOOL(D3DRS_SRCBLEND, D3DBLEND_ONE);
    RwXbSetRenderStateOOL(D3DRS_DESTBLEND, D3DBLEND_ONE);
    RwXbSetRenderStateOOL(D3DRS_CULLMODE, D3DCULL_NONE);
    SetCarStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    SetCarStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SetCarStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SetCarStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    SetCarStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    RwXbSetPixelShader(0);
    RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)g_flareSunVerts, 0x30);

    // The ghosts: each flickers between 3/4 and all of its strength.
    static bool g_flareGhosts = true;   // 0x0041A4A4 (nothing writes it)
    if (g_flareGhosts) {
        float seed = g_worldTime * g_worldTime * 0.93456787f;
        seed = seed - (float)(int)seed;
        SetCarStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        SetCarStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        for (int i = 0; i < 12; i++) {
            const SFlareGhost *gh = &g_flareGhostTab[i];
            seed = (seed - 0.93456787f) * (seed - 0.93456787f);
            int bits = *(int *)&seed;
            int flicker = 0x3fc - (((bits >> 8 ^ bits) >> 8 ^ bits) & 0xff);
            int scale = flicker << 6;
            float one = 1.0f;               // ONLY-MATCHING: gives no instruction, only orders the product's factors
            // On the line through the sun and the screen's centre: pos 1 is at the sun, 0 at the centre.
            float px = (sun.x - (float)(CB3SunRenderer::mnScreenSizeX / 2)) * (gh->pos * one) + (float)(CB3SunRenderer::mnScreenSizeX / 2);
            float py = (sun.y - (float)(CB3SunRenderer::mnScreenSizeY / 2)) * gh->pos + (float)(CB3SunRenderer::mnScreenSizeY / 2);
            CVec2 half(gh->size * halfW * 0.5f, gh->size * halfH * 0.5f);
            // ONLY-MATCHING: equal arms on r, volatile reads of g and b (and of z and w below)
            int cr = (int)((float)((int)((r ? r : r) * scale) / 0xff00) * gh->r);
            int cg = (int)((float)((int)(*(MATCH_VOLATILE unsigned int *)&g * scale) / 0xff00) * gh->g);
            int cb = (int)((float)((int)(*(MATCH_VOLATILE unsigned int *)&b * scale) / 0xff00) * gh->b);
            float left = px - half.x;
            g_flareSunVerts[0].x = left;
            float top = py - half.y;
            int uvSet = gh->uvSet;
            float z = *(MATCH_VOLATILE const float *)&kPoint9;          // 0.9f
            float w = *(MATCH_VOLATILE const float *)&kUnity;           // 1.0f
            FlareCorners(g_flareSunVerts, left, top, px + half.x, py + half.y, z, w);
            for (int k = 0; k < 4; k++)
                *(CVec2 *)&g_flareSunVerts[k].u = g_flareGhostUV[uvSet].uv[k];
            unsigned int ghost = CB3SunRenderer::mnGhostAlpha << 24 | (cr & 0xff) << 16 | (cg & 0xff) << 8 | (cb & 0xff);
            g_flareSunVerts[3].colour = g_flareSunVerts[2].colour = g_flareSunVerts[1].colour = g_flareSunVerts[0].colour = ghost;
            RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)g_flareSunVerts, 0x30);
        }
    }

    // The usual states again, and no index buffer: the library's SetIndices(0), expanded (its own reference count is in bits
    // 19 to 22).
    SetCarStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    SetCarStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    SetCarStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetRenderStateOOL(D3DRS_ZENABLE, D3DZB_TRUE);
    RwXbSetRenderStateOOL(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetRenderStateOOL(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderStateOOL(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_2dBoundTexture = 0;
    g_rwXbStageTexture1 = 0;
    SD3DDeviceIndices *dev = (SD3DDeviceIndices *)D3D__pDevice;         // 0x0035FB48
    unsigned int *buffer = dev->indexBuffer;
    if (buffer) {
        buffer[2] = dev->time;
        unsigned int *same = dev->indexBuffer;
        if (((*same -= 0x80000) & 0x78ffff) == 0)
            D3D::DestroyResource((D3DResource *)same);
    }
    dev->indexBuffer = 0;
}

#define QUEUE_RS(id)     if (!g_rsQueuedTab[id]) { g_rsList[g_rsCount] = (id); g_rsQueuedTab[id] = 1; g_rsCount++; }

void DrawSunForReflections();                     // 0x00033F20 (include/world/envlight.h)

// FUNCTION: 0x00033f20
// Draws the sun itself (the quad with the sun texture, added to the picture) into the cube map that the cars reflect and into the
// mirrored sky of the water, then restores the blend states.
void DrawSunForReflections()
{
    g_2dBoundTexture = (C2DTexture *)CB3SunRenderer::mpEnvmapSunTexture;
    g_flareQuad[0].colour = -1;
    g_flareQuad[1].colour = -1;
    g_flareQuad[2].colour = -1;
    g_flareQuad[3].colour = -1;
    QUEUE_RS(D3DRS_ZENABLE);
    g_rsValueTab[D3DRS_ZENABLE] = D3DZB_TRUE;
    QUEUE_RS(D3DRS_ALPHABLENDENABLE);
    g_rsValueTab[D3DRS_ALPHABLENDENABLE] = TRUE;
    QUEUE_RS(D3DRS_ALPHATESTENABLE);
    g_rsValueTab[D3DRS_ALPHATESTENABLE] = FALSE;
    QUEUE_RS(D3DRS_SRCBLEND);
    g_rsValueTab[D3DRS_SRCBLEND] = D3DBLEND_ONE;
    QUEUE_RS(D3DRS_DESTBLEND);
    g_rsValueTab[D3DRS_DESTBLEND] = D3DBLEND_ONE;
    RwXbSetVertexShader(g_graphicsManager.m_sunVS);
    RwXbSetPixelShader(g_graphicsManager.m_sunPS);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)g_flareQuad, 0x18);
    QUEUE_RS(D3DRS_BLENDOP);
    g_rsValueTab[D3DRS_BLENDOP] = D3DBLENDOP_ADD;
    QUEUE_RS(D3DRS_SRCBLEND);
    g_rsValueTab[D3DRS_SRCBLEND] = D3DBLEND_SRCALPHA;
    QUEUE_RS(D3DRS_DESTBLEND);
    g_rsValueTab[D3DRS_DESTBLEND] = D3DBLEND_INVSRCALPHA;
}
static bool s_trailCrashing;            // 0x0045D192
static int  s_trailView;                // 0x0045D198
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0 (g_game+0x2E210)
#define g_pausedBy IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C
#define g_worldRunning IN_OBJECT(g_game, 0x2e21c, char *)  // 0x004D53BC (g_game+0x2E21C)
#define g_flowFlagsC20 IN_OBJECT(g_game, 0x295a0, unsigned char (*)[])  // 0x004D0740 CB3PlayerCameraManager::m_flags of a view, 0xC50 bytes each: bit n = camera state n (ECameraView) is active; [0x26] = m_cutThisFrame
extern const CVec4 g_trailZeroVec;            // 0x00549280 (just before g_trailCamHist; dotted with the camera's third row)

// 0x38200 (its address line stands at the declaration above CoronaFxDraw). Brings the view's camera history up to date and sets the
// states for the sparks. A cut of the camera fills the history with the new camera, so that no spark is drawn across the cut. In a
// paused game only the free camera (bit 0) changes it: then all 18 get its matrix, a frame apart. While the world stands still, the
// older times fall back by half a frame each frame.
void BeginTrailParticles(int view, bool crashing)
{
    CONV_STACK(crashing);
    const CVec4 *cam = (const CVec4 *)g_graphicsManager.m_viewMatrix;
    float dt = g_raceFrameTime;
    __m128 camRow2 = cam[2].v;
    float now = g_worldTime;
    __m128 camRow0 = cam[0].v;
    __m128 camRow1 = cam[1].v;
    __m128 camRow3 = cam[3].v;
    char reset = (char)g_flowFlagsC20[view * 0xC50 + 0x26];
    float facing = g_trailZeroVec.Dot(cam[2]);
    (void)facing;
    s_trailCrashing = crashing;
    s_trailView = view;
    if (g_pausedBy != -1) {
        if (*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 1) {
            for (int i = 0; i < 18; i++) {
                CVec4 *row = g_trailCamHist[view][i].row;
                row[0].v = camRow0;
                row[1].v = camRow1;
                row[2].v = camRow2;
                row[3].v = camRow3;
                g_trailCamHist[view][i].time = now;
                now = now - dt;
            }
        }
    } else if (reset) {
        for (int i = 0; i < 18; i++) {
            STrailCamHist *hist = &g_trailCamHist[view][i];
            hist->row[0].v = camRow0;
            hist->row[1].v = camRow1;
            hist->row[2].v = camRow2;
            hist->row[3].v = camRow3;
            hist->time = now;
        }
    } else {
        if (now - g_trailCamHist[view][1].time >= 0.010416667f) {
            for (int i = 17; i > 0; i--) {
                STrailCamHist *older = &g_trailCamHist[view][i];
                const STrailCamHist *newer = &g_trailCamHist[view][i - 1];
                older->row[0].v = newer->row[0].v;
                older->row[1].v = newer->row[1].v;
                older->row[2].v = newer->row[2].v;
                older->row[3].v = newer->row[3].v;
                older->time = newer->time;
            }
        }
        g_trailCamHist[view][0].row[0].v = camRow0;
        g_trailCamHist[view][0].row[1].v = camRow1;
        g_trailCamHist[view][0].row[2].v = camRow2;
        g_trailCamHist[view][0].row[3].v = camRow3;
        g_trailCamHist[view][0].time = now;
        if (!g_worldRunning || !g_gameRunning) {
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

// CVec4 / scalar: divps by a splat (0x36BBD..0x36BD1; core/vec4.h has no operator/).
static __forceinline CVec4 TrailVec4Div(const CVec4 &a, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(a.v, _mm_load1_ps(&t));
    return r;
}

// A trail point at `age`: pos + vel*age + halfGravity*age^2, where w is a second height, that of the spark after its bounce
// (CTrailSparkType::AddSpark works it out in advance): the higher of the two counts.
// Packed SSE in the game (0x36D5B..0x36DB6): halfGravity*age*age first, then pos + vel*age + that; y = MaxF(y, w).
// scratch is the caller's: one for every call in both pools (see DrawLightTrails).
static __forceinline void TrailPointAt(const CTrailSpark &spark, float age, const CVec4 &halfGravity, CVec4 &out, CVec4 &scratch)
{
    scratch = Vec4Add(Vec4Add(spark.pos, spark.vel * age), halfGravity * age * age);
    float y = MaxF(scratch.y, scratch.w);       // the max comes before the x store (0x36DE1..0x36E2F)
    out.x = scratch.x;
    out.y = y;
    out.z = scratch.z;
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

// One ring's live points for one interval of the camera history (from its newer end to its older one) as quads, in the frame of the
// view: head is the spark at the newer end, tail at the older; the side vector is head x (tail - head), normalised and scaled by the
// def's width.
// The cameras are re-indexed from s_trailView per point (0x36F2B..0x36F3E); the group count is re-read
// per group (0x3756F cdq/sar).
template <bool big>
static __forceinline void DrawTrailRing(const CTrailSparkRing &ring, float life, int interval, float newerTime, float olderTime,
                          const CVec4 &halfGravity, float minAge, const CTrailSparkType *trail, D3DCOLOR col, float newerU, float olderU,
                          CVec4 &colour, CVec4 &head, CVec4 &tail, CVec4 &side, CVec4 &corner0, CVec4 &corner1, CVec4 &corner2,
                          CVec4 &corner3, CVec2 &uv0, CVec2 &uv1, CVec2 &uv2, CVec2 &uv3, CVec4 &scratch,
                          int &groupIndex, int &j, const CTrailSparkGroup *&group)
{
    for (groupIndex = 0; groupIndex < ring.count / 4; groupIndex++) {
        group = &ring.groups[groupIndex];
        for (j = 0; j < 4; j++) {
            float age = newerTime - group->time[j];
            if (age >= life || minAge >= age)
                continue;
            // Each end is seen by the camera of its own time, so that the line also shows the camera's movement.
            TrailPointAt(group->points[j], age, halfGravity, head, scratch);
            TrailPointAt(group->points[j], olderTime - group->time[j], halfGravity, tail, scratch);
            head = TransformPoint((const CMatrix &)g_trailCamHist[s_trailView][interval], head);
            tail = TransformPoint((const CMatrix &)g_trailCamHist[s_trailView][interval + 1], tail);
            // width re-read from the def per point (0x370BB..0x370C1); the vectors must be constructed in place
            side.CVec4::CVec4(TrailNormalised(Vec4Cross(head, Vec4Sub(tail, head))) *
                              trail->def->width);
            corner0.CVec4::CVec4(Vec4Add(head, side));
            corner1.CVec4::CVec4(Vec4Sub(head, side));
            corner2.CVec4::CVec4(Vec4Sub(tail, side));
            corner3.CVec4::CVec4(Vec4Add(tail, side));
            // uvs built through CVec2 temporaries (float store, dword copy: 0x37148..0x371F0)
            uv0 = CVec2(newerU, 1.0f);
            uv1 = CVec2(newerU, 0.0f);
            uv2 = CVec2(olderU, 0.0f);
            uv3 = CVec2(olderU, 1.0f);
            // The game divides the big pool's colour by 128 again for every point (0x37C8D), but never uses the result.
            // `big` must be a template flag, not a parameter.
            if (big)
                colour = TrailVec4Div(colour, 128.0f);
            // The positions go to register 0 (D3DVSDE_POSITION), not to D3DVSDE_VERTEX (0x372B6).
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv0.x, uv0.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner0.x, corner0.y, corner0.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv1.x, uv1.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner1.x, corner1.y, corner1.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv2.x, uv2.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner2.x, corner2.y, corner2.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv3.x, uv3.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner3.x, corner3.y, corner3.z, 1.0f);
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
// Draws the sparks of one type in the current view. Normal pool: one quad list over every history interval younger than the
// def's length, only rings that still have live sparks, colour = colour*colour.w/128 (max 255, alpha 255). Big pool
// (only while the view's player is crashing): one quad list per interval, colour bytes as stored, every ring.
void __stdcall DrawLightTrails(CTrailSparkType *trail)
{
    const CTrailSparkDef *def = trail->def;
    CVec4 halfGravity;                  // in w for the height after the bounce
    halfGravity.x = 0.0f;
    halfGravity.y = def->gravity * 0.5f;
    halfGravity.z = 0.0f;
    halfGravity.w = halfGravity.y;
    float now = g_worldTime;
    float minAge = g_frameTime * 2.0f;
    g_rwXbStageTexture[0] = trail->texture;
    RwXbFlushRenderStates();
    // How many intervals to draw: as far back as the def's length, and not into the part of the history that BeginTrailParticles
    // has reset to one time.
    const CTrailSparkDef *sameDef = trail->def;
    int numIntervals = 0;
    while (numIntervals < 17) {
        if (g_trailCamHist[s_trailView][0].time - g_trailCamHist[s_trailView][numIntervals].time >=
                sameDef->length ||
            g_trailCamHist[s_trailView][numIntervals].time == g_trailCamHist[s_trailView][numIntervals + 1].time)
            break;
        numIntervals++;
    }
    float maxAge = sameDef->length;
    float newestTime = g_trailCamHist[s_trailView][0].time;
    float invMax = 1.0f / maxAge;
    // ONLY-MATCHING: all locals of DrawTrailRing and of the two loops below are declared once, here, and shared by both pools:
    // the game keeps both pools' values in the same places on the stack.
    CVec4 head, tail, side, corner0, corner1, corner2, corner3, scratch;    // see DrawTrailRing
    CVec2 uv0, uv1, uv2, uv3;
    CVec4 colour;
    float newerTime, olderTime, newerU, olderU;     // one interval's times and its u range
    int groupIndex, j, interval;        // j: the point in the group
    const CTrailSparkGroup *group;
    float life;
    D3DCOLOR col;
    // The normal pool.
    D3DDevice_Begin(D3DPT_QUADLIST);
    for (interval = 0; interval < numIntervals; interval++) {
        newerTime = g_trailCamHist[s_trailView][interval].time;
        olderTime = g_trailCamHist[s_trailView][interval + 1].time;
        newerU = (newestTime - newerTime) * invMax;
        olderU = (newestTime - olderTime) * invMax;
        for (int ringIndex = 0; ringIndex < 4; ringIndex++) {
            const CTrailSparkRing &ring = trail->pools[0].ring[ringIndex];
            if (now - ring.lastTime >= ring.life)
                continue;
            life = ring.life;           // must be copied before the colour (0x36BAF..0x36BB4)
            // colour / 128 scaled by its own alpha (w * 128 after the divide), clamped to 255 per lane
            // (0x36BD1 divps, 0x36BFB mulps, 0x36C4D minps); alpha 255.
            colour = TrailVec4Div(trail->colour[ringIndex], 128.0f);
            colour = colour * (colour.w * 128.0f);
            TrailClamp255(colour);
            col = TrailPackColour(255.0f, colour);
            DrawTrailRing<false>(ring, life, interval, newerTime, olderTime, halfGravity, minAge, trail, col, newerU, olderU, colour,
                                 head, tail, side, corner0, corner1, corner2, corner3, uv0, uv1, uv2, uv3, scratch, groupIndex, j, group);
        }
    }
    D3DDevice_End();
    // The big pool.
    if (!s_trailCrashing)
        return;
    for (interval = 0; interval < numIntervals; interval++) {
        D3DDevice_Begin(D3DPT_QUADLIST);
        newerTime = g_trailCamHist[s_trailView][interval].time;
        olderTime = g_trailCamHist[s_trailView][interval + 1].time;
        newerU = (newestTime - newerTime) * invMax;
        olderU = (newestTime - olderTime) * invMax;
        const CVec4 *ringColour = trail->colour;    // must be a pointer that steps at the end of the loop's body
        for (int ringIndex = 0; ringIndex < 4; ringIndex++) {
            const CTrailSparkRing &ring = trail->pools[1].ring[ringIndex];
            life = ring.life;
            colour = *ringColour;
            col = TrailPackColour(colour.w, colour);
            DrawTrailRing<true>(ring, life, interval, newerTime, olderTime, halfGravity, minAge, trail, col, newerU, olderU, colour,
                                head, tail, side, corner0, corner1, corner2, corner3, uv0, uv1, uv2, uv3, scratch, groupIndex, j, group);
            ringColour++;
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
void __fastcall BeginTrailParticles(int view, int, bool crashing);

#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)
extern const float g_k3A69C4;  // 0x003A69C4

// When the wreck of the view's player last exploded (-1 = never).
static __forceinline float PlayerExplosionTime(int view)
{
    return static_cast<const CVehicle *>(g_raceState.racerPool[view].progress.car)->m_lastExplosionTime;
}

// FUNCTION: 0x0017f7e0 CoronaFxDraw
// Draws all effects of one view after CB3EffectsManager::Render: the small debris of a crash (only while the view's player is
// crashing), the 24 types of smoke, fire, dust and glass, the glows of the lamps, the flying sparks, then full-screen tints: a
// short flash when the player's wreck explodes, and blue while g_aftermathTint is set.
void __stdcall CoronaFxDraw(CB3EffectsManager *fx, int view)
{
    CB3EffectsManager *f = fx;          // must stay: without the copy other functions change in the whole-program link
    if (!g_graphicsManager.m_coronaPassOn)
        return;
    bool crashing = (&g_player1Crashing)[view * 0x27E0];
    bool lookingBack = true;
    if (!(*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 0x10))
        lookingBack = false;
    if (crashing) {
        BeginSparks();
        for (int i = 0; i < 4; i++)
            DrawSparks(&fx->sparks[i]);
        EndSparks();
    }
    BeginTrails(crashing, lookingBack);
    for (int i = 0; i < 0x18; i++) {
        CParticleType *s = &fx->particleTypes[i];
        CVec4 dir;
        {
            CVec4 env = g_environment.m_entries[g_environment.m_entry].m_sunDir;
            dir = -env;
        }
        s->Update(f->m_ambient, dir);
        if (s->def->drawLookingBack || !g_trailsLookingBack) {
            float now = g_worldTime;
            if (now - s->lists[0].lastTime < s->lists[0].life)
                s->DrawList(&s->lists[0]);
            if (g_trailsCrashing && now - s->lists[1].lastTime < s->lists[1].life)
                s->DrawList(&s->lists[1]);
        }
    }
    EndTrails();
    BeginGlowSprites();
    for (int i = 0; i < 3; i++)
        DrawGlowPool((CGlowPool *)&fx->lists[i], (C2DTexture *)f->m_listTextures[i]);
    EndGlowSprites();
    BeginTrailParticles(view, crashing);
    for (int i = 0; i < 6; i++)
        DrawLightTrails(&fx->sparkTypes[i]);
    ResetEffectStates();
    if (crashing && !(*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 0x2000)) {
        // The explosion's time must be read twice, not kept in a local.
        if (PlayerExplosionTime(view) > 0.0f) {
            float d = g_worldTime - PlayerExplosionTime(view) - 0.025f;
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
    fx->m_flash.Update();
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// The texture coordinates of the four kinds of ghosts. Must be vectors with their constructor and not const.
SFlareUVSet g_flareGhostUV[4] = {                        // 0x003FB9E0
    { CVec2(0.0f, 0.5f), CVec2(0.5f, 0.5f), CVec2(0.5f, 0.75f), CVec2(0.0f, 0.75f) },
    { CVec2(0.5f, 0.5f), CVec2(1.0f, 0.5f), CVec2(1.0f, 0.75f), CVec2(0.5f, 0.75f) },
    { CVec2(0.0f, 0.75f), CVec2(0.5f, 0.75f), CVec2(0.5f, 1.0f), CVec2(0.0f, 1.0f) },
    { CVec2(0.5f, 0.75f), CVec2(1.0f, 0.75f), CVec2(1.0f, 1.0f), CVec2(0.5f, 1.0f) },
};
const CVec4 g_trailZeroVec;                                    // 0x00549280
STrailCamHist g_trailCamHist[2][18];                     // 0x005492B0
CGtTexture *CB3SunRenderer::mpCoronaTexture;                       // 0x0045D138
void *CB3SunRenderer::mpSkyTexture;                                // 0x0045D164
CGtTexture *CB3SunRenderer::mpBlobTexture;                                  // 0x0045D128
int CB3SunRenderer::mnScreenSizeX;                                        // 0x0045D12C
int CB3SunRenderer::mnScreenSizeY;                                       // 0x0045D130
float CB3SunRenderer::mrBlobRadius;                                      // 0x0045D134
int g_unknown45D13C[10];                                 // 0x0045D13C nothing touches them (the PS2 version's B3SunRenderer has more numbers of this kind)
bool CB3SunRenderer::mbBehind;                                      // 0x0045D168
float CB3SunRenderer::mrCoronaRadius;                                      // 0x0045D16C
int CB3SunRenderer::mnGhostAlpha;                                        // 0x0045D170
int CB3SunRenderer::mnReadQuery;                                     // 0x0045D174
float CB3SunRenderer::mrAspectRatio;                                     // 0x0045D178
float CB3SunRenderer::mrFOVScale;                                     // 0x0045D17C
float CB3SunRenderer::mrVisibility;                                       // 0x0045D180
CGtTexture *CB3SunRenderer::mpEnvmapSunTexture;                                 // 0x0045D184
bool CB3SunRenderer::mbSeenThisFrame;                                         // 0x0045D188
int CB3SunRenderer::mnWriteQuery;                                        // 0x0045D18C
// ==== end of data ====
