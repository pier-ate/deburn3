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
#include "game/gameobj.h"
#include "render/radialblur.h"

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

// ---- 0x33740: draws the sun flare quad and its ghost sprites (called from EntityMgr_Prepare 0x1AE5F7) ----
// Globals read/written (placeholder names; defined by the harness driver / datadefs).
extern float g_flareFade;               // 0x0045D180 (fade, scaled by the visible fraction)
extern int   g_flareAlpha;              // 0x0045D170 (alpha byte of the ghost colours)
extern bool  g_flareNoZ;                // 0x0045D188
extern bool  g_flareGhosts;             // 0x0041A4A4
extern CFlareVertex g_flareSunVerts[4]; // 0x004D9320 (stride 0x30)
extern CTexture *g_rwXbStageTexture1;   // 0x0075DB74
extern float g_worldTime;               // 0x0060EA20 (debug/entitymgr.h)
extern void *g_pD3DDevice;              // 0x0035FB48
extern "C" int  _ftol2(float);
void D3D_DestroyResource(void *res);    // 0x0034C750 (resource in EDI)

// One ghost of the flare (0x18 bytes at 0x386A70): position along the sun axis, size, rgb scale, uv set.
struct SFlareGhost { float pos, size, r, g, b; int uvSet; };
extern const SFlareGhost g_flareGhostTab[12];       // 0x00386A70
extern const CFlareVertex g_flareGhostUV[8];        // 0x003FB9E0 (stride 0x20: uv pairs of the four corners)

static __forceinline void FlareCorners(CFlareVertex *v, float x0, float y0, float x1, float y1)
{
    v[0].x = x0; v[0].y = y0;
    v[1].x = x0; v[1].y = y1;
    v[2].x = x1; v[2].y = y1;
    v[3].x = x1; v[3].y = y0;
    for (int i = 0; i < 4; i++) { v[i].z = 0.9f; v[i].rhw = 1.0f; }
}

