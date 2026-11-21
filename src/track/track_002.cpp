// Traffic/AI road debug drawing (config/tu_split.csv tu 50, 0x2C640-0x2D270).
//
// Despite the provisional path this is not track code: the only function draws the AI road graph as
// a translucent ribbon (from 5 below to 20 above each link of the road, walking the segments from
// the first one up to the end), starting at the node picked by the traffic world's counter.
#include "core/matrix.h"
#include "core/colour.h"
#include "ai/airoad.h"
#include "game/racers.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "world/worldenv.h"
#include "rw/rwcore.h"
#include "physics/physicsdebug.h"

// A 0x20-byte vertex of the debug strips (DrawShadowConst5 draws mode 5 with stride 0x20).
struct SRoadDbgVertex
{
    float x, y, z;
    float pad0C[3];
    CRGBA colour;                       // +0x18
    float pad1C;
};

// airoad.h's CRoadNode hides the first word of a node (the running link index of the node's segment).
struct SRoadDbgNode
{
    short          m_base;              // +0x00
    char           m_pad02;
    unsigned char  m_flags;             // +0x03
    unsigned char  m_seg[2];            // +0x04
    unsigned short m_next[2];           // +0x06
};
typedef char CheckSize_SRoadDbgNode[sizeof(SRoadDbgNode) == sizeof(CRoadNode) ? 1 : -1];

struct SRoadDbgLink { unsigned short m_a, m_b; };

static __forceinline void SetDbgVertex(SRoadDbgVertex *v, const CVec4 &p, CRGBA colour)
{
    v->x = p.x;
    v->y = p.y;
    v->z = p.z;
    v->colour = colour;
}

// One link of the road as a ribbon (plain ribbon, or fade-out ribbons at a segment's ends).
static __forceinline void DrawRoadLink(CRoadSeg *seg, int node, CRGBA colour0, CRGBA colour1)
{
    const CVec4 *points = (const CVec4 *)g_pickupState[4];
    SRoadDbgVertex v[6];
    CVec4 dir, d, c, b, a, f, e;
    const SRoadDbgLink *links = (const SRoadDbgLink *)seg->m_track->m_points;
    const SRoadDbgNode *n = (const SRoadDbgNode *)seg->m_track->m_nodes + node;
    a = points[links[node].m_a];
    b = points[links[node].m_b];
    c = a;
    d = b;
    a.y -= 5.0f;
    b.y -= 5.0f;
    c.y += 20.0f;
    d.y += 20.0f;

    CRGBA ends;
    if ((n->m_flags & 7) == 5) {
        bool hasPrev = n->m_seg[0] != 0xFF;
        bool hasNext = n->m_seg[1] != 0xFF;
        if (hasPrev) {
            // Fade-out ribbon at the start of the link, pointing along it (at most 5 long).
            dir = Vec4Sub(b, a);
            dir.y = 0.0f;
            float len = dir.NormaliseLength();
            if (len > 5.0f)
                len = 5.0f;
            e = Vec4Add(c, dir * len);
            f = Vec4Add(a, dir * len);
            SetDbgVertex(&v[0], a, colour0);
            SetDbgVertex(&v[1], f, colour0);
            SetDbgVertex(&v[2], c, colour1);
            SetDbgVertex(&v[3], c, colour1);
            SetDbgVertex(&v[4], f, colour0);
            SetDbgVertex(&v[5], e, colour0);
            DrawShadowConst5((int)v, 6);
        }
        if (!hasNext)
            return;
        // The same at the far end, pointing back along the link.
        dir = Vec4Sub(a, b);
        dir.y = 0.0f;
        float len = dir.NormaliseLength();
        if (len > 5.0f)
            len = 5.0f;
        e = Vec4Add(d, dir * len);
        f = Vec4Add(b, dir * len);
        ends = colour0;
    } else {
        f = a;
        e = c;
        ends = colour1;
    }
    SetDbgVertex(&v[0], f, ends);
    SetDbgVertex(&v[1], b, colour1);
    SetDbgVertex(&v[2], e, ends);
    SetDbgVertex(&v[3], e, ends);
    SetDbgVertex(&v[4], b, colour1);
    SetDbgVertex(&v[5], d, colour1);
    DrawShadowConst5((int)v, 6);
}

