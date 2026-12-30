// The particles of the effects: CParticleType, one type of smoke, fire, dust, glass or debris, drawn as quads that face the camera
// (on the PS2 B3ParticleRendererPS2.cpp). render/trails.h explains the older words in some names. The settings of the types are in
// particlestyles.cpp (g_particleDefs). The flying sparks are in trails.cpp.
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
#include "core/startvalue.h"
#include <stddef.h>
#include "core/defs.h"
#include "core/rdataconst.h"
#include <xtl.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "render/trails.h"
#include "core/conv.h"
#include "core/ftoi.h"
#include "core/vec2.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "race/playerflow.h"
#include "vehicle/collisionhull.h"     // Vec4Min

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants69(float r) { return r * krTwoPi + r * krHalfFrame; }

extern const float kTrailValues[5] = { 0.53125f, 16777215.0f, 0.9f, 0.87f, 1.25f }; // 0x00386D78 five single constants in the game; nothing reads them
const float krTrailRangeA =StartValue(511.984375f);        // 0x004D9428 512 less a 64th; nothing reads it (our name, like the next one's)
const float krTrailRangeB = StartValue(511.984375f);        // 0x00549248

// FUNCTION: 0x000340e0 ?LerpCall@@YA?AUCVec4@@ABU1@0M@Z
// The body is in core/vec4.h: linear interpolation between two vectors. The game calls this copy at 19 places and expands
// Lerp in place at the others, so both names must stay.
HEADER_INLINE(CVec4 LerpCall(const CVec4 &a, const CVec4 &b, float t))


bool g_trailsCrashing;                     // 0x0045D190
bool g_trailsLookingBack;                     // 0x0045D191

static inline CVec4 ToVec4(float x, float y, float z, float w);     // defined above CTrailSparkType::Init

// A vector built by value with w left unset (the game's DrawList builds its shear constant this way).
static inline CVec4 ToVec3(float x, float y, float z)
{
    CVec4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

// Sets all four lanes in place (arguments evaluated w first, as VC does).
static inline void SetVec4(CVec4 &v, float x, float y, float z, float w)
{
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
}

static inline void SetVec3(float *v, float x, float y, float z)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

static __forceinline void StreakByteColour(CVec4 &dst, const unsigned char *src)
{
    dst.x = (float)src[0];
    dst.y = (float)src[1];
    dst.z = (float)src[2];
    dst.w = (float)src[3];
}

// ---- CParticleType::DrawList (0x34130) ----------------------------------------------------------------
// One camera-facing quad per live particle of a ring, drawn as a quad list through RenderWare.
// Xbox specific: vertex shader constants 0x61/0x62 (D3DDevice_SetVertexShaderConstant1) and the
// pre-transformed vertex format (x, y, z, 1/w, diffuse, u, v) that RwXbDrawWithState draws.

// One vertex of the streak quads (0x20 bytes, drawn by RwXbDrawWithState).
struct CParticleVertex
{
    float        x, y, z, w;            // +0x00 (w = 1)
    unsigned int colour;                // +0x10
    float        u, v;                  // +0x14
    float        _pad1C;
    CParticleVertex() {}                  // must stay: it decides where g_streakVerts lies in memory
};
struct CParticleUV { float u, v; };       // the vertex's texture coordinates as a pair (CVec2 is 8-aligned, +0x14 is not)
// DrawList puts four vertices per segment here without checking for a limit; a list of g_particleDefs holds up to 540 segments.
// The array ends at 0x549230, where this file's constants begin: room for exactly 3,580 segments.
CParticleVertex g_streakVerts[3580 * 4];  // 0x004D9430
extern "C" void RwXbDrawWithState(int mode, int count, int vertices, int stride);   // 0x001D7D50 (cdecl)

static __forceinline unsigned int StreakPackColour(float r, float a, float g, float b)
{
    int ia = FloatToInt(a);             // alpha is converted first, and lands above the red byte
    int ir = FloatToInt(r);
    int ig = FloatToInt(g);
    int ib = FloatToInt(b);
    return ((((ir & 0xFF) | (ia << 8)) << 8 | (ig & 0xFF)) << 8) | (ib & 0xFF);
}

// CVec4::operator*=(float), which the game expands in place at two calls and calls everywhere else.
static __forceinline void StreakScale(CVec4 &c, float s)
{
    float t = s;
    c.v = _mm_mul_ps(c.v, _mm_load1_ps(&t));
}

// min(min(a, b), c) in one asm block. Nested MinF calls (core/maths.h) would store and reload the value in between, which the
// game does not.
static __forceinline float StreakMin3(float a, float b, float c)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, a
    __asm minss xmm0, b
    __asm minss xmm0, c
    __asm movss r, xmm0
    return r;
#else
    return MinF(MinF(a, b), c);
#endif
}

