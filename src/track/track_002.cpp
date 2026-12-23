// Traffic/AI road debug drawing (config/tu_split.csv tu 50, 0x2C640-0x2D270).
//
// Despite the provisional path this is not track code: the only function draws the AI road graph as
// a translucent ribbon (from 5 below to 20 above each link of the road, walking the segments from
// the first one up to the end), starting at the node picked by the traffic world's counter.
#include <xtl.h>
#include "core/matrix.h"
#include "core/colour.h"
#include "ai/airoad.h"
#include "game/racers.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "world/worldenv.h"
#include "rw/rwcore.h"
#include "physics/physicsdebug.h"

// A 0x20-byte vertex of the debug strips (DrawShadowConst5 draws mode 5 with stride 0x20). 16-byte aligned: the array
// sits at [esp+0x90] in the game, directly behind `dir`, with the 8 spare bytes of the frame above it.
struct __declspec(align(16)) SRoadDbgVertex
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

extern "C" void RwXbDrawWithState(int mode, int count, int vertices, int stride);   // 0x001D7D50
extern float g_shadowConst[4];          // 0x004D6730

static __forceinline void SetDbgVertex(SRoadDbgVertex *v, const CVec4 &p, CRGBA colour)
{
    v->x = p.x;
    v->y = p.y;
    v->z = p.z;
    v->colour = colour;
}

// DrawShadowConst5 (0x43EC0, render/shadow.cpp) is a header inline in the game: its copy is called for the picked
// link and expanded in the loop below. A copy of the body until physicsdebug.h holds it.
static inline void DrawRoadStrip(int vertices, int count)
{
    D3DDevice_SetVertexShaderConstant4(0x70, g_shadowConst);
    RwXbDrawWithState(5, count, vertices, 0x20);
}

// The two end points of a link.
static __forceinline void RoadLinkEnds(const CRoadSeg *seg, int node, CVec4 &a, CVec4 &b)
{
    const CVec4 *points = (const CVec4 *)g_pickupState[4];
    const SRoadDbgLink &link = ((const SRoadDbgLink *)seg->m_track->m_points)[node];
    a = points[link.m_a];
    b = points[link.m_b];
}

static __forceinline const SRoadDbgNode &LinkNode(const CRoadSeg *seg, int node)
{
    return ((const SRoadDbgNode *)seg->m_track->m_nodes)[node];
}