// FUNCTION: 0x00033740 (NONMATCHING structure follows the game: clamps (cmovg, MinF), colour pack, ghost loop, inlined d3d palette release; schedule differs from the first load: the game loads the four screen/projection globals in a different interleaving and keeps rect corners in [esp+0x14..0x20] with frame 0x54 vs ours 0x64; the ghost/UV tables 0x386A70/0x3FB9E0 are assumed layouts; tried: ternary clamps, MinF for the visible fraction, hoisting the four rect floats before the range test)
void FlushFlareC()
{
    if (g_flareBehind)
        return;
    float cx = g_flareScreenW * g_flareProjX;
    float halfW = g_flareInvFov * g_flareSizeX;
    float cy = g_flareScreenH * g_flareProjY;
    float halfH = g_flareAspect * halfW;
    float left = cx - halfW;
    float top = cy - halfH;
    float bottom = cy + halfH;
    float right = cx + halfW;
    if (!(-6.5f < cx) || !(-6.5f < cy) || !(cx < (float)g_flareWidth + 6.5f) || !(cy < (float)g_flareHeight + 6.5f))
        return;
    int x0 = (int)(cx - 7.0f);
    int y0 = (int)(cy - 7.0f);
    if (x0 < 0) x0 = 0;
    int x1 = (int)(cx + 7.0f);
    if (x1 > g_flareWidth) x1 = g_flareWidth;
    if (y0 < 0) y0 = 0;
    int y1 = (int)(cy + 7.0f);
    if (y1 > g_flareHeight) y1 = g_flareHeight;
    float vis = (float)((y1 - y0) * (x1 - x0)) * 0.0051020407f;
    vis = MinF(vis, 1.0f);
    C2DTexture *tex = (C2DTexture *)g_flareArg;
    if (tex == 0) {
        g_2dBoundTexture = 0;
        D3DDevice_SetPalette(0, 0);
    } else {
        g_2dBoundTexture = tex;
        D3DDevice_SetPalette(0, tex->palette);
    }
    g_flareSunVerts[0].z = g_flareSunVerts[1].z = g_flareSunVerts[2].z = g_flareSunVerts[3].z = 0.9f;
    g_flareSunVerts[0].rhw = g_flareSunVerts[1].rhw = g_flareSunVerts[2].rhw = g_flareSunVerts[3].rhw = 1.0f;
    g_flareSunVerts[0].u = 0.0f; g_flareSunVerts[0].v = 0.0f;
    g_flareSunVerts[1].u = 1.0f; g_flareSunVerts[1].v = 0.0f;
    g_flareSunVerts[2].u = 1.0f; g_flareSunVerts[2].v = 0.5f;
    g_flareSunVerts[3].u = 0.0f; g_flareSunVerts[3].v = 0.5f;
    g_flareFade = vis * g_flareFade;
    g_flareSunVerts[0].x = left; g_flareSunVerts[0].y = top;
    g_flareSunVerts[1].x = left; g_flareSunVerts[1].y = bottom;
    g_flareSunVerts[2].x = right; g_flareSunVerts[2].y = bottom;
    g_flareSunVerts[3].x = right; g_flareSunVerts[3].y = top;
    CVec4 col = g_flareSunB;
    col *= g_flareFade;
    unsigned int r = (unsigned int)_ftol2(col.x);
    unsigned int g = (unsigned int)_ftol2(col.y);
    unsigned int b = (unsigned int)_ftol2(col.z);
    int a = _ftol2(g_flareFade * 255.0f);
    unsigned int colour = ((a << 8 | (r & 0xff)) << 8 | (g & 0xff)) << 8 | (b & 0xff);
    g_flareSunVerts[0].colour = g_flareSunVerts[1].colour = g_flareSunVerts[2].colour = g_flareSunVerts[3].colour = colour;
    RwXbSetRenderStateOOL(0x8f, g_flareNoZ ? 0 : 1);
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
    if (g_flareGhosts) {
        float seed = g_worldTime * g_worldTime * 0.93456787f;
        seed = seed - (float)(int)seed;
        BlurSlotSet(0, 0xf, 0);
        BlurSlotSet(0, 0x10, 0);
        for (const SFlareGhost *gh = g_flareGhostTab; gh < g_flareGhostTab + 12; gh++) {
            seed = (seed - 0.93456787f) * (seed - 0.93456787f);
            int bits = *(int *)&seed;
            int scale = (0x3fc - (((bits >> 8 ^ bits) >> 8 ^ bits) & 0xff)) * 0x40;
            float mx = (float)(g_flareWidth / 2);
            float my = (float)(g_flareHeight / 2);
            float px = (cx - mx) * gh->pos + mx;
            float py = (cy - my) * gh->pos + my;
            float sx = gh->size * halfW * 0.5f;
            float sy = gh->size * halfH * 0.5f;
            const float *uv = (const float *)&g_flareGhostUV[gh->uvSet];
            g_flareSunVerts[0].u = uv[0]; g_flareSunVerts[0].v = uv[1];
            g_flareSunVerts[1].u = uv[2]; g_flareSunVerts[1].v = uv[3];
            g_flareSunVerts[2].u = uv[4]; g_flareSunVerts[2].v = uv[5];
            g_flareSunVerts[3].u = uv[6]; g_flareSunVerts[3].v = uv[7];
            unsigned int c = (((int)((float)((int)(r * scale) / 0xff00) * gh->r) & 0xffU | g_flareAlpha << 8) << 8 |
                              (int)((float)((int)(g * scale) / 0xff00) * gh->g) & 0xffU) << 8 |
                             (int)((float)((int)(b * scale) / 0xff00) * gh->b) & 0xffU;
            FlareCorners(g_flareSunVerts, px - sx, py - sy, px + sx, py + sy);
            g_flareSunVerts[0].colour = g_flareSunVerts[1].colour = g_flareSunVerts[2].colour = g_flareSunVerts[3].colour = c;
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
    char *dev = (char *)g_pD3DDevice;
    g_2dBoundTexture = 0;
    g_rwXbStageTexture1 = 0;
    unsigned int *res = *(unsigned int **)(dev + 0xf98);
    if (res) {
        res[2] = *(unsigned int *)(dev + 0x2c);
        unsigned int *r2 = *(unsigned int **)(dev + 0xf98);
        unsigned int cnt = *r2 - 0x80000;
        *r2 = cnt;
        if ((cnt & 0x78ffff) == 0)
            D3D_DestroyResource(r2);
    }
    *(unsigned int *)(dev + 0xf98) = 0;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_flareArg;                                          // 0x0045d138
void *g_flareTex2;                                       // 0x0045d164
// ==== end datadefs ====