// Fills one corner of a streak quad. ONLY-MATCHING: the uv pair is a pointer argument of its own, not written through `vtx`.
static __forceinline void StreakQuadVertex(CParticleVertex *vtx, CParticleUV *uv, const CVec4 &off, const CVec4 &pos, float z, float u, float v)
{
    vtx->x = off.x + pos.x;
    vtx->y = off.y + pos.y;
    vtx->z = z;
    vtx->w = 1.0f;
    CParticleUV t;                        // float stores, then a dword copy into the vertex (0x3F4..0x3F8)
    t.u = u;
    t.v = v;
    CParticleUV *dst = uv;
    *dst = t;
}

// (a + (b - a) * t). ONLY-MATCHING: in one expression; core/maths.h's LerpF has two statements, which changes DrawList.
static __forceinline float StreakLerp(float a, float b, float t)
{
    return (b - a) * t + a;
}

// FUNCTION: 0x00034130
// Draws one ring of a type of particle: every live one moves on with its velocity and the type's acceleration, is projected to
// the screen, sized and coloured by its age, faded near the clip planes and turned into one quad, shaped and lit by the mode.
void CParticleType::DrawList(CParticleRing *list)
{
    const CParticleType *type = this;
    CVec4 sq2;
    CVec4 c62;
    CVec4 c61;
    {
        CVec4 t;
        t.x = 1.4142135f;
        t.y = 1.4142135f;
        t.z = 0.0f;
        sq2 = t;
    }
    {
        CVec4 t;
        t.x = 1.0f;
        t.y = 1.0f;
        t.z = 16777215.0f;
        t.w = 1.0f;
        c62 = t;
    }
    {
        CVec4 t;
        t.x = 0.53125f;
        t.y = 0.53125f;
        t.z = 0.0f;
        t.w = 0.0f;
        c61 = t;
    }
    D3DDevice_SetVertexShaderConstant1(0x61, &c61);
    D3DDevice_SetVertexShaderConstant1(0x62, &c62);
    SetTrailBlend((const CParticleType *)this);
    RwXbFlushRenderStates();

    CMatrix proj;
    CMatrix world;
    CVec4 toEye, pos;                   // these four must be declared here, once for all modes
    float t, spinAngle;                 // t: third LerpCall argument of every arm; spinAngle: of the four spinning modes
    SRenderView *view = (SRenderView *)g_graphicsManager.m_currentView;
    RwCamera *cam = view->camera;
    // ONLY-MATCHING: by its offset (the member's name turns a product further down round), and an assignment, not
    // an initialiser (world too).
    proj = *(CMatrix *)((char *)&g_graphicsManager + offsetof(CGraphicsManager, m_texProjMatrix));
    CVec2 viewWindow = *(const CVec2 *)&g_graphicsManager.m_viewWindowX;
    CVec2 inv2 = *(const CVec2 *)&view->invWindowX;
    float invX = inv2.x;
    float zmin = MaxF(view->nearClip, type->nearFadeStart * invX * 1.25f);
    float zmax = MinF(((SRenderView *)g_graphicsManager.m_currentView)->farClip, type->farLimit * invX);
    float nearRange = 1.0f / (type->nearFadeRange * invX);
    float farRange = 1.0f / (type->farFadeRange * invX);
    float screenWidth = (float)g_graphicsManager.m_viewWidth;
    float screenHeight = (float)g_graphicsManager.m_viewHeight;
    float gx = viewWindow.x;
    float gy = viewWindow.y;
    float half = type->maxPixelSize * 0.5f;
    float halfX = half / (gx * screenWidth);
    float halfY = half / (gy * screenHeight);
    CVec4 sizeScale;
    sizeScale.x = screenWidth / (gx * 4.0f);
    sizeScale.y = screenHeight / (gy * 4.0f);
    sizeScale.z = 0.0f;
    CVec4 scr;
    scr.x = screenWidth;
    scr.y = screenHeight;
    scr.z = 0.0f;

    int n = 0;
    unsigned int i = 0;
    if (i < (unsigned int)list->count)
    {
        do
        {
            const CParticle *seg = list->segs + i;
            // Position now, in the view; off the screen: skipped.
            float age = type->time - seg->time;
            if (age >= type->life || age <= 0.0f)
                continue;
            pos.v = (*(const CVec4 *)seg->vel * age).v;
            pos.v = Vec4Add(pos, *(const CVec4 *)seg->pos).v;
            pos.v = Vec4Add(pos, type->accel * (age * age)).v;
            pos.v = TransformPoint(proj, pos).v;
            if (pos.z <= zmin || pos.z >= zmax || pos.x <= 0.0f - halfX || pos.y <= 0.0f - halfY ||
                pos.x >= pos.z + halfX || pos.y >= pos.z + halfY)
                continue;

            // Size and colour by age (seg->size scales the size); too small, too near or too far: skipped.
            float peak = type->peakFrac * type->life;
            float size;
            CVec4 segColour;
            if (peak > age)
            {
                float fromSize = type->startSize;
                t = age / peak;
                float toSize = type->peakSize;
                size = StreakLerp(fromSize, toSize, t) * seg->size * 0.9f;
                segColour = LerpCall(type->colour[0], type->colour[1], t);
            }
            else
            {
                t = (age - peak) / (type->life - peak);
                float fromSize = type->peakSize;
                float toSize = type->endSize;
                size = StreakLerp(fromSize, toSize, t) * seg->size * 0.9f;
                segColour = LerpCall(type->colour[1], type->colour[2], t);
            }

            float inv = 1.0f / pos.z;
            CVec4 halfSize = sizeScale * (inv * size);
            float maxHalf = type->maxPixelSize * 0.435f;
            if (halfSize.x > maxHalf)
            {
                halfSize.x = maxHalf;
                halfSize.y = maxHalf;
            }
            if (type->minHalf > halfSize.x)
                continue;
            float fadeNear = (pos.z - zmin) * nearRange;
            float fadeFar = (zmax - pos.z) * farRange;
            float fade = StreakMin3(fadeNear, fadeFar, 1.0f);
            CVec4 &colour = segColour;          // ONLY-MATCHING: a reference, for `colour.w * fade` below
            if (!(fade > 0.005f))
                continue;

            pos = pos * inv;
            pos = pos * scr;
            pos.y = (float)view->raster->nOffsetY + pos.y;
            float zb = cam->zScale * inv + cam->zShift;

            // The four corners around the centre, turned and lit by the mode.
            CVec4 off[4];
            off[0].x = 0.0f - halfSize.x;
            off[0].y = 0.0f - halfSize.y;
            off[1].x = 0.0f - halfSize.x;
            off[1].y = halfSize.y;
            off[2].x = halfSize.x;
            off[2].y = halfSize.y;
            off[3].x = halfSize.x;
            off[3].y = 0.0f - halfSize.y;
            world = *(CMatrix *)((char *)&g_graphicsManager + offsetof(CGraphicsManager, m_viewMatrix));    // ONLY-MATCHING: as proj above

            __m128 rot[4];                      // corner directions (PARTICLEMODE_LIT_PER_CORNER) or lobes (PARTICLEMODE_FLICKER)
            CVec4 *cornerDirs = (CVec4 *)rot;
            CVec4 lightDir;
            switch (type->mode)
            {
            case PARTICLEMODE_PLAIN:
                StreakScale(colour, seg->midLight);
                colour.w = seg->opacity * colour.w;
                break;
            case PARTICLEMODE_SPIN:
            {
                spinAngle = seg->spin * age * 6.2831855f;
                float sn = Sin(spinAngle);
                float cs = Cos(spinAngle);
                CVec4 dir0, dir1;
                SetVec3(&dir0.x, 0.0f - sn, cs, 0.0f);
                off[0].v = (halfSize * dir0).v;
                SetVec3(&dir1.x, cs, sn, 0.0f);
                off[1].v = (halfSize * dir1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                StreakScale(colour, seg->midLight);
                colour.w = seg->opacity * colour.w;
                break;
            }
            case PARTICLEMODE_FLICKER:
            {
                spinAngle = seg->spin * age * 6.2831855f;
                float sn = Sin(spinAngle);
                float cs = Cos(spinAngle);
                CVec4 dir0, dir1;
                SetVec3(&dir0.x, 0.0f - sn, cs, 1.0f);
                cornerDirs[0].v = dir0.v;
                float sinSq = sn * sn;
                float sinSqCos = sinSq * cs;
                SetVec3(&dir1.x, cs, sinSqCos * 2.0f, 1.0f);
                cornerDirs[1].v = dir1.v;
                cornerDirs[2] = -cornerDirs[0];
                cornerDirs[3] = -cornerDirs[1];
                halfSize *= sq2;
                float lobe = (float)(cs * seg->halfLightRange * sn * 2.0);   // sin(2a). 2.0 must be a double, the sum with outer below a float
                off[0] = cornerDirs[0] * halfSize;
                off[1] = cornerDirs[1] * halfSize;
                t = lobe + seg->midLight;
                off[2] = cornerDirs[2] * halfSize;
                off[3] = cornerDirs[3] * halfSize;
                colour *= LerpCall(type->darkLight, type->sunLight, t);
                colour.w = seg->opacity * colour.w;
                break;
            }
            case PARTICLEMODE_LIT:
            {
                float qy = pos.y / screenHeight;           // must stay one statement per operation: the compiler reorders `a / b * c`
                float qx = pos.x / screenWidth;
                qy = qy * cam->viewWindowY;
                qx = qx * cam->viewWindowX;
                qy = qy * 2.0f - 1.0f;
                SetVec3(&toEye.x, qx * 2.0f - 1.0f, qy, 1.0f);
                toEye.Normalise();
                toEye = -toEye;
                lightDir = TransformDirection(world, CVec4(((const CVec4 *)type->dir)->v));
                lightDir.y = type->dirY * lightDir.y;
                lightDir.Normalise();
                t = toEye.Dot(lightDir) * seg->halfLightRange + seg->midLight;
                colour *= LerpCall(type->darkLight, type->sunLight, t);
                colour.w = seg->opacity * colour.w;
                break;
            }
            case PARTICLEMODE_LIT_SPIN:
            {
                spinAngle = seg->spin * age * 6.2831855f;
                float sn = Sin(spinAngle);
                float cs = Cos(spinAngle);
                CVec4 dir0, dir1;
                float s14 = sn * 1.4142135f;    // named: `0.0f - sn * K` folds the sign into K
                SetVec3(&dir0.x, 0.0f - s14, cs * 1.4142135f, 0.0f);
                off[0].v = (halfSize * dir0).v;
                SetVec3(&dir1.x, cs * 1.4142135f, s14, 0.0f);
                off[1].v = (halfSize * dir1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                float qy = pos.y / screenHeight;
                float qx = pos.x / screenWidth;
                qy = qy * cam->viewWindowY;
                qx = qx * cam->viewWindowX;
                qy = qy * 2.0f - 1.0f;
                SetVec3(&toEye.x, qx * 2.0f - 1.0f, qy, 1.0f);
                toEye.Normalise();
                toEye = -toEye;
                lightDir = TransformDirection(world, CVec4(((const CVec4 *)type->dir)->v));
                lightDir.y = type->dirY * lightDir.y;
                lightDir.Normalise();
                t = toEye.Dot(lightDir) * seg->halfLightRange + seg->midLight;
                colour *= LerpCall(type->darkLight, type->sunLight, t);
                colour.w = seg->opacity * colour.w;
                break;
            }
            case PARTICLEMODE_LIT_PER_CORNER:
            {
                lightDir = TransformDirection(world, CVec4(((const CVec4 *)type->dir)->v));
                lightDir.y = type->dirY * lightDir.y;
                lightDir.Normalise();
                spinAngle = seg->spin * age * 6.2831855f;
                float sn = Sin(spinAngle);
                float cs = Cos(spinAngle);
                CVec4 dir0, dir1, dir2, dir3;
                dir0.x = 0.0f - sn;
                dir0.y = cs;
                dir0.z = 1.0f;
                cornerDirs[0].v = dir0.v;
                dir1.x = cs;
                dir1.y = sn;
                dir1.z = 1.0f;
                cornerDirs[1].v = dir1.v;
                dir2.x = sn;
                dir2.y = 0.0f - cs;
                dir2.z = 1.0f;
                cornerDirs[2].v = dir2.v;
                dir3.x = 0.0f - cs;
                dir3.y = 0.0f - sn;
                dir3.z = 1.0f;
                cornerDirs[3].v = dir3.v;
                CVec4 offDir0, offDir1;
                float s14 = sn * 1.4142135f;
                SetVec3(&offDir0.x, 0.0f - s14, cs * 1.4142135f, 0.0f);
                off[0].v = (halfSize * offDir0).v;
                SetVec3(&offDir1.x, cs * 1.4142135f, s14, 0.0f);
                off[1].v = (halfSize * offDir1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                CVec4 sv;
                sv.x = type->cornerNormalXY;
                sv.y = type->cornerNormalXY;
                sv.z = type->cornerNormalZ;
                for (int k = 0; k < 4; k++)
                {
                    CVec4 tv = cornerDirs[k] * sv;
                    t = tv.Dot(lightDir) * seg->halfLightRange + seg->midLight;
                    CVec4 lit = colour * LerpCall(type->darkLight, type->sunLight, t);
                    float al = lit.w * seg->opacity * 0.5f;
                    al *= fade;
                    g_streakVerts[n + k].colour = StreakPackColour(lit.x, al, lit.y, lit.z);
                    spinAngle += 1.5707964f;
                }
                break;
            }
            default:
                break;
            }
            if (type->mode != PARTICLEMODE_LIT_PER_CORNER)
            {
                unsigned int packed = StreakPackColour(colour.x, colour.w * fade, colour.y, colour.z);
                g_streakVerts[n + 3].colour = g_streakVerts[n + 2].colour = g_streakVerts[n + 1].colour = g_streakVerts[n].colour = packed;
            }
            StreakQuadVertex(&g_streakVerts[n], (CParticleUV *)&g_streakVerts[n].u, off[0], pos, zb, 0.0f, 0.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CParticleUV *)&g_streakVerts[n].u, off[1], pos, zb, 1.0f, 0.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CParticleUV *)&g_streakVerts[n].u, off[2], pos, zb, 1.0f, 1.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CParticleUV *)&g_streakVerts[n].u, off[3], pos, zb, 0.0f, 1.0f);
            n++;
        } while (++i < (unsigned int)list->count);
        if (n > 0)
            RwXbDrawWithState(D3DPT_QUADLIST, n, (int)g_streakVerts, 0x20);
    }
    ResetTrailBlend((const CParticleType *)this);
}

