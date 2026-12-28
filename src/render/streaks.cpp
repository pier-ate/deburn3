// The particles of the effects: CStreak, one type of smoke, fire, dust, glass or debris, drawn as quads that face the camera,
// and the storage of the flying sparks (CTrail, CTrailPool; lensflare.cpp draws them). render/trails.h says what the misleading
// names mean; the settings of the types are in lensflare.cpp (g_streakDefs, g_trailDefs).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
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

// The online library's allocator hook (cg1/lobbyclient.h), also used for the trail memory.
extern void *(*g_onlineAlloc)(int size, int flags);   // 0x007593D4

// FUNCTION: 0x000340e0 ?LerpCall@@YA?AUCVec4@@ABU1@0M@Z
// The body is in core/vec4.h: linear interpolation between two vectors. The game calls this copy at 19 places and expands
// Lerp in place at the others, so both names must stay.
HEADER_INLINE(CVec4 LerpCall(const CVec4 &a, const CVec4 &b, float t))


bool g_trailsPassB;                     // 0x0045D190
bool g_trailsPassA;                     // 0x0045D191

// Field view of a CStreak for Init (the header keeps the tail as padding); offsets checked below.
struct CStreakView
{
    CStreakList      lists[2];          // +0x00, +0x1C
    void            *texture;           // +0x38
    const CStreakDef *def;              // +0x3C
    CVec4            colour[3];         // +0x40
    CVec4            one;               // +0x70 ColourA: light on the dark side; 1 only until the first Update
    CVec4            zero;              // +0x80 ColourB: light on the side in the sun
    float            dir[3];            // +0x90 the direction to the sun
    float            minHalf;               // +0x9C
    float            accelX;               // +0xA0
    float            accelY;               // +0xA4
    float            accelZ;               // +0xA8
    float            accelW;               // +0xAC
    int              mode;              // +0xB0
    float            life;               // +0xB4
    float            peakFrac;               // +0xB8
    float            time;              // +0xBC
    float            nearFadeRange, farFadeRange, nearFadeStart, farLimit, maxPixelSize, startSize, peakSize, endSize;   // +0xC0..+0xDC
    float            cornerNormalZ, cornerNormalXY;          // +0xE0, +0xE4
    float            dirY;               // +0xE8
    char             _padEC[0xF0 - 0xEC];
    float            fF0;               // +0xF0
    float            fF4;               // +0xF4
    int              blend;             // +0xF8
};
typedef char CheckOfs_CStreakView[(offsetof(CStreakView, def) == 0x3C && offsetof(CStreakView, one) == 0x70 && offsetof(CStreakView, mode) == 0xB0 && offsetof(CStreakView, blend) == 0xF8) ? 1 : -1];

static inline CVec4 ToVec4(float x, float y, float z, float w);     // defined above CTrail::Init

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

// ---- CStreak::DrawList (0x34130) ----------------------------------------------------------------
// One camera-facing quad per live particle of a ring, drawn as a quad list through RenderWare.
// Xbox specific: vertex shader constants 0x61/0x62 (D3DDevice_SetVertexShaderConstant1) and the
// pre-transformed vertex format (x, y, z, 1/w, diffuse, u, v) that RwXbDrawWithState draws.
// The views below hold only the fields that this function reads.
struct CStreakDrawView                  // the CStreak (this)
{
    char   _pad00[0x40];
    CVec4  colour[3];                   // +0x40 colours at the start, the peak and the end of a particle's life
    CVec4  one;                         // +0x70 light on the dark side (CStreakView)
    CVec4  zero;                        // +0x80 light on the side in the sun
    float  dir[3];                      // +0x90 (a 16-byte CVec4 with minHalf)
    float  minHalf;                     // +0x9C smallest half size that is still drawn
    CVec4  accel;                       // +0xA0 half the acceleration of a particle: rise or fall, and the wind
    int    mode;                        // +0xB0 0..5
    float  life;                        // +0xB4
    float  peakFrac;                    // +0xB8 fraction of the life where the colour reaches key 1
    float  time;                        // +0xBC
    float  nearFadeRange, farFadeRange, nearFadeStart, farLimit, maxPixelSize, startSize, peakSize, endSize, cornerNormalZ, cornerNormalXY, dirY;   // +0xC0..+0xE8
};
typedef char CheckOfs_CStreakDrawView[(offsetof(CStreakDrawView, one) == 0x70 && offsetof(CStreakDrawView, accel) == 0xA0 && offsetof(CStreakDrawView, life) == 0xB4 && offsetof(CStreakDrawView, dirY) == 0xE8) ? 1 : -1];

