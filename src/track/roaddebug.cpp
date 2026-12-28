// Draws the road that the AI and the traffic follow, for debugging: a translucent ribbon from 5 m below to 20 m above each link,
// from the link that the traffic system picked to the end of the road.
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
#include <xtl.h>
#include "core/matrix.h"
#include "core/colour.h"
#include "ai/airoad.h"
#include "game/racers.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "world/eventdata.h"
#include "rw/rwcore.h"
#include "physics/physicsdebug.h"
#include "render/graphicsmgr.h"

// A 0x20-byte vertex of the ribbons. Must stay 16-byte aligned.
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

// The two edges of the road at a node, as numbers of points.
struct SRoadDbgLink { unsigned short m_a, m_b; };

// The upper / lower end of a ribbon, then the link's two ends 5 below it (their upper points are locals of their own).
// ONLY-MATCHING: must stay a struct with these four. An array of CVec4 would be built by a call of 0x11000, which the game does
// not have here.
struct SRoadEnds { CVec4 hi, lo, nearLo, farLo; };

extern "C" void RwXbDrawWithState(int mode, int count, int vertices, int stride);   // 0x001D7D50

static __forceinline void SetDbgVertex(SRoadDbgVertex *v, const CVec4 &p, CRGBA colour)
{
    v->x = p.x;
    v->y = p.y;
    v->z = p.z;
    v->colour = colour;
}

// Draws triangles of `count` vertices of 0x20 bytes, three each, with the view-projection matrix in vertex shader registers 0x70
// on. In spite of the name it has nothing to do with shadows: the game has the called copy
// between render/shadow.cpp's functions; only the function below uses it (called at 0x2C9E2 and 0x2CC8F, inlined in the loop).
// FUNCTION: 0x00043ec0 ?DrawRibbonTriangles@@YAXHH@Z
inline void DrawRibbonTriangles(int vertices, int count)
{
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(5, count, vertices, 0x20);
}

// The two end points of a link.
static __forceinline void RoadLinkEnds(const CRoadSeg *seg, int node, CVec4 &a, CVec4 &b)
{
    const CVec4 *points = (const CVec4 *)g_trackDataTables[4];
    const SRoadDbgLink &link = ((const SRoadDbgLink *)seg->m_track->m_points)[node];
    a = points[link.m_a];
    b = points[link.m_b];
}

static __forceinline const SRoadDbgNode &LinkNode(const CRoadSeg *seg, int node)
{
    return ((const SRoadDbgNode *)seg->m_track->m_nodes)[node];
}