// FUNCTION: 0x00035740
// Sets up a type of particle from entry `defIndex` of g_particleDefs: allocates its two rings, copies the colours (times 0.5 if
// the entry is `brighter`, else 0.25) and the shape parameters, and picks the mode of DrawList from the entry's mode and
// `spins`. The owner sets the texture.
void CParticleType::Init(int defIndex)
{
    CParticleType *streak = this;
    streak->def = &g_particleDefs[defIndex];
    streak->texture = 0;
    int count0 = streak->def->count0;
    streak->lists[0].count = count0;
    streak->lists[0].next = 0;
    streak->lists[0].life = 0.0f;
    if (count0 == 0)
        streak->lists[0].segs = 0;
    else
        streak->lists[0].segs = (CParticle *)g_onlineAlloc(count0 * (int)sizeof(CParticle), 0);
    int count1 = streak->def->count1;
    streak->lists[1].count = count1;
    streak->lists[1].next = 0;
    streak->lists[1].life = 0.0f;
    if (count1 == 0)
        streak->lists[1].segs = 0;
    else
        streak->lists[1].segs = (CParticle *)g_onlineAlloc(count1 * (int)sizeof(CParticle), 0);
    SetVec4(streak->colour[0], streak->def->colour[0][0], streak->def->colour[0][1], streak->def->colour[0][2], streak->def->colour[0][3]);
    SetVec4(streak->colour[1], streak->def->colour[1][0], streak->def->colour[1][1], streak->def->colour[1][2], streak->def->colour[1][3]);
    SetVec4(streak->colour[2], streak->def->colour[2][0], streak->def->colour[2][1], streak->def->colour[2][2], streak->def->colour[2][3]);
    float shade = 0.5f;
    if (streak->def->brighter == 0)
        shade = 0.25f;
    CVec4 scale;
    scale.x = scale.y = scale.z = shade;
    scale.w = 1.0f;
    streak->colour[0] *= scale;
    streak->colour[1] *= scale;
    streak->colour[2] *= scale;
    SetVec4(streak->sunLight, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(streak->darkLight, 1.0f, 1.0f, 1.0f, 1.0f);
    SetVec3(streak->dir, 0.0f, 0.0f, 0.0f);
    streak->minHalf = streak->def->minHalf;
    SetVec3(&streak->accel.x, 0.0f, streak->def->accelY, 0.0f);
    streak->accel.w = streak->def->f74;
    streak->time = 0.0f;
    streak->life = streak->def->life;
    streak->peakFrac = streak->def->peakFrac;
    streak->nearFadeStart = streak->def->nearFadeStart;
    streak->farLimit = streak->def->farLimit;
    streak->nearFadeRange = streak->def->nearFadeRange;
    streak->farFadeRange = streak->def->farFadeRange;
    streak->startSize = streak->def->startSize;
    streak->peakSize = streak->def->peakSize;
    streak->endSize = streak->def->endSize;
    streak->dirY = streak->def->dirY;
    streak->cornerNormalZ = streak->def->cornerNormalZ;
    streak->cornerNormalXY = Sqrt(1.0f - streak->def->cornerNormalZ * streak->def->cornerNormalZ);
    streak->maxPixelSize = streak->def->maxPixelSize;
    streak->fF4 = streak->life;
    streak->fF0 = streak->def->f78 * streak->life;
    streak->blend = streak->def->blend;
    switch (streak->def->mode) {
    case PARTICLELIGHT_NONE:
        streak->mode = streak->def->spins != 0;             // PARTICLEMODE_PLAIN or PARTICLEMODE_SPIN
        break;
    case PARTICLELIGHT_SUN:
        streak->mode = (streak->def->spins != 0) + 2;       // PARTICLEMODE_LIT or PARTICLEMODE_LIT_SPIN
        break;
    case PARTICLELIGHT_PER_CORNER:
        streak->mode = PARTICLEMODE_LIT_PER_CORNER;
        break;
    case PARTICLELIGHT_FLICKER:
        streak->mode = PARTICLEMODE_FLICKER;
        break;
    }
}

// FUNCTION: 0x00035a80
// Per frame: the light on the dark and on the light side of the particles, from the light of the place (`colour`), and the
// direction of the sun's light (`dir`, from the sun: CoronaFxDraw turns m_sunDir round), which is made flatter or steeper first.
void CParticleType::Update(const CVec4 &colour, const CVec4 &dir)
{
    CVec4 d;
    CVec4 limit;
    if (def->bright) {
        CVec4 max;
        max.x = 1.99f;
        max.y = 1.99f;
        max.z = 1.99f;
        max.w = 1.0f;
        limit = max;
    } else {
        CVec4 max;
        max.x = 1.0f;
        max.y = 1.0f;
        max.z = 1.0f;
        max.w = 1.0f;
        limit = max;
    }
    darkLight = colour * def->unlitColourScale;
    sunLight = colour * def->litColourScale;
    darkLight.w = 1.0f;
    sunLight.w = 1.0f;
    darkLight = Vec4Min(darkLight, limit);
    sunLight = Vec4Min(sunLight, limit);
    d = dir;
    d.x = dir.x;
    d.y = def->dirY * dir.y;
    d.z = dir.z;
    d.Normalise();
    this->dir[0] = d.x;
    this->dir[1] = d.y;
    this->dir[2] = d.z;
}

// FUNCTION: 0x00035c00
// Adds a particle to the first or the second ring. When the ring is full, that is when even the oldest particle is still
// alive, it adds nothing and returns false, unless `force`. `darkLight` is the brightness of the
// dark side, `lightRange` how much brighter the light side is; the others are as in CParticle (render/trails.h).
bool CParticleType::AddParticle(const CVec4 &pos, const CVec4 &velocity, float segTime, float darkLight,
                         float lightRange, float size, float opacity, float spin, bool force, bool second)
{
    CParticleRing *list = second ? &lists[1] : &lists[0];
    CParticle *seg = &list->segs[list->next];
    float *c0 = seg->vel;
    if (!force) {
        if (time - seg->time < list->life) {
            return false;
        }
    }
    CVec4 c;
    c.v = velocity.v;                   // must be copied through .v, before the position is stored
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    c0[0] = c.x;
    c0[1] = c.y;
    c0[2] = c.z;
    seg->spin = spin;
    seg->halfLightRange = lightRange * 0.5f;
    seg->midLight = darkLight + seg->halfLightRange;
    seg->size = size;
    seg->opacity = opacity;
    list->lastTime = segTime;
    if (!list->next) {
        list->next = list->count;
    }
    list->next--;
    return true;
}

// FUNCTION: 0x00035d00
// Sets the texture and the blend states for a type of particle (alpha, subtract or additive).
void SetTrailBlend(const CParticleType *trailStyle)
{
    g_rwXbStageTexture[0] = trailStyle->texture;
    switch (trailStyle->blend) {
    case TRAILBLEND_ALPHA:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case TRAILBLEND_SUBTRACT:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
        break;
    case TRAILBLEND_ADD:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    }
}

// FUNCTION: 0x00035ea0
// Back to normal alpha blending after a type that uses another; unbinds the texture.
void ResetTrailBlend(const CParticleType *style)
{
    if (style->blend != TRAILBLEND_ALPHA) {
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    }
    g_rwXbStageTexture[0] = NULL;
}

// FUNCTION: 0x00035f40
// Sets up render states and shaders for the particles and sparks: alpha blending on, alpha test configured (alpha > 2) but
// disabled, no z-write, dither on. crashing: the player of the view is, so the second rings are drawn too; lookingBack: the
// camera does, so the types without drawLookingBack (the exhaust) are not drawn.
void BeginTrails(bool crashing, bool lookingBack)
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    RwXbSetRenderState(D3DRS_ALPHAREF, 2);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_DITHERENABLE, TRUE);
    RwXbSetVertexShader(g_graphicsManager.m_trailVS);
    RwXbSetPixelShader(g_graphicsManager.m_trailPS);
    g_trailsCrashing = crashing;
    g_trailsLookingBack = lookingBack;
}

// FUNCTION: 0x00036070
// Ends that pass: disables texture stage 0 and restores default wrap, depth, blend and dither states.
void EndTrails()
{
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_DITHERENABLE, FALSE);
}

// FUNCTION: 0x00036220
// Sits between the trail functions but belongs to the per-player flow objects (callers 0x45E6C,
// 0x168416-0x16924D, 0x17A042); its owning file is unknown.
bool CB3PlayerCameraManager::TestFlag(int bit) const
{
    return (m_flags & ((unsigned __int64)1 << bit)) != 0;
}

static inline CVec4 ToVec4(float x, float y, float z, float w)
{
    CVec4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}
// ==== end of data ====