// FUNCTION: 0x0002c640 (NONMATCHING)
// w48f 1053 -> 1036: the ==5 (fade-out ends) arm written first in DrawRoadLink (the game's layout), plain arm as the else.
// The remaining 73-instruction gap is the D3D expansion: the game expands DrawShadowConst5 (0x43EC0: SetVertexShaderConstant4
// 0x70 + RwXbDrawWithState) at the loop's three draws (the far-end and plain draws share the RwXbDrawWithState call) and calls
// it out of line in the picked link's two; ours calls all four. Tried: the real body (d3d8ltcg.lib, HARNESS-LINK, escape of
// SetVertexShaderConstant4 + g_shadowConst) in the driver instead of the opaque stand-in: identical build; tools/tsweep.py
// T 56..175 = 1053 (no inline), T 200..250 = 1243 (all four draws expand, the loop-only split does not appear: no loop-depth
// bonus visible to the forceinline copy); DrawRoadLink as plain `static inline` is not inlined at all (1935 at T 150..800).
// w31b 1409 -> 1053: the game draws the picked link first (DrawShadowConst5 called out of line, as the Ghidra
// listing shows) and then walks the rest with `while (nextSeg != 0xFF)`; both are one forceinline DrawRoadLink
// (two expansions), and a link's plain ribbon and its far-end fade ribbon share ONE vertex tail (the plain
// ribbon is the far-end one with f = a, e = c and both ends in colour1; a link with only a start ribbon skips
// the tail). Still differs: frame 0x164 vs 0x154; the game's a/b/c/d live at 0x40-0x70 with e/f at 0x20/0x30
// (sharing the two green colour vectors' slots) and dir at 0x80, ours place the colours at 0x30/0x20 and spill
// more; the loop's copy expands DrawShadowConst5 (SetVertexShaderConstant4 0x34F8F0 + RwXbDrawWithState
// 0x1D7D50, the latter shared by the arms) while the picked link's copy calls 0x43EC0: the real body as the
// harness stand-in (d3d8ltcg.lib, driver edit reverted) did not inline in ours (inline-in-loop heuristic?).
// Tried: block-scoped colours, colour/vector declaration order, forceinline vertex setter, assignment vs
// copy-construct of a..d, function-scope dir/e/f.
// Called from CAppState::DrawDebug (0x13FB0) when the app's debug flag at +0x25F1 is set.
void DrawTrafficDebug2C640()
{
    if (!g_trafficSystem.m_data || g_trafficFrozen)
        return;

    CRGBA colour1;
    CRGBA colour0;
    {
        CVec4 green0, green1;
        green0.x = 0.0f; green0.y = 0.5f; green0.z = 0.0f; green0.w = 0.0f;
        green1.x = 0.0f; green1.y = 0.5f; green1.z = 0.0f; green1.w = 0.5f;
        colour0.Set(green0);
        colour1.Set(green1);
    }

    BeginDebugDraw();
    BindShadowTexture(0);
    RwXbSetRenderState(0x40, 0);

    int index = g_trafficSystem.m_363A4;
    if (index >= g_raceState.numSplits)
        goto done;

    {
        // Walk back along link 0 to the first segment of the road.
        CRoadSeg *seg = &g_roadSegs[0];
        int node = 0;
        const SRoadDbgNode *rec = (const SRoadDbgNode *)seg->m_track->m_nodes;
        while (rec->m_seg[0] != 0xFF) {
            seg = &g_roadSegs[rec->m_seg[0]];
            node = rec->m_next[0];
            rec = (const SRoadDbgNode *)seg->m_track->m_nodes + node;
        }
        node += index - ((const SRoadDbgNode *)seg->m_track->m_nodes)[node].m_base;

        // The game draws the picked link, then walks the rest of the road from it.
        DrawRoadLink(seg, node, colour0, colour1);
        const SRoadDbgNode *n = (const SRoadDbgNode *)seg->m_track->m_nodes + node;
        unsigned char nextSeg = n->m_seg[1];
        node = n->m_next[1];
        while (nextSeg != 0xFF) {
            seg = &g_roadSegs[nextSeg];
            DrawRoadLink(seg, node, colour0, colour1);
            n = (const SRoadDbgNode *)seg->m_track->m_nodes + node;
            nextSeg = n->m_seg[1];
            node = n->m_next[1];
        }
    }
done:
    ResetAlphaBlend();
}
