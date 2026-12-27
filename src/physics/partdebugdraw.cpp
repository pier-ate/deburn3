// Debug drawing of a car's damage model (0x1319C0-0x132950): the parts' boxes, and arrows for the parts and their hinges.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fadelevel.h"
#include "physics/physicsdebug.h"
#include "physics/partfx.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "core/conv.h"
#include "core/deadlocals.h"            // DEAD_LOCALS_64 (0x131F60)
#include "render/graphicsmgr.h"

// FUNCTION: 0x001319c0
// Three lines in one colour: the shaft and the two barbs.
void CDebugArrow::Set(const CVec4 &colour, const CVec4 &tail, const CVec4 &tip, const CVec4 &head1, const CVec4 &head2)
{
    CRGBA rgba;
    rgba.Set(colour);
    v[0].SetPos(tail);
    v[0].colour = rgba;
    v[1].SetPos(tip);
    v[1].colour = rgba;
    v[2].SetPos(head1);
    v[2].colour = rgba;
    v[3].SetPos(tip);
    v[3].colour = rgba;
    v[4].SetPos(tip);
    v[4].colour = rgba;
    v[5].SetPos(head2);
    v[5].colour = rgba;
}

// FUNCTION: 0x00131a80
// Draws the boxes of the seven parts as light green wire frames (12 edges, 24 points each).
void CPhysicsDebug::DrawBoxes()
{
    CVec4 colour;
    colour.x = 0.6f;
    colour.y = 1.0f;
    colour.z = 0.6f;
    colour.w = 1.0f;
    CDebugBox box;
    CDebugVertex v[24];
    for (int i = 0; i < 24; i++)
        v[i].colour.Set(colour);
    for (int part = 0; part < 7; part++) {
        GetBox(part, &box);
        const CVec4 &m = box.min;
        const CVec4 &M = box.max;
        v[0].x = M.x;  v[0].y = M.y;  v[0].z = M.z;
        v[1].x = M.x;  v[1].y = m.y;  v[1].z = M.z;
        v[2].x = M.x;  v[2].y = M.y;  v[2].z = M.z;
        v[3].x = m.x;  v[3].y = M.y;  v[3].z = M.z;
        v[4].x = M.x;  v[4].y = M.y;  v[4].z = M.z;
        v[5].x = M.x;  v[5].y = M.y;  v[5].z = m.z;
        v[6].x = m.x;  v[6].y = M.y;  v[6].z = m.z;
        v[7].x = m.x;  v[7].y = M.y;  v[7].z = M.z;
        v[8].x = m.x;  v[8].y = M.y;  v[8].z = m.z;
        v[9].x = M.x;  v[9].y = M.y;  v[9].z = m.z;
        v[10].x = m.x; v[10].y = M.y; v[10].z = m.z;
        v[11].x = m.x; v[11].y = m.y; v[11].z = m.z;
        v[12].x = m.x; v[12].y = m.y; v[12].z = M.z;
        v[13].x = m.x; v[13].y = m.y; v[13].z = m.z;
        v[14].x = m.x; v[14].y = m.y; v[14].z = M.z;
        v[15].x = m.x; v[15].y = M.y; v[15].z = M.z;
        v[16].x = m.x; v[16].y = m.y; v[16].z = M.z;
        v[17].x = M.x; v[17].y = m.y; v[17].z = M.z;
        v[18].x = M.x; v[18].y = m.y; v[18].z = m.z;
        v[19].x = M.x; v[19].y = m.y; v[19].z = M.z;
        v[20].x = M.x; v[20].y = m.y; v[20].z = m.z;
        v[21].x = m.x; v[21].y = m.y; v[21].z = m.z;
        v[22].x = M.x; v[22].y = m.y; v[22].z = m.z;
        v[23].x = M.x; v[23].y = M.y; v[23].z = m.z;
        BeginDebugDraw();
        SetDebugUntextured();
        DrawDebugLines(m_matrix, v, 24);
        ResetAlphaBlend();
    }
}

