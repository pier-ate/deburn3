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
// Draws, as light green wire frames (12 edges, 24 vertices each), the boxes of the seven points that a hit can push
// (physics/partfx.h).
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
        const CVec4 &hi = box.max;
        const CVec4 &lo = box.min;
        v[0].x = lo.x;  v[0].y = lo.y;  v[0].z = lo.z;
        v[1].x = lo.x;  v[1].y = hi.y;  v[1].z = lo.z;
        v[2].x = lo.x;  v[2].y = lo.y;  v[2].z = lo.z;
        v[3].x = hi.x;  v[3].y = lo.y;  v[3].z = lo.z;
        v[4].x = lo.x;  v[4].y = lo.y;  v[4].z = lo.z;
        v[5].x = lo.x;  v[5].y = lo.y;  v[5].z = hi.z;
        v[6].x = hi.x;  v[6].y = lo.y;  v[6].z = hi.z;
        v[7].x = hi.x;  v[7].y = lo.y;  v[7].z = lo.z;
        v[8].x = hi.x;  v[8].y = lo.y;  v[8].z = hi.z;
        v[9].x = lo.x;  v[9].y = lo.y;  v[9].z = hi.z;
        v[10].x = hi.x; v[10].y = lo.y; v[10].z = hi.z;
        v[11].x = hi.x; v[11].y = hi.y; v[11].z = hi.z;
        v[12].x = hi.x; v[12].y = hi.y; v[12].z = lo.z;
        v[13].x = hi.x; v[13].y = hi.y; v[13].z = hi.z;
        v[14].x = hi.x; v[14].y = hi.y; v[14].z = lo.z;
        v[15].x = hi.x; v[15].y = lo.y; v[15].z = lo.z;
        v[16].x = hi.x; v[16].y = hi.y; v[16].z = lo.z;
        v[17].x = lo.x; v[17].y = hi.y; v[17].z = lo.z;
        v[18].x = lo.x; v[18].y = hi.y; v[18].z = hi.z;
        v[19].x = lo.x; v[19].y = hi.y; v[19].z = lo.z;
        v[20].x = lo.x; v[20].y = hi.y; v[20].z = hi.z;
        v[21].x = hi.x; v[21].y = hi.y; v[21].z = hi.z;
        v[22].x = lo.x; v[22].y = hi.y; v[22].z = hi.z;
        v[23].x = lo.x; v[23].y = lo.y; v[23].z = hi.z;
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

// The two blocks 0x131F60 reads: m_owner (the car's damage record) and m_model (the car's model). Both are void* in
// CPhysicsDebug.
static inline SCarDamage *PoseOf(void *owner) { return (SCarDamage *)owner; }
static inline SCarPartModel *ModelOf(void *model) { return (SCarPartModel *)model; }
// A small mark on one side of the car: where the line from its rear corner to its front corner (the rest places of the bones
// `lo` and `hi`) passes the bone in the middle of the front.
// `r` and `d` must be vectors of the caller, the same ones for both ticks.
static __forceinline void DrawSideMark(CPhysicsDebug *dbg, int lo, int hi, const CVec4 *colour, CVec4 &r, CVec4 &d)
{
    void *m = dbg->m_model;
    CVec4 L;
    L = ModelOf(m)->inputRest[lo].row[3];
    d = Vec4Sub(ModelOf(m)->inputRest[hi].row[3], L);
    d.x = 0.0f;
    d.Normalise();
    float t = Vec4Sub(ModelOf(m)->inputRest[3].row[3], L).Dot(d);
    void *o = dbg->m_owner;
    d = Vec4Add(L, d * t);              // the direction's vector now holds the point on the segment
    float len = PoseOf(o)->partInput[3].row[0].Length();
    d.x = (d.x - PoseOf(o)->partInput[3].row[3].x) * len + PoseOf(o)->partInput[3].row[3].x;
    CVec4 half = ((CPartFxEnd *)dbg)->PartAnchor(false, 0) * 0.5f;
    r.v = _mm_add_ps(_mm_sub_ps(d.v, PoseOf(o)->partInput[3].row[3].v), half.v);
    dbg->DrawRect(r.x, r.y - 0.03f, r.z - 0.03f, r.x, r.y + 0.03f, r.z + 0.03f, colour);
}

// The body of CPartFxEnd::PartAnchor (0x128C30), which must be expanded for the two box anchors but called by the ticks.
// `v` must be the caller's vector that later holds the ticks' centres, and the result must be returned by value.
static __forceinline CVec4 PartAnchorAt(void *o, void *m, int idx, int other, bool wide, CVec4 &v)
{
    v = Vec4Add(PoseOf(o)->partInput[idx].row[3], PoseOf(o)->partInput[idx].row[2] * ModelOf(m)->partScale[idx]);
    v.y += (ModelOf(m)->inputRest[other].row[3].y - ModelOf(m)->inputRest[idx].row[3].y) * (wide ? 0.4f : 0.5f);
    return v;
}

// FUNCTION: 0x00131f60 ?DrawOverlay@CPhysicsBody@@
// Draws the damage model of a car placed by `matrix`: a red arrow for each of the eight bones, two green rectangles
// where the front and the rear end begin (bones 3 and 0), two red marks on the model's sides, a yellow arrow for each of
// the two pieces of every part, then the boxes of DrawBoxes. The vectors at the top must be shared as they are.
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
    dbg->m_model = ((const SCarDefinition *)matrix)->model;
    if (dbg->m_model == 0)
        return;
    if (ModelOf(dbg->m_model)->canDeform == 0)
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
    CVec4 centre;                           // scratch point: where the two ends begin, then the middles of the two side marks
    CVec4 dir;                              // scratch: the way from corner to corner, then the point on that line
    for (int i = 0; i < 8; i++) {
        float s = ModelOf(dbg->m_model)->partScale[i];
        const SCarDamage *poses = (const SCarDamage *)dbg->m_owner;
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
        BindDrawTexture(0);
        DrawDebugLines(dbg->m_matrix, lines->v, 6);
        ResetAlphaBlend();
    }

    {
        void *m = dbg->m_model;
        void *o = dbg->m_owner;
        CVec4 a = PartAnchorAt(o, m, 3, 7, true, centre);
        CVec4 b = PartAnchorAt(o, m, 0, 6, false, centre);
        dbg->DrawRect(ModelOf(m)->boxMin.x, ModelOf(m)->boxMin.y, a.z, ModelOf(m)->boxMax.x, ModelOf(m)->boxMax.y, a.z, &green);
        m = dbg->m_model;
        dbg->DrawRect(ModelOf(m)->boxMin.x, ModelOf(m)->boxMin.y, b.z, ModelOf(m)->boxMax.x, ModelOf(m)->boxMax.y, b.z, &green);
    }

    DrawSideMark(dbg, 1, 4, &red2, centre, dir);
    DrawSideMark(dbg, 2, 5, &red2, centre, dir);

    for (int i = 0; i < ((const SCarDefinition *)dbg->m_matrix)->model->numParts; i++) {
        for (int k = 0; k < 2; k++) {
            CMatrix r = PoseOf(dbg->m_owner)->partPairB[i * 2 + k] * PoseOf(dbg->m_owner)->partBase[i];
            CMatrix m;
            m = r;
            float s = PoseOf(dbg->m_owner)->pairLength[i * 2 + k];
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