struct CStreakRwCameraView              // RwCamera fields read here
{
    char  _pad00[0x68];
    float viewWindowX, viewWindowY;     // +0x68
    char  _pad70[0x8C - 0x70];
    float zScale, zShift;               // +0x8C
};
struct CStreakRowObject { char _pad[0x1E]; short yOffset; };
struct CStreakViewCameraView            // CViewCamera (g_graphicsManager.m_currentView, 0x4D6520) fields read here
{
    char                  _pad00[0x50];
    float                 invWindowX, invWindowY;       // +0x50
    CStreakRwCameraView  *camera;                       // +0x58
    char                  _pad5C[4];
    CStreakRowObject     *rowObject;                    // +0x60
    char                  _pad64[0x84 - 0x64];
    float                 nearClip, farClip;            // +0x84
};
class CViewCamera;

// One vertex of the streak quads (0x20 bytes, drawn by RwXbDrawWithState).
struct CStreakVertex
{
    float        x, y, z, w;            // +0x00 (w = 1)
    unsigned int colour;                // +0x10
    float        u, v;                  // +0x14
    float        _pad1C;
    CStreakVertex() {}                  // must stay: it decides where g_streakVerts lies in memory
};
struct CStreakUV { float u, v; };       // the vertex's texture coordinates as a pair (CVec2 is 8-aligned, +0x14 is not)
// DrawList puts four vertices per segment here without checking for a limit; a list of g_streakDefs holds up to 540 segments.
// The array ends at 0x549230, where this file's constants begin: room for exactly 3,580 segments.
CStreakVertex g_streakVerts[3580 * 4];  // 0x004D9430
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
static __forceinline void StreakQuadVertex(CStreakVertex *vtx, CStreakUV *uv, const CVec4 &off, const CVec4 &pos, float z, float u, float v)
{
    vtx->x = off.x + pos.x;
    vtx->y = off.y + pos.y;
    vtx->z = z;
    vtx->w = 1.0f;
    CStreakUV t;                        // float stores, then a dword copy into the vertex (0x3F4..0x3F8)
    t.u = u;
    t.v = v;
    CStreakUV *dst = uv;
    *dst = t;
}

// (a + (b - a) * t). ONLY-MATCHING: in one expression; core/maths.h's LerpF has two statements, which changes DrawList.
static __forceinline float StreakLerp(float a, float b, float t)
{
    return (b - a) * t + a;
}