// FUNCTION: 0x00131e30
// Draws a filled upright rectangle between two opposite corners.
void CPhysicsDebug::DrawRect(float x0, float y0, float z0, float x1, float y1, float z1, const CVec4 *colour)
{
    CDebugVertex v[4];
    for (int i = 0; i < 4; i++)
        v[i].colour.Set(*colour);
    v[0].x = x0;
    v[0].y = y1;
    v[0].z = z0;
    v[1].x = x0;
    v[1].y = y0;
    v[1].z = z0;
    v[2].x = x1;
    v[2].y = y1;
    v[2].z = z1;
    v[3].x = x1;
    v[3].y = y0;
    v[3].z = z1;
    BeginDebugDraw();
    SetDebugUntextured();
    DrawDebugTriStrip(m_matrix, v, 4);
    ResetAlphaBlend();
}

// The same two helpers as below; not used.
static inline CVec4 &OwnerVec(void *base, int off) { return *(CVec4 *)((char *)base + off); }
static inline float &OwnerFloat(void *base, int off) { return *(float *)((char *)base + off); }

// Fields by byte offset in the two blocks 0x131F60 reads: m_owner (the car's damage record) and m_model (the car's
// model). Both are void* in CPhysicsDebug.
static inline CVec4 &VecAt(void *base, int off) { return *(CVec4 *)((char *)base + off); }
static inline float &FloatAt(void *base, int off) { return *(float *)((char *)base + off); }
// The pose arrays of the car damage record (SCarDamage, physics/cardamage.h), as DrawOverlay reads them.
struct SOverlayPoses
{
    char    pad000[0x180];
    CMatrix partBase[6];                // +0x180
    char    pad300[0x700 - 0x300];
    CMatrix partInput[8];               // +0x700
    char    pad900[0xC00 - 0x900];
    CMatrix pairB[6][2];                // +0xC00 two per part
    char    padF00[0xF30 - 0xF00];
    float   pairData[6][2];             // +0xF30 two per part
};
// A small marker rect where the model's bound segment (ent[lo]..ent[hi]) meets the owner's line.
// `r` and `d` must be vectors of the caller, the same ones for both ticks.
static __forceinline void DrawSuspensionTick(CPhysicsDebug *dbg, int lo, int hi, const CVec4 *colour, CVec4 &r, CVec4 &d)
{
    void *m = dbg->m_model;
    CVec4 L;
    L = VecAt(m, lo);
    d = Vec4Sub(VecAt(m, hi), L);
    d.x = 0.0f;
    d.Normalise();
    float t = Vec4Sub(VecAt(m, 0x160), L).Dot(d);
    void *o = dbg->m_owner;
    d = Vec4Add(L, d * t);              // the direction's vector now holds the point on the segment
    float len = VecAt(o, 0x7c0).Length();
    d.x = (d.x - VecAt(o, 0x7f0).x) * len + VecAt(o, 0x7f0).x;
    CVec4 half = ((CPartFxEnd *)dbg)->PartAnchor(false, 0) * 0.5f;
    r.v = _mm_add_ps(_mm_sub_ps(d.v, VecAt(o, 0x7f0).v), half.v);
    dbg->DrawRect(r.x, r.y - 0.03f, r.z - 0.03f, r.x, r.y + 0.03f, r.z + 0.03f, colour);
}

// The body of CPartFxEnd::PartAnchor (0x128C30), which must be expanded for the two box anchors but called by the ticks.
// `v` must be the caller's vector that later holds the ticks' centres, and the result must be returned by value.
static __forceinline CVec4 PartAnchorAt(void *o, void *m, int idx, int other, bool wide, CVec4 &v)
{
    v = Vec4Add(VecAt(o, 0x730 + idx * 0x40), VecAt(o, 0x720 + idx * 0x40) * FloatAt(m, 0xa70 + idx * 4));
    v.y += (FloatAt(m, 0xa4 + other * 0x40) - FloatAt(m, 0xa4 + idx * 0x40)) * (wide ? 0.4f : 0.5f);
    return v;
}

