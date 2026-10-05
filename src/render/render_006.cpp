// render_006 (config/tu_split.csv, 0x32930-0x340E0): lens flare quad set-up and drawing.
// 0x32930, 0x32DC0 and 0x33270 are not decompiled yet.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/matrix.h"
#include <xtl.h>
#include "core/conv.h"
#include "rw/rwcore.h"
#include "render/flare.h"
#include "render/graphicsmgr.h"

extern CTexDict *g_hudTextures;         // 0x004D1FE0 (declared in hud/hudwidget.h)

struct CFlareUV { float u, v; };

// FUNCTION: 0x00032930 (NONMATCHING structure right (cofactors, sign vectors, det/IsNearZero, operator*=(float), operator-) but schedule/regs differ: game loads b.z,c.y,c.z,b.y into regs right after the row copies, ours reloads from memory and puts a/b/c at other slots; tried: row copy order, sp/sn first, float locals, inv first)
// In-place inverse of an affine matrix (rows 0-2 by adjugate / determinant, row 3 = -(t * R^-1)); `this` in EAX.
void MatrixInverse(CMatrix *m)
{
    CVec4 a = m->row[0];
    CVec4 b = m->row[1];
    CVec4 c = m->row[2];
    CVec4 sp, sn;
    sp.x = 1.0f; sp.y = -1.0f; sp.z = 1.0f;
    sn.x = -1.0f; sn.y = 1.0f; sn.z = -1.0f;
    float inv = 1.0f;

    m->row[0].x = c.z * b.y - c.y * b.z;
    m->row[0].y = a.y * c.z - a.z * c.y;
    m->row[0].z = a.y * b.z - a.z * b.y;
    m->row[0] *= sp;
    float det = m->row[0].y * b.x + m->row[0].z * c.x + a.x * m->row[0].x;
    if (!IsNearZero(det))
        inv = 1.0f / det;
    m->row[0] *= inv;

    m->row[1].x = c.z * b.x - b.z * c.x;
    m->row[1].y = c.z * a.x - a.z * c.x;
    m->row[1].z = b.z * a.x - a.z * b.x;
    m->row[1] *= sn;
    m->row[1] *= inv;

    m->row[2].x = c.y * b.x - b.y * c.x;
    m->row[2].y = c.y * a.x - a.y * c.x;
    m->row[2].z = b.y * a.x - a.y * b.x;
    m->row[2] *= sp;
    m->row[2] *= inv;

    CVec4 r = m->row[0] * m->row[3].x;
    r += m->row[1] * m->row[3].y;
    r += m->row[2] * m->row[3].z;
    m->row[3] = -r;
}

// FUNCTION: 0x00032c40 (NONMATCHING: the game hoists the three rows into xmm4-6 (loaded via ESI=m) and has an AE EBP frame (push esi/edi, no `and esp`), computes x then y then z; ours reorders z first and realigns with `and esp,-16`; tried: named __m128 rows, single expression, dependent chain, CONV_ALIGN_NEED, CONV_STACK on all four)
void TransformVec3Array(const CVec4 *m, CVec4 *dst, const CVec4 *src, int n)
{
    CONV_STACK(m);
    CONV_STACK(dst);
    CONV_STACK(src);
    CONV_STACK(n);
    __m128 r0 = m[0].v;
    __m128 r1 = m[1].v;
    __m128 r2 = m[2].v;
    do
    {
        __m128 t = _mm_mul_ps(_mm_load1_ps(&src->x), r0);
        t = _mm_add_ps(t, _mm_mul_ps(_mm_load1_ps(&src->y), r1));
        t = _mm_add_ps(t, _mm_mul_ps(_mm_load1_ps(&src->z), r2));
        dst->v = t;
        dst++;
        src++;
    } while (--n);
}

// FUNCTION: 0x00032ca0
// The zero stores come first: a zero use in the entry stretch pulls the zero register (EAX) over the whole body, so the CVec2 round trips use ECX/EDX.
void InitFlareQuad()
{
    g_flareTex = 0;
    g_flareArg = 0;
    { CVec2 t = CVec2(0.0f, 0.0f); *(CFlareUV *)&g_flareVerts[0].u = *(CFlareUV *)&t; }
    { CVec2 t = CVec2(1.0f, 0.0f); *(CFlareUV *)&g_flareVerts[1].u = *(CFlareUV *)&t; }
    { CVec2 t = CVec2(1.0f, 1.0f); *(CFlareUV *)&g_flareVerts[2].u = *(CFlareUV *)&t; }
    { CVec2 t = CVec2(0.0f, 1.0f); *(CFlareUV *)&g_flareVerts[3].u = *(CFlareUV *)&t; }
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

// TODO 0x00033130 FlushFlareA (not attempted: 0x607 bytes, out of batch budget; see build/reports/p31_rend.txt for the data/callee map)

// 0x00033F20: queues the flare-B render states and draws the four corner vertices.
extern int g_rsCount;                   // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// The 4 vertices drawn by FlushFlareB (0x4D9198, stride 0x18); g_flareCorners is a view of their u, v.
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; };
extern CFlareQuadVertex g_flareQuad[4];  // 0x004D9198