// FUNCTION: 0x00034130
// Draws one ring of a type of particle: every live one moves on with its velocity and the type's acceleration, is projected to
// the screen, sized and coloured by its age, faded near the clip planes and turned into one quad. The mode decides how the quad
// is shaped and lit: 0 plain, 1 spinning, 2 lit by the angle to the sun, 3 = 1 + 2, 4 spinning with a light per corner, so
// that it looks round, 5 flickering.
void CStreak::DrawList(CStreakList *list)
{
    CStreakDrawView *s = (CStreakDrawView *)this;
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
    SetTrailBlend((const CStreak *)this);
    RwXbFlushRenderStates();

    CMatrix proj;
    CMatrix world;
    CVec4 q, pos;                       // q, pos, t and a must be declared here, once for all modes
    float t, a;                         // t: third LerpCall argument of every arm; a: spin angle of the four spinning modes
    CStreakViewCameraView *view = (CStreakViewCameraView *)g_graphicsManager.m_currentView;
    CStreakRwCameraView *cam = view->camera;
    // m_texProjMatrix. ONLY-MATCHING: by its offset (the member's name turns a product further down round), and an assignment, not
    // an initialiser (world too).
    proj = *(CMatrix *)((char *)&g_graphicsManager + 0x620);
    CVec2 g = *(const CVec2 *)&g_graphicsManager.m_viewWindowX;
    CVec2 inv2 = *(const CVec2 *)&view->invWindowX;
    float invX = inv2.x;
    float zmin = MaxF(view->nearClip, s->nearFadeStart * invX * 1.25f);
    float zmax = MinF(((CStreakViewCameraView *)g_graphicsManager.m_currentView)->farClip, s->farLimit * invX);
    float nearRange = 1.0f / (s->nearFadeRange * invX);
    float farRange = 1.0f / (s->farFadeRange * invX);
    float W = (float)g_graphicsManager.m_viewWidth;
    float H = (float)g_graphicsManager.m_viewHeight;
    float gx = g.x;
    float gy = g.y;
    float half = s->maxPixelSize * 0.5f;
    float halfX = half / (gx * W);
    float halfY = half / (gy * H);
    CVec4 sizeScale;
    sizeScale.x = W / (gx * 4.0f);
    sizeScale.y = H / (gy * 4.0f);
    sizeScale.z = 0.0f;
    CVec4 scr;
    scr.x = W;
    scr.y = H;
    scr.z = 0.0f;

    int n = 0;
    unsigned int i = 0;
    if (i < (unsigned int)list->count)
    {
        do
        {
            const CStreakSegment *seg = list->segs + i;
            // Position now (seg->colour is the velocity), in the view; off the screen: skipped.
            float age = s->time - seg->time;
            if (age >= s->life || age <= 0.0f)
                continue;
            pos.v = (*(const CVec4 *)seg->colour * age).v;
            pos.v = Vec4Add(pos, *(const CVec4 *)seg->pos).v;
            pos.v = Vec4Add(pos, s->accel * (age * age)).v;
            pos.v = TransformPoint(proj, pos).v;
            if (pos.z <= zmin || pos.z >= zmax || pos.x <= 0.0f - halfX || pos.y <= 0.0f - halfY ||
                pos.x >= pos.z + halfX || pos.y >= pos.z + halfY)
                continue;

            // Size and colour by age (seg->u scales the size); too small, too near or too far: skipped.
            float peak = s->peakFrac * s->life;
            float size;
            CVec4 segColour;
            if (peak > age)
            {
                float k0 = s->startSize;
                t = age / peak;
                float k1 = s->peakSize;
                size = StreakLerp(k0, k1, t) * seg->u * 0.9f;
                segColour = LerpCall(s->colour[0], s->colour[1], t);
            }
            else
            {
                t = (age - peak) / (s->life - peak);
                float k0 = s->peakSize;
                float k1 = s->endSize;
                size = StreakLerp(k0, k1, t) * seg->u * 0.9f;
                segColour = LerpCall(s->colour[1], s->colour[2], t);
            }

            float inv = 1.0f / pos.z;
            CVec4 sz = sizeScale * (inv * size);
            float maxHalf = s->maxPixelSize * 0.435f;
            if (sz.x > maxHalf)
            {
                sz.x = maxHalf;
                sz.y = maxHalf;
            }
            if (s->minHalf > sz.x)
                continue;
            float fadeNear = (pos.z - zmin) * nearRange;
            float fadeFar = (zmax - pos.z) * farRange;
            float fade = StreakMin3(fadeNear, fadeFar, 1.0f);
            CVec4 &colour = segColour;          // ONLY-MATCHING: a reference, for `colour.w * fade` below
            if (!(fade > 0.005f))
                continue;

            pos = pos * inv;
            pos = pos * scr;
            pos.y = (float)view->rowObject->yOffset + pos.y;
            float zb = cam->zScale * inv + cam->zShift;

            // The four corners around the centre, turned and lit by the mode.
            CVec4 off[4];
            off[0].x = 0.0f - sz.x;
            off[0].y = 0.0f - sz.y;
            off[1].x = 0.0f - sz.x;
            off[1].y = sz.y;
            off[2].x = sz.x;
            off[2].y = sz.y;
            off[3].x = sz.x;
            off[3].y = 0.0f - sz.y;
            world = *(CMatrix *)((char *)&g_graphicsManager + 0x500);   // m_viewMatrix; ONLY-MATCHING: as proj above

            __m128 rot[4];                      // corner directions of case 4 / lobes of case 5
            CVec4 *r = (CVec4 *)rot;
            CVec4 v;
            switch (s->mode)
            {
            case 0:
                StreakScale(colour, seg->outer);
                colour.w = seg->v * colour.w;
                break;
            case 1:
            {
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1;
                SetVec3(&u0.x, 0.0f - sn, cs, 0.0f);
                off[0].v = (sz * u0).v;
                SetVec3(&u1.x, cs, sn, 0.0f);
                off[1].v = (sz * u1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                StreakScale(colour, seg->outer);
                colour.w = seg->v * colour.w;
                break;
            }
            case 5:
            {
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1;
                SetVec3(&u0.x, 0.0f - sn, cs, 1.0f);
                r[0].v = u0.v;
                float s2 = sn * sn;
                float s2c = s2 * cs;
                SetVec3(&u1.x, cs, s2c * 2.0f, 1.0f);
                r[1].v = u1.v;
                r[2] = -r[0];
                r[3] = -r[1];
                sz *= sq2;
                float lobe = (float)(cs * seg->inner * sn * 2.0);   // sin(2a). 2.0 must be a double, the sum with outer below a float
                off[0] = r[0] * sz;
                off[1] = r[1] * sz;
                t = lobe + seg->outer;
                off[2] = r[2] * sz;
                off[3] = r[3] * sz;
                colour *= LerpCall(s->one, s->zero, t);
                colour.w = seg->v * colour.w;
                break;
            }
            case 2:
            {
                float qy = pos.y / H;           // must stay one statement per operation: the compiler reorders `a / b * c`
                float qx = pos.x / W;
                qy = qy * cam->viewWindowY;
                qx = qx * cam->viewWindowX;
                qy = qy * 2.0f - 1.0f;
                SetVec3(&q.x, qx * 2.0f - 1.0f, qy, 1.0f);
                q.Normalise();
                q = -q;
                v = TransformDirection(world, CVec4(((const CVec4 *)s->dir)->v));
                v.y = s->dirY * v.y;
                v.Normalise();
                t = q.Dot(v) * seg->inner + seg->outer;
                colour *= LerpCall(s->one, s->zero, t);
                colour.w = seg->v * colour.w;
                break;
            }
            case 3:
            {
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1;
                float s14 = sn * 1.4142135f;    // named: `0.0f - sn * K` folds the sign into K
                SetVec3(&u0.x, 0.0f - s14, cs * 1.4142135f, 0.0f);
                off[0].v = (sz * u0).v;
                SetVec3(&u1.x, cs * 1.4142135f, s14, 0.0f);
                off[1].v = (sz * u1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                float qy = pos.y / H;
                float qx = pos.x / W;
                qy = qy * cam->viewWindowY;
                qx = qx * cam->viewWindowX;
                qy = qy * 2.0f - 1.0f;
                SetVec3(&q.x, qx * 2.0f - 1.0f, qy, 1.0f);
                q.Normalise();
                q = -q;
                v = TransformDirection(world, CVec4(((const CVec4 *)s->dir)->v));
                v.y = s->dirY * v.y;
                v.Normalise();
                t = q.Dot(v) * seg->inner + seg->outer;
                colour *= LerpCall(s->one, s->zero, t);
                colour.w = seg->v * colour.w;
                break;
            }
            case 4:
            {
                v = TransformDirection(world, CVec4(((const CVec4 *)s->dir)->v));
                v.y = s->dirY * v.y;
                v.Normalise();
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1, u2, u3;
                u0.x = 0.0f - sn;
                u0.y = cs;
                u0.z = 1.0f;
                r[0].v = u0.v;
                u1.x = cs;
                u1.y = sn;
                u1.z = 1.0f;
                r[1].v = u1.v;
                u2.x = sn;
                u2.y = 0.0f - cs;
                u2.z = 1.0f;
                r[2].v = u2.v;
                u3.x = 0.0f - cs;
                u3.y = 0.0f - sn;
                u3.z = 1.0f;
                r[3].v = u3.v;
                CVec4 d0, d1;
                float s14 = sn * 1.4142135f;
                SetVec3(&d0.x, 0.0f - s14, cs * 1.4142135f, 0.0f);
                off[0].v = (sz * d0).v;
                SetVec3(&d1.x, cs * 1.4142135f, s14, 0.0f);
                off[1].v = (sz * d1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                CVec4 sv;
                sv.x = s->cornerNormalXY;
                sv.y = s->cornerNormalXY;
                sv.z = s->cornerNormalZ;
                for (int k = 0; k < 4; k++)
                {
                    CVec4 tv = r[k] * sv;
                    t = tv.Dot(v) * seg->inner + seg->outer;
                    CVec4 lit = colour * LerpCall(s->one, s->zero, t);
                    float al = lit.w * seg->v * 0.5f;
                    al *= fade;
                    g_streakVerts[n + k].colour = StreakPackColour(lit.x, al, lit.y, lit.z);
                    a += 1.5707964f;
                }
                break;
            }
            default:
                break;
            }
            if (s->mode != 4)
            {
                unsigned int c = StreakPackColour(colour.x, colour.w * fade, colour.y, colour.z);
                g_streakVerts[n + 3].colour = g_streakVerts[n + 2].colour = g_streakVerts[n + 1].colour = g_streakVerts[n].colour = c;
            }
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[0], pos, zb, 0.0f, 0.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[1], pos, zb, 1.0f, 0.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[2], pos, zb, 1.0f, 1.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[3], pos, zb, 0.0f, 1.0f);
            n++;
        } while (++i < (unsigned int)list->count);
        if (n > 0)
            RwXbDrawWithState(8, n, (int)g_streakVerts, 0x20);
    }
    ResetTrailBlend((const CStreak *)this);
}

// FUNCTION: 0x00035740
// Sets up a type of particle from entry `defIndex` of g_streakDefs: allocates its two rings, copies the colours (times 0.5 if
// the entry is `brighter`, else 0.25) and the shape parameters, and picks the mode of DrawList from the entry's mode and
// `spins`. The owner sets the texture.
void CStreak::Init(int defIndex)
{
    CStreakView *streak = (CStreakView *)this;
    streak->def = &g_streakDefs[defIndex];
    streak->texture = 0;
    int count0 = streak->def->count0;
    streak->lists[0].count = count0;
    streak->lists[0].next = 0;
    streak->lists[0].interval = 0.0f;
    if (count0 == 0)
        streak->lists[0].segs = 0;
    else
        streak->lists[0].segs = (CStreakSegment *)g_onlineAlloc(count0 * (int)sizeof(CStreakSegment), 0);
    int count1 = streak->def->count1;
    streak->lists[1].count = count1;
    streak->lists[1].next = 0;
    streak->lists[1].interval = 0.0f;
    if (count1 == 0)
        streak->lists[1].segs = 0;
    else
        streak->lists[1].segs = (CStreakSegment *)g_onlineAlloc(count1 * (int)sizeof(CStreakSegment), 0);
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
    SetVec4(streak->zero, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(streak->one, 1.0f, 1.0f, 1.0f, 1.0f);
    SetVec3(streak->dir, 0.0f, 0.0f, 0.0f);
    streak->minHalf = streak->def->minHalf;
    SetVec3(&streak->accelX, 0.0f, streak->def->accelY, 0.0f);
    streak->accelW = streak->def->f74;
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
    case 0:
        streak->mode = streak->def->spins != 0;
        break;
    case 1:
        streak->mode = (streak->def->spins != 0) + 2;
        break;
    case 2:
        streak->mode = 4;
        break;
    case 3:
        streak->mode = 5;
        break;
    }
}

// FUNCTION: 0x00035a80
// Per frame: the light on the dark and on the light side of the particles, from the light of the place (`colour`), and the
// direction to the sun (`dir`), which is made flatter or steeper first.
void CStreak::Update(const CVec4 &colour, const CVec4 &dir)
{
    CVec4 d;
    CVec4 limit;
    if (Style()->bright) {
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
    ColourA() = colour * Style()->scaleA;
    ColourB() = colour * Style()->scaleB;
    ColourA().w = 1.0f;
    ColourB().w = 1.0f;
    ColourA() = Vec4Min(ColourA(), limit);
    ColourB() = Vec4Min(ColourB(), limit);
    d = dir;
    d.x = dir.x;
    d.y = Style()->dirY * dir.y;
    d.z = dir.z;
    d.Normalise();
    Dir()[0] = d.x;
    Dir()[1] = d.y;
    Dir()[2] = d.z;
}

// FUNCTION: 0x00035c00
// Adds a particle to the first or the second ring. When the ring is full, that is when even the oldest particle is still
// alive, it adds nothing and returns false, unless `force`. The parameters have the misleading names of CStreakSegment
// (render/trails.h): colour = velocity, inner and width = brightness, u = size, v = opacity, alpha = spin.
bool CStreak::AddSegment(const CVec4 &pos, const CVec4 &colour, float segTime, float inner,
                         float width, float u, float v, float alpha, bool force, bool second)
{
    CStreakList *list = second ? &lists[1] : &lists[0];
    CStreakSegment *seg = &list->segs[list->next];
    float *c0 = seg->colour;
    if (!force) {
        if (time - seg->time < list->interval) {
            return false;
        }
    }
    CVec4 c;
    c.v = colour.v;                     // must be copied through .v, before the position is stored
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    c0[0] = c.x;
    c0[1] = c.y;
    c0[2] = c.z;
    seg->alpha = alpha;
    seg->inner = width * 0.5f;
    seg->outer = inner + seg->inner;
    seg->u = u;
    seg->v = v;
    list->lastTime = segTime;
    if (!list->next) {
        list->next = list->count;
    }
    list->next--;
    return true;
}

// FUNCTION: 0x00035d00
// Sets the texture and the blend states for a type of particle (alpha, subtract or additive).
void SetTrailBlend(const CStreak *trailStyle)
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
void ResetTrailBlend(const CStreak *style)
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
// disabled, no z-write, dither on. passB: the player of the view is crashing, so the second rings are drawn too; passA: the
// camera looks back, so the types without f5D (the exhaust) are not drawn.
void BeginTrails(bool passB, bool passA)
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    RwXbSetRenderState(D3DRS_ALPHAREF, 2);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_DITHERENABLE, TRUE);
    RwXbSetVertexShader(g_graphicsManager.m_trailVS);
    RwXbSetPixelShader(g_graphicsManager.m_trailPS);
    g_trailsPassB = passB;
    g_trailsPassA = passA;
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

// The trail memory's bump allocator (16-byte aligned start), inlined four times into CTrailPool::Init.
// It must work on the global itself, not on a local cursor.
static __forceinline CTrailGroup *AllocTrailGroups(int bytes)
{
    g_trailMemoryUsed = (g_trailMemoryUsed + 15) & ~15;
    CTrailGroup *groups = (CTrailGroup *)(g_trailMemory + g_trailMemoryUsed);
    g_trailMemoryUsed += bytes;
    return groups;
}

// FUNCTION: 0x00036250
// Splits the type's budget of sparks over the four rings, in proportion to how long each ring's sparks live (rounded up to
// whole groups), and carves each ring's groups out of the shared trail memory, 16-byte aligned. The four rings must stay written out: a loop is
// not unrolled.
void CTrailPool::Init(bool big, const CTrailDef *def)
{
    float points = big ? (0.6666667f * def->pointsBig) : def->points;
    if (1.0f > points) {
        current = -1;
        memset(ring, 0, sizeof (ring));
        return;
    }
    float total = def->life[3];
    total += def->life[1];
    total += def->life[0];
    total += def->life[2];
    float scale = points / total;
    ring[0].count = ((int)(def->life[0] * scale) + 3) & ~3;
    ring[1].count = ((int)(def->life[1] * scale) + 3) & ~3;
    ring[2].count = ((int)(scale * def->life[2]) + 3) & ~3;
    ring[3].count = ((int)(def->life[3] * scale) + 3) & ~3;
    ring[0].groups = AllocTrailGroups(ring[0].count / 4 * sizeof (CTrailGroup));
    ring[1].groups = AllocTrailGroups(ring[1].count / 4 * sizeof (CTrailGroup));
    ring[2].groups = AllocTrailGroups(ring[2].count / 4 * sizeof (CTrailGroup));
    ring[3].groups = AllocTrailGroups(ring[3].count / 4 * sizeof (CTrailGroup));
    ring[0].life = def->life[0];
    ring[1].life = def->life[1];
    ring[2].life = def->life[2];
    ring[3].life = def->life[3];
}

// FUNCTION: 0x000363c0
// Marks every point unused and rewinds the rings.
void CTrailPool::Clear()
{
    for (int r = 0; r < 4; r++) {
        for (int g = 0; g < ring[r].count / 4; g++) {
            ring[r].groups[g].time[0] = -9999.0f;
            ring[r].groups[g].time[1] = -9999.0f;
            ring[r].groups[g].time[2] = -9999.0f;
            ring[r].groups[g].time[3] = -9999.0f;
        }
        ring[r].next = 0;
    }
    current = 0;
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

// FUNCTION: 0x00036450
// Sets up a type of spark from entry `trailType` of g_trailDefs: its two pools and its colours, scaled from 1 to 128.
void CTrail::Init(int trailType)
{
    def = &g_trailDefs[trailType];
    pools[0].Init(false, def);
    pools[1].Init(true, def);
    colour[0] = ToVec4(def->colour[0][0], def->colour[0][1], def->colour[0][2], def->colour[0][3]) * k128;
    colour[1] = ToVec4(def->colour[1][0], def->colour[1][1], def->colour[1][2], def->colour[1][3]) * k128;
    colour[2] = ToVec4(def->colour[2][0], def->colour[2][1], def->colour[2][2], def->colour[2][3]) * k128;
    colour[3] = ToVec4(def->colour[3][0], def->colour[3][1], def->colour[3][2], def->colour[3][3]) * k128;
}

static __forceinline void SetPointVec(CVec4 *out, float x, float y, float z, float w)
{
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}

// FUNCTION: 0x000365d0
// Adds one spark to the next ring of the normal or big pool. A spark that would hit the
// ground (`height` above it, falling under the def's gravity) within the ring's lifetime gets its
// bounce worked out now: w of the position holds the height at the bounce and w of the velocity
// the damped vertical speed after it. Otherwise both w hold the plain y values.
void CTrail::AddPoint(const CVec4 &pos, const CVec4 &vel, float height, float time, bool big)
{
    // These pins must stay for a caller, FxSpawnImpact 0x182920, not for this function.
    CONV_STACK_THIS();
    CONV_STACK_ASM(pos);
    CONV_STACK_ASM(vel);
    CTrailPool *pool;
    if (big)
        pool = &pools[1];
    else
        pool = &pools[0];
    CTrailRing *ring = &pool->ring[pool->current];
    int index = ring->next;
    CTrailGroup *group = &ring->groups[index / 4];
    int slot = index & 3;
    CTrailPoint *point = &group->points[slot];
    ring->next = ++index;
    if (index == ring->count)
        ring->next = 0;
    // ONLY-MATCHING: four equal arms. The compares give no instructions, but decide which registers pool, pos and slot get.
    if ((int)pool > slot) {
        if ((int)pool > (int)group)
            pool->current = (pool->current + 1) & 3;
        else
            pool->current = (pool->current + 1) & 3;
    } else if (slot > (int)group)
        pool->current = (pool->current + 1) & 3;
    else
        pool->current = (pool->current + 1) & 3;
    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - height * (def->gravity * 2.0f);
    if (!(disc <= 0.0f)) {
        float vEnd = ring->life * def->gravity + vy;
        if (!(disc >= vEnd * vEnd)) {
            float t = (Sqrt(disc) + vy) * (-1.0f / def->gravity);
            float dv = def->gravity * t;
            float bounce = 0.0f - (dv + vy) * def->drag - dv;
            float pz = pos.z;           // must stand before py, and pos.y must be read again below
            float py = pos.y;
            SetPointVec(&point->pos, pos.x, py, pz, (pos.y - height) - bounce * t - t * (t * (def->gravity * 0.5f)));
            SetPointVec(&point->vel, vel.x, vel.y, vel.z, bounce);
            ring->lastTime = group->time[slot] = time;
            return;
        }
    }
    SetPointVec(&point->pos, pos.x, pos.y, pos.z, pos.y);
    SetPointVec(&point->vel, vel.x, vel.y, vel.z, vel.y);
    ring->lastTime = group->time[slot] = time;
}

// A ring's share of a pool's points, rounded up to whole groups of four.
static inline int RingPoints(float life, float scale)
{
    return ((int)(life * scale) + 3) & ~3;
}

// FUNCTION: 0x000380d0
// Allocates 0x6C0 bytes for every spark that the types of g_trailDefs can have (counted as CTrailPool::Init does). What the
// 0x6C0 bytes are for is not known; 0x24 bytes is a quarter of a CTrailGroup.
void AllocTrailMemory()
{
    int totalPoints = 0;
    float bigPoolScale = kTwoThirds;    // 2/3 (0x386EF4). Must stay a named constant, not a literal
    for (int defIndex = 0; defIndex < kNumTrailDefs; defIndex++) {
        const CTrailDef *def = &g_trailDefs[defIndex];
        float invLifeSum = 1.0f / (def->life[3] + def->life[2] + def->life[1] + def->life[0]);
        if (def->points) {
            float pointsPerLife = def->points * invLifeSum;
            totalPoints += RingPoints(def->life[0], pointsPerLife) + RingPoints(def->life[1], pointsPerLife)
                         + RingPoints(def->life[2], pointsPerLife) + RingPoints(def->life[3], pointsPerLife);
        }
        if (def->pointsBig) {
            float pointsPerLife = (def->pointsBig * bigPoolScale) * invLifeSum;
            totalPoints += RingPoints(def->life[0], pointsPerLife) + RingPoints(def->life[1], pointsPerLife)
                         + RingPoints(def->life[2], pointsPerLife) + RingPoints(def->life[3], pointsPerLife);
        }
    }
    g_trailBuffer = g_onlineAlloc(totalPoints * 0x6C0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
void *g_trailBuffer;                                    // 0x0045D194
char g_trailMemory[0x1AC00];                             // 0x0047A270 (as large as g_trailMemorySize says)
// ==== end of data ====