// FUNCTION: 0x0002c640 (NONMATCHING h13c 162 -> 4: 16-byte aligned vertices, and one array for the two green colours, reused for
// the ribbon's ends. Left: only the slots of the two scaled-`dir` temporaries in the loop's last arm (0x158 / 0x15c) are
// exchanged; about 240 forms. h12c 207 -> 162: one `dir` for the function, the link's node record read afresh for the
// flags and the next link. h11c 1036 -> 207: the picked link and the loop are two hand-written copies in the game;
// they differ: the picked link's start ribbon begins in colour0, the loop's in colour1 (ours used colour0 in both, a visible
// difference). DrawShadowConst5 expands in the loop only, as an inline at -inlT56 does.)
// Called from CAppState::DrawDebug (0x13FB0) when the app's debug flag at +0x25F1 is set.
void DrawTrafficDebug2C640()
{
    if (!g_trafficSystem.m_data || g_trafficFrozen)
        return;

    CVec4 ends[2];                      // the two greens, then the upper [0] / lower [1] end of a fade-out ribbon
    CRGBA colour0;
    CRGBA colour1;
    ends[0].x = 0.0f; ends[0].y = 0.5f; ends[0].z = 0.0f; ends[0].w = 0.0f;
    ends[1].x = 0.0f; ends[1].y = 0.5f; ends[1].z = 0.0f; ends[1].w = 0.5f;
    colour0.Set(ends[0]);
    colour1.Set(ends[1]);
    CVec4 p[4];                         // near / far end of the link, 5 below and 20 above it
    SRoadDbgVertex v[6];
    CVec4 dir;

    BeginDebugDraw();
    BindShadowTexture(0);
    RwXbSetRenderState(0x40, 0);

    int index = g_trafficSystem.m_363A4;
    if (index < g_raceState.numSplits) {
        // Walk back along link 0 to the first segment of the road.
        CRoadSeg *seg = &g_roadSegs[0];
        int node = 0;
        const SRoadDbgNode *rec = (const SRoadDbgNode *)seg->m_track->m_nodes;
        unsigned char prevSeg = rec->m_seg[0];
        int prevNode = rec->m_next[0];
        while (prevSeg != 0xFF) {
            seg = &g_roadSegs[prevSeg];
            node = prevNode;
            rec = (const SRoadDbgNode *)seg->m_track->m_nodes + node;
            prevSeg = rec->m_seg[0];
            prevNode = rec->m_next[0];
        }
        node += index - ((const SRoadDbgNode *)seg->m_track->m_nodes)[node].m_base;

        // The link of the picked split.
        {
            RoadLinkEnds(seg, node, p[0], p[1]);
            p[2] = p[0];
            p[3] = p[1];
            p[0].y -= 5.0f;
            p[1].y -= 5.0f;
            p[2].y += 20.0f;
            p[3].y += 20.0f;
            if ((LinkNode(seg, node).m_flags & 7) == 5) {
                const SRoadDbgNode *n = &LinkNode(seg, node);
                bool hasPrev = false;
                bool hasNext = false;
                if (n->m_seg[0] != 0xFF)
                    hasPrev = true;
                if (n->m_seg[1] != 0xFF)
                    hasNext = true;
                if (hasPrev) {
                    // Fade-out ribbon at the start of the link, pointing along it (at most 5 long).
                    dir = Vec4Sub(p[1], p[0]);
                    dir.y = 0.0f;
                    float len = dir.NormaliseLength();
                    if (len > 5.0f)
                        len = 5.0f;
                    ends[1] = Vec4Add(p[0], dir * len);
                    ends[0] = Vec4Add(p[2], dir * len);
                    SetDbgVertex(&v[0], p[0], colour0);
                    SetDbgVertex(&v[1], ends[1], colour0);
                    SetDbgVertex(&v[2], p[2], colour1);
                    SetDbgVertex(&v[3], p[2], colour1);
                    SetDbgVertex(&v[4], ends[1], colour0);
                    SetDbgVertex(&v[5], ends[0], colour0);
                    DrawRoadStrip((int)v, 6);
                }
                if (hasNext) {
                    // The same at the far end, pointing back along the link.
                    dir = Vec4Sub(p[0], p[1]);
                    dir.y = 0.0f;
                    float len = dir.NormaliseLength();
                    if (len > 5.0f)
                        len = 5.0f;
                    ends[1] = Vec4Add(p[1], dir * len);
                    ends[0] = Vec4Add(p[3], dir * len);
                    SetDbgVertex(&v[0], ends[1], colour0);
                    SetDbgVertex(&v[1], p[1], colour1);
                    SetDbgVertex(&v[2], ends[0], colour0);
                    SetDbgVertex(&v[3], ends[0], colour0);
                    SetDbgVertex(&v[4], p[1], colour1);
                    SetDbgVertex(&v[5], p[3], colour1);
                    DrawRoadStrip((int)v, 6);
                }
            } else {
                SetDbgVertex(&v[0], p[0], colour1);
                SetDbgVertex(&v[1], p[1], colour1);
                SetDbgVertex(&v[2], p[2], colour1);
                SetDbgVertex(&v[3], p[2], colour1);
                SetDbgVertex(&v[4], p[1], colour1);
                SetDbgVertex(&v[5], p[3], colour1);
                DrawRoadStrip((int)v, 6);
            }
        }

        // The rest of the road.
        unsigned char nextSeg = LinkNode(seg, node).m_seg[1];
        node = LinkNode(seg, node).m_next[1];
        while (nextSeg != 0xFF) {
            seg = &g_roadSegs[nextSeg];
            {
                RoadLinkEnds(seg, node, p[0], p[1]);
                p[2] = p[0];
                p[3] = p[1];
                p[0].y -= 5.0f;
                p[1].y -= 5.0f;
                p[2].y += 20.0f;
                p[3].y += 20.0f;
                const SRoadDbgNode *n = &LinkNode(seg, node);
                if ((LinkNode(seg, node).m_flags & 7) == 5) {
                    bool hasPrev = false;
                    bool hasNext = false;
                    if (n->m_seg[0] != 0xFF)
                        hasPrev = true;
                    if (n->m_seg[1] != 0xFF)
                        hasNext = true;
                    if (hasPrev) {
                        dir = Vec4Sub(p[1], p[0]);
                        dir.y = 0.0f;
                        float len = dir.NormaliseLength();
                        if (len > 5.0f)
                            len = 5.0f;
                        ends[1] = Vec4Add(p[0], dir * len);
                        ends[0] = Vec4Add(p[2], dir * len);
                        SetDbgVertex(&v[0], p[0], colour1);     // colour0 for the picked link
                        SetDbgVertex(&v[1], ends[1], colour0);
                        SetDbgVertex(&v[2], p[2], colour1);
                        SetDbgVertex(&v[3], p[2], colour1);
                        SetDbgVertex(&v[4], ends[1], colour0);
                        SetDbgVertex(&v[5], ends[0], colour0);
                        DrawRoadStrip((int)v, 6);
                    }
                    if (hasNext) {
                        dir = Vec4Sub(p[0], p[1]);
                        dir.y = 0.0f;
                        float len = dir.NormaliseLength();
                        if (len > 5.0f)
                            len = 5.0f;
                        ends[1] = Vec4Add(p[1], dir * len);
                        ends[0] = Vec4Add(p[3], dir * len);
                        SetDbgVertex(&v[0], ends[1], colour0);
                        SetDbgVertex(&v[1], p[1], colour1);
                        SetDbgVertex(&v[2], ends[0], colour0);
                        SetDbgVertex(&v[3], ends[0], colour0);
                        SetDbgVertex(&v[4], p[1], colour1);
                        SetDbgVertex(&v[5], p[3], colour1);
                        DrawRoadStrip((int)v, 6);
                    }
                } else {
                    SetDbgVertex(&v[0], p[0], colour1);
                    SetDbgVertex(&v[1], p[1], colour1);
                    SetDbgVertex(&v[2], p[2], colour1);
                    SetDbgVertex(&v[3], p[2], colour1);
                    SetDbgVertex(&v[4], p[1], colour1);
                    SetDbgVertex(&v[5], p[3], colour1);
                    DrawRoadStrip((int)v, 6);
                }
            }
            nextSeg = LinkNode(seg, node).m_seg[1];
            node = LinkNode(seg, node).m_next[1];
        }
    }
    ResetAlphaBlend();
}
