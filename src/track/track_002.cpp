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

// FUNCTION: 0x0002c640 (NONMATCHING)
// Differs: frame 0x164 vs 0x154; the game's a/b/c/d live at 0x40-0x70 with e/f at 0x20/0x30 (sharing the two
// green colour vectors' slots) and dir at 0x80, ours place the colours at 0x30/0x20 and spill more; the game
// peels the first loop iteration and expands the later copies' DrawShadowConst5 (constant 4 + draw) in place.
// Tried: block-scoped colours, colour/vector declaration order, forceinline vertex setter, assignment vs
// copy-construct of a..d, function-scope dir/e/f; ~535 diff lines remain.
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

        const CVec4 *points = (const CVec4 *)g_pickupState[4];
        SRoadDbgVertex v[6];
        CVec4 dir, d, c, b, a, f, e;
        for (;;) {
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

            if ((n->m_flags & 7) != 5) {
                SetDbgVertex(&v[0], a, colour1);
                SetDbgVertex(&v[1], b, colour1);
                SetDbgVertex(&v[2], c, colour1);
                SetDbgVertex(&v[3], c, colour1);
                SetDbgVertex(&v[4], b, colour1);
                SetDbgVertex(&v[5], d, colour1);
                DrawShadowConst5((int)v, 6);
            } else {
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
                if (hasNext) {
                    // The same at the far end, pointing back along the link.
                    dir = Vec4Sub(a, b);
                    dir.y = 0.0f;
                    float len = dir.NormaliseLength();
                    if (len > 5.0f)
                        len = 5.0f;
                    e = Vec4Add(d, dir * len);
                    f = Vec4Add(b, dir * len);
                    SetDbgVertex(&v[0], f, colour0);
                    SetDbgVertex(&v[1], b, colour1);
                    SetDbgVertex(&v[2], e, colour0);
                    SetDbgVertex(&v[3], e, colour0);
                    SetDbgVertex(&v[4], b, colour1);
                    SetDbgVertex(&v[5], d, colour1);
                    DrawShadowConst5((int)v, 6);
                }
            }

            unsigned char nextSeg = n->m_seg[1];
            node = n->m_next[1];
            if (nextSeg == 0xFF)
                break;
            seg = &g_roadSegs[nextSeg];
        }
    }
done:
    ResetAlphaBlend();
}