// FUNCTION: 0x0002c640
// The picked link and the rest of the road are two copies of the same code in the game, with one difference: the start ribbon of
// the picked link begins in colour0, the others in colour1.
// This form is fragile: the locals shared by both halves and the node looked up again for its flags must stay.
// Called from CAppState::DrawDebug (0x13FB0) when the app's debug flag at +0x25F1 is set.
void DrawRoadDebug()
{
    if (!g_trafficSystem.m_data || g_trafficTimedSections)
        return;

    SRoadEnds ends;                     // hi, lo: the two greens, then the upper / lower end of a fade-out ribbon
    CRGBA colour0;
    CRGBA colour1;
    ends.hi.x = 0.0f; ends.hi.y = krHalfFrame; ends.hi.z = 0.0f; ends.hi.w = 0.0f;
    ends.lo.x = 0.0f; ends.lo.y = 0.5f; ends.lo.z = 0.0f; ends.lo.w = 0.5f;
    colour0.Set(ends.hi);
    colour1.Set(ends.lo);
    CVec4 nearHi, farHi;                // the link's two ends, 20 above it
    SRoadDbgVertex v[6];
    CVec4 dir;

    BeginDebugDraw();
    BindDrawTexture(0);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);

    int index = g_trafficSystem.m_nextSectionSlice;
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
            RoadLinkEnds(seg, node, ends.nearLo, ends.farLo);
            nearHi = ends.nearLo;
            farHi = ends.farLo;
            ends.nearLo.y -= 5.0f;
            ends.farLo.y -= 5.0f;
            nearHi.y += 20.0f;
            farHi.y += 20.0f;
            if ((LinkNode(seg, node).m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {
                const SRoadDbgNode *n = &LinkNode(seg, node);
                bool hasPrev = false;
                bool hasNext = false;
                if (n->m_seg[0] != 0xFF)
                    hasPrev = true;
                if (n->m_seg[1] != 0xFF)
                    hasNext = true;
                if (hasPrev) {
                    // Fade-out ribbon at the start of the link, pointing along it (at most 5 long).
                    dir = Vec4Sub(ends.farLo, ends.nearLo);
                    dir.y = 0.0f;
                    float len = dir.NormaliseLength();
                    if (len > 5.0f)
                        len = 5.0f;
                    ends.lo = Vec4Add(ends.nearLo, dir * len);
                    ends.hi = Vec4Add(nearHi, dir * len);
                    SetDbgVertex(&v[0], ends.nearLo, colour0);
                    SetDbgVertex(&v[1], ends.lo, colour0);
                    SetDbgVertex(&v[2], nearHi, colour1);
                    SetDbgVertex(&v[3], nearHi, colour1);
                    SetDbgVertex(&v[4], ends.lo, colour0);
                    SetDbgVertex(&v[5], ends.hi, colour0);
                    DrawRibbonTriangles((int)v, 6);
                }
                if (hasNext) {
                    // The same at the far end, pointing back along the link.
                    dir = Vec4Sub(ends.nearLo, ends.farLo);
                    dir.y = 0.0f;
                    float len = dir.NormaliseLength();
                    if (len > 5.0f)
                        len = 5.0f;
                    ends.lo = Vec4Add(ends.farLo, dir * len);
                    ends.hi = Vec4Add(farHi, dir * len);
                    SetDbgVertex(&v[0], ends.lo, colour0);
                    SetDbgVertex(&v[1], ends.farLo, colour1);
                    SetDbgVertex(&v[2], ends.hi, colour0);
                    SetDbgVertex(&v[3], ends.hi, colour0);
                    SetDbgVertex(&v[4], ends.farLo, colour1);
                    SetDbgVertex(&v[5], farHi, colour1);
                    DrawRibbonTriangles((int)v, 6);
                }
            } else {
                SetDbgVertex(&v[0], ends.nearLo, colour1);
                SetDbgVertex(&v[1], ends.farLo, colour1);
                SetDbgVertex(&v[2], nearHi, colour1);
                SetDbgVertex(&v[3], nearHi, colour1);
                SetDbgVertex(&v[4], ends.farLo, colour1);
                SetDbgVertex(&v[5], farHi, colour1);
                DrawRibbonTriangles((int)v, 6);
            }
        }

        // The rest of the road.
        unsigned char nextSeg = LinkNode(seg, node).m_seg[1];
        node = LinkNode(seg, node).m_next[1];
        while (nextSeg != 0xFF) {
            seg = &g_roadSegs[nextSeg];
            {
                RoadLinkEnds(seg, node, ends.nearLo, ends.farLo);
                nearHi = ends.nearLo;
                farHi = ends.farLo;
                ends.nearLo.y -= 5.0f;
                ends.farLo.y -= 5.0f;
                nearHi.y += 20.0f;
                farHi.y += 20.0f;
                const SRoadDbgNode *n = &LinkNode(seg, node);
                if ((LinkNode(seg, node).m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {
                    bool hasPrev = false;
                    bool hasNext = false;
                    if (n->m_seg[0] != 0xFF)
                        hasPrev = true;
                    if (n->m_seg[1] != 0xFF)
                        hasNext = true;
                    if (hasPrev) {
                        dir = Vec4Sub(ends.farLo, ends.nearLo);
                        dir.y = 0.0f;
                        float len = dir.NormaliseLength();
                        if (len > 5.0f)
                            len = 5.0f;
                        ends.lo = Vec4Add(ends.nearLo, dir * len);
                        ends.hi = Vec4Add(nearHi, dir * len);
                        SetDbgVertex(&v[0], ends.nearLo, colour1);     // colour0 for the picked link
                        SetDbgVertex(&v[1], ends.lo, colour0);
                        SetDbgVertex(&v[2], nearHi, colour1);
                        SetDbgVertex(&v[3], nearHi, colour1);
                        SetDbgVertex(&v[4], ends.lo, colour0);
                        SetDbgVertex(&v[5], ends.hi, colour0);
                        DrawRibbonTriangles((int)v, 6);
                    }
                    if (hasNext) {
                        dir = Vec4Sub(ends.nearLo, ends.farLo);
                        dir.y = 0.0f;
                        float len = dir.NormaliseLength();
                        if (len > 5.0f)
                            len = 5.0f;
                        ends.lo = Vec4Add(ends.farLo, dir * len);
                        ends.hi = Vec4Add(farHi, dir * len);
                        SetDbgVertex(&v[0], ends.lo, colour0);
                        SetDbgVertex(&v[1], ends.farLo, colour1);
                        SetDbgVertex(&v[2], ends.hi, colour0);
                        SetDbgVertex(&v[3], ends.hi, colour0);
                        SetDbgVertex(&v[4], ends.farLo, colour1);
                        SetDbgVertex(&v[5], farHi, colour1);
                        DrawRibbonTriangles((int)v, 6);
                    }
                } else {
                    SetDbgVertex(&v[0], ends.nearLo, colour1);
                    SetDbgVertex(&v[1], ends.farLo, colour1);
                    SetDbgVertex(&v[2], nearHi, colour1);
                    SetDbgVertex(&v[3], nearHi, colour1);
                    SetDbgVertex(&v[4], ends.farLo, colour1);
                    SetDbgVertex(&v[5], farHi, colour1);
                    DrawRibbonTriangles((int)v, 6);
                }
            }
            nextSeg = LinkNode(seg, node).m_seg[1];
            node = LinkNode(seg, node).m_next[1];
        }
    }
    ResetAlphaBlend();
}

// ONLY-MATCHING: this file must be the first to use CVec4::NormaliseLength (as app/carviewer.cpp is for Normalise). The linker drops
// the variable.
#include "core/normaliseone.h"
__declspec(selectany) __m128 (*g_firstUserNormaliseLengthOne)() = NormaliseLengthOne;