// FUNCTION: 0x00131f60 ?DrawOverlay@CPhysicsBody@@
// Draws the damage model of a car placed by `matrix`: a red arrow for each of the eight part poses, two green rectangles
// at the anchors of parts 3 and 0, two red marks on the model's side lines, a yellow arrow for both ends of each hinge
// pair, then the part boxes. The vectors at the top must be shared as they are.
void CPhysicsBody::DrawOverlay(CPhysicsDebug *dbg, const CMatrix *matrix)
{
    // These make no code, but must stay: the compiler numbers what follows differently without them.
    DEAD_LOCALS_64()
    DEAD_LOCALS_64()
    DEAD_LOCALS_64()
    dbg->m_owner = this;
    if (this == 0)
        return;
    dbg->m_matrix = matrix;
    if (matrix == 0)
        return;
    dbg->m_model = *(void **)((char *)matrix + 0x40);
    if (dbg->m_model == 0)
        return;
    if (*(int *)((char *)dbg->m_model + 0xac0) == 0)
        return;

    CVec4 red, yellow, green, red2;
    red.x = 1.0f;    red.y = 0.0f;    red.z = 0.0f;    red.w = 1.0f;
    yellow.x = 1.0f; yellow.y = 1.0f; yellow.z = 0.0f; yellow.w = 1.0f;
    green.x = 0.0f;  green.y = 1.0f;  green.z = 0.0f;  green.w = 0.5f;
    red2.x = 1.0f;   red2.y = 0.0f;   red2.z = 0.0f;   red2.w = 1.0f;

    // Both arrow loops share these: shaft start, shaft end and the two barb ends.
    CDebugArrow arrow;
    CVec4 p, d, h1, h2;
    CVec4 nr;
    CVec4 centre;                           // scratch point: the two box anchors, then the two suspension ticks' rect centres
    CVec4 dir;                              // scratch: the ticks' direction, then the point on the segment
    for (int i = 0; i < 8; i++) {
        float s = FloatAt(dbg->m_model, 0xa70 + i * 4);
        const SOverlayPoses *poses = (const SOverlayPoses *)dbg->m_owner;
        p = poses->partInput[i].row[3];
        d = poses->partInput[i].row[2] * s;
        d = Vec4Add(p, d);
        h1 = Vec4Sub(poses->partInput[i].row[0], poses->partInput[i].row[2]) * 0.2f * 0.3f;
        h1 = Vec4Add(d, h1);
        nr = -poses->partInput[i].row[0];
        h2 = Vec4Sub(nr, poses->partInput[i].row[2]) * 0.2f * 0.3f;
        h2 = Vec4Add(d, h2);
        CDebugArrow *lines = &arrow;
        lines->Set(red, p, d, h1, h2);
        BeginDebugDraw();
        BindShadowTexture(0);
        DrawDebugLines(dbg->m_matrix, lines->v, 6);
        ResetAlphaBlend();
    }

    {
        void *m = dbg->m_model;
        void *o = dbg->m_owner;
        CVec4 a = PartAnchorAt(o, m, 3, 7, true, centre);
        CVec4 b = PartAnchorAt(o, m, 0, 6, false, centre);
        dbg->DrawRect(FloatAt(m, 0xe90), FloatAt(m, 0xe94), a.z, FloatAt(m, 0xe80), FloatAt(m, 0xe84), a.z, &green);
        m = dbg->m_model;
        dbg->DrawRect(FloatAt(m, 0xe90), FloatAt(m, 0xe94), b.z, FloatAt(m, 0xe80), FloatAt(m, 0xe84), b.z, &green);
    }

    DrawSuspensionTick(dbg, 0xe0, 0x1a0, &red2, centre, dir);
    DrawSuspensionTick(dbg, 0x120, 0x1e0, &red2, centre, dir);

    for (int i = 0; i < ((const signed char *)(*(void **)((char *)dbg->m_matrix + 0x40)))[0xc]; i++) {
        for (int k = 0; k < 2; k++) {
            CMatrix r = ((SOverlayPoses *)dbg->m_owner)->pairB[i][k] * ((SOverlayPoses *)dbg->m_owner)->partBase[i];
            CMatrix m;
            m = r;
            float s = ((SOverlayPoses *)dbg->m_owner)->pairData[i][k];
            p = m.row[3];
            d = m.row[2] * s;
            d = Vec4Add(p, d);
            h1 = Vec4Sub(m.row[0], m.row[2]) * 0.2f * 0.3f;
            h1 = Vec4Add(d, h1);
            nr = -m.row[0];
            h2 = Vec4Sub(nr, m.row[2]) * 0.2f * 0.3f;
            h2 = Vec4Add(d, h2);
            CDebugArrow *lines = &arrow;
            lines->Set(yellow, p, d, h1, h2);
            BeginDebugDraw();
            SetDebugUntextured();
            DrawDebugLines(dbg->m_matrix, lines->v, 6);
            ResetAlphaBlend();
        }
    }

    CMatrix view = g_graphicsManager.m_currentView->m_target->m_placement.ToMatrix();
    dbg->DrawBoxes();
}
