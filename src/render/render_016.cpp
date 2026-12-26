// render_016 (config/tu_split.csv tu 77, 0x42B00-0x42EC0, .CRT$XCU segment 71).
// Glow sprites (include/render/glowpool.h). Not attempted: 0x42BC0 (DrawGlowPool, 0x460 bytes,
// builds camera-facing quads and draws them through RW's 0x1D7D50); render_017 (0x42EC0) is a
// loop inside it, not a TU.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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
#include "core/consts/oldnames.h"
#include "core/rdataconst.h"            // g_k384208
#include "render/glowpool.h"
#include "core/matrix.h"
#include "cg1/viewcamera.h"
#include "cg1/twod.h"
#include "app/racetask.h"
#include "render/water.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 80 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krGlowShare = 0.53125f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants80(float r) { return r * krGlowShare; }

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50 (cdecl, outside LTCG)

// The RenderWare camera-like block the glow pass reads its near plane from (0x7592A0 holds a pointer to it).
struct SGlowViewBlock { char pad[0x80]; float nearPlane; };
extern SGlowViewBlock *g_glowViewBlock;     // 0x007592A0

// One vertex of a glow quad (0x18 bytes: position, colour, uv).
struct SGlowVertex
{
    RwV3d        pos;
    unsigned int colour;
    float        u, v;
};

// FUNCTION: 0x00042b00
void CGlowPool::Add(const RwV3d &pos, const CVec4 &dir, float range, float size, float m14)
{
    if (count != max) {
        CGlowSprite *s = &sprites[count];
        CVec4 d = dir * 64.0f;
        s->pos.x = pos.x;
        s->pos.y = pos.y;
        s->pos.z = pos.z;
        s->range = range;
        s->halfSize = size * 0.5f;
        s->m_14 = m14;
        s->dir.x = d.x;
        s->dir.y = d.y;
        s->dir.z = d.z;
        s->m_2C = 0;
        count++;
    }
}

// FUNCTION: 0x00042bc0 DrawGlowPool (esc668 MATCH: 98 -> 4 by esc667 rule 1 (the sprite position p in its own block closed after TransformPoint, t declared before the block: all 70 stack-slot rows gone), 4 -> 0 by the view target read into a pointer local before ToMatrix (ECX/EDX swap); not it: `CVec4 p = ..` 173, p.v = 98, t assigned without the block 98, p at function scope 98, eye declared last 162, corners through a const-ref helper or block-scoped 98; a camera local 63, a CQuatPos pointer/reference local 6. Before: esc421 199 -> 98: the four vertex colours stored first, then each corner computed and stored into its vertex, then the uvs (game order: c0 -> q[0].pos right after the colour stores; 106), `g_k384208 >= Abs(range)` (the game's `comiss k,abs; jae`), g_2dBoundTexture escaped in the driver (the game re-reads pool->max after storing it; 98); left: 70 stack-slot rows only (game low->high: t copy, d, t, eye, q, c0, c2, c3, c1, p, right, up, m; ours p lowest and c1/c0 swapped): declaration orders of c0..c3 (c1032, c3210), p hoisted to function scope: all 106 unchanged, so the slot order does not follow declarations; the 12-byte longer code (disp32 slots) adds a loop-head pad; tried per-corner q blocks (151), positions then the rest (152); earlier: frame 0x1a4 vs 0x1e4: game keeps the ToMatrix return temp at esp+0x1b0 separate from m (0x140); ours returns straight into m (0x80); q[4] and c0..c3 hoisted to function scope (199, was 204); tried: ctor-init m (248), temp CMatrix then copy (283, 236 hoisted), eye before m (260), right/up first (204), q hoisted before view, d hoisted; suspect: the separate return temporary the game has; best score 199)
void DrawGlowPool(CGlowPool *pool, C2DTexture *tex)
{
    SGlowViewBlock *view = g_glowViewBlock;
    if (pool->count == 0)
        return;
    CMatrix m;
    CViewTarget *tg = g_graphicsManager.m_currentView->m_target;     // esc668: a pointer local (game: view in ECX, the result slot's lea in EDX)
    m = tg->m_placement.ToMatrix();
    CVec4 eye = *(CVec4 *)((char *)&g_graphicsManager + 0x660);
    CVec4 right;
    right.v = m.row[0].v;
    CVec4 up;
    up.v = m.row[1].v;
    up.Normalise();
    right.Normalise();
    NormaliseLook(&m);
    g_2dBoundTexture = tex;
    SGlowVertex q[4];
    CVec4 c0, c1, c2, c3;
    for (int i = 0; i < pool->max; i++) {
        CGlowSprite *s = &pool->sprites[i];
        CVec4 t;
        {
            CVec4 p;        // esc668: its own block, closed after TransformPoint takes its address (esc667 rule 1)
            p = *(CVec4 *)s;
            t = TransformPoint(m, p);
        }
        if (g_k384208 >= Abs(s->range))     // esc391: the game reads the 2^-16 const at 0x384208 (was 1.52590219e-05f); esc421: k first (`comiss k,abs; jae`)
            continue;
        if (view->nearPlane >= t.z)
            continue;
        if (t.z >= s->range)
            continue;
        CVec4 r = right * s->halfSize;
        CVec4 a;
        a = *(CVec4 *)s;
        CVec4 u = up * s->halfSize;
        CVec4 d;
        d.v = _mm_sub_ps(a.v, eye.v);
        d.Normalise();
        float ratio = (t.z - view->nearPlane) / (s->range - view->nearPlane);
        d = d * s->m_14;
        unsigned int col = (unsigned int)((1.0f - ratio) * 255.0f);
        col = (col << 8) | ((int)s->dir.x & 0xff);
        col = (col << 8) | ((int)s->dir.y & 0xff);
        col = (col << 8) | ((int)s->dir.z & 0xff);
        q[0].colour = col;
        q[1].colour = col;
        q[2].colour = col;
        q[3].colour = col;
        c0.v = _mm_sub_ps(_mm_sub_ps(_mm_add_ps(a.v, r.v), u.v), d.v);
        q[0].pos = *(RwV3d *)&c0;
        c1.v = _mm_sub_ps(_mm_sub_ps(_mm_sub_ps(a.v, r.v), u.v), d.v);
        q[1].pos = *(RwV3d *)&c1;
        c2.v = _mm_sub_ps(_mm_add_ps(_mm_sub_ps(a.v, r.v), u.v), d.v);
        q[2].pos = *(RwV3d *)&c2;
        c3.v = _mm_sub_ps(_mm_add_ps(_mm_add_ps(a.v, r.v), u.v), d.v);
        q[3].pos = *(RwV3d *)&c3;
        q[0].u = 0.0f; q[0].v = 0.0f;
        q[1].u = 1.0f; q[1].v = 0.0f;
        q[2].u = 1.0f; q[2].v = 1.0f;
        q[3].u = 0.0f; q[3].v = 1.0f;
        RwXbDrawWithState(8, 4, (int)q, sizeof(SGlowVertex));
    }
}