// Flare globals written by 0x32DC0 (placeholder names; defined by the harness driver / datadefs).
extern bool  g_flareBehind;             // 0x0045D168 (the sun is behind the camera)
extern float g_flareSizeX;              // 0x0045D16C
extern int   g_flareWidth;              // 0x0045D12C
extern int   g_flareHeight;             // 0x0045D130
extern float g_flareSizeY;              // 0x0045D134
extern float g_flareAspect;             // 0x0045D178
extern float g_flareInvFov;             // 0x0045D17C
extern float g_flareScreenW;            // 0x004D9200
extern float g_flareScreenH;            // 0x004D9204
extern CVec4 g_flareSunA;               // 0x004D9220
extern CVec4 g_flareSunB;               // 0x004D9300
extern float g_flareProjX;              // 0x004D9408
extern float g_flareProjY;              // 0x004D940C

static inline int   GmInt(int off)   { return *(int *)((char *)&g_graphicsManager + off); }
static inline float GmFloat(int off) { return *(float *)((char *)&g_graphicsManager + off); }
static __forceinline void SetFlareXYZ(CFlareQuadVertex &q, const CVec4 &v)
{
    q.x = v.x;
    q.y = v.y;
    q.z = v.z;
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

// FUNCTION: 0x00032dc0 ?SetupFlareA@@YAXPBUCVec4@@0MM@Z (NONMATCHING prologue/convention (a=EAX->ESI, p=EDI, two stack floats) and TransformDirection out-of-line call match, r.z lands in XMM4 (game XMM3), the game holds a*128 in XMM4 and stores the globals later (frame 0x4c vs ours 0x5c: one slot too many); tried: CVec4 r; r = ..., right *= 6000, helper for the up/cross, w/h loads first)
// Sets up the sun flare for FlushFlareA: projects the sun direction `p` into the view, fills the
// screen-size globals and builds the four corner positions (right/up from p, far-plane offsets).
// a = EAX, p = EDI, the two floats are on the stack (ret 0 / caller-pop).
void SetupFlareA(const CVec4 *a, const CVec4 *p, float height, float size)
{
    CVec4 r;
    r = TransformDirection(*(const CMatrix *)((char *)&g_graphicsManager + 0x620), *p);
    if (r.z <= 0.01f) {
        g_flareBehind = true;
    } else {
        int w = GmInt(0x998);
        int h = GmInt(0x99C);
        g_flareSizeX = size * 2.0f;
        g_flareSunA = *a * 128.0f;
        g_flareSunB = *a * 128.0f;
        g_flareScreenW = (float)w;
        g_flareScreenH = (float)h;
        float aspect = g_flareScreenH / g_flareScreenW;
        float k = 1.0f / GmFloat(0x9A4);
        aspect = aspect * k;
        float fov = GmFloat(0x9A0);
        g_flareAspect = aspect * fov;
        g_flareInvFov = 1.0f / fov;
        g_flareSizeY = g_flareInvFov * height;
        float inv = 1.0f / r.z;
        g_flareProjX = inv * r.x;
        g_flareProjY = r.y * inv;
        g_flareBehind = false;
        g_flareWidth = w;
        g_flareHeight = h;
    }
    CVec4 right = FlareRight(*p);
    CVec4 upv = Vec4Cross(*p, right);
    upv.Normalise();
    CVec4 c = *(const CVec4 *)((char *)&g_graphicsManager + 0x660);
    CVec4 far8 = *p * 8000.0f;
    right *= 6000.0f;
    upv *= 6000.0f;
    SetFlareXYZ(g_flareQuad[0], Vec4Add(Vec4Add(Vec4Add(right, upv), c), far8));
    SetFlareXYZ(g_flareQuad[1], Vec4Add(Vec4Add(Vec4Add(-right, upv), c), far8));
    SetFlareXYZ(g_flareQuad[2], Vec4Add(Vec4Add(Vec4Sub(-right, upv), c), far8));
    SetFlareXYZ(g_flareQuad[3], Vec4Add(Vec4Add(Vec4Sub(right, upv), c), far8));
}

#define QUEUE_RS(id)     if (!g_rsQueuedTab[id]) { g_rsList[g_rsCount] = (id); g_rsQueuedTab[id] = 1; g_rsCount++; }

void FlushFlareB();                     // 0x00033F20 (include/world/envlight.h)

// FUNCTION: 0x00033f20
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

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_flareArg;                                          // 0x0045d138
void *g_flareTex2;                                       // 0x0045d164
// ==== end datadefs ====
