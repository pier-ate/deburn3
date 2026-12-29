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
void SCarPartFx::DrawBoxes()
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
        BeginSimpleDraw();
        SetDebugUntextured();
        DrawLines(&def->m, v, 24);
        ResetAlphaBlend();
    }
}

// FUNCTION: 0x00131e30
// Draws a filled upright rectangle between two opposite corners.
void SCarPartFx::DrawRect(float x0, float y0, float z0, float x1, float y1, float z1, const CVec4 *colour)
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
    BeginSimpleDraw();
    SetDebugUntextured();
    DrawTriStrip(&def->m, v, 4);
    ResetAlphaBlend();
}

// A small mark on one side of the car: where the line from its rear corner to its front corner (the rest places of the bones
// `lo` and `hi`) passes the bone in the middle of the front.
// `mark` (the middle of the mark) and `dir` must be vectors of the caller, the same ones for both ticks.
static __forceinline void DrawSideMark(SCarPartFx *dbg, int lo, int hi, const CVec4 *colour, CVec4 &mark, CVec4 &dir)
{
    const SCarPartModel *model = dbg->model;
    CVec4 rear;
    rear = model->inputRest[lo].row[3];
    dir = Vec4Sub(model->inputRest[hi].row[3], rear);
    dir.x = 0.0f;
    dir.Normalise();
    float t = Vec4Sub(model->inputRest[BONE_FRONT].row[3], rear).Dot(dir);
    const SCarDamage *damage = dbg->damage;
    dir = Vec4Add(rear, dir * t);       // the direction's vector now holds the point on the segment
    float len = damage->partInput[BONE_FRONT].row[0].Length();       // the bone's scale along x
    dir.x = (dir.x - damage->partInput[BONE_FRONT].row[3].x) * len + damage->partInput[BONE_FRONT].row[3].x;
    CVec4 half = dbg->PartAnchor(false, 0) * 0.5f;
    mark.v = _mm_add_ps(_mm_sub_ps(dir.v, damage->partInput[BONE_FRONT].row[3].v), half.v);
    dbg->DrawRect(mark.x, mark.y - 0.03f, mark.z - 0.03f, mark.x, mark.y + 0.03f, mark.z + 0.03f, colour);
}

// The body of SCarPartFx::PartAnchor (0x128C30), which must be expanded for the two box anchors but called by the ticks.
// `v` must be the caller's vector that later holds the ticks' centres, and the result must be returned by value.
static __forceinline CVec4 PartAnchorAt(const SCarDamage *o, const SCarPartModel *m, int idx, int other, bool wide, CVec4 &v)
{
    v = Vec4Add(o->partInput[idx].row[3], o->partInput[idx].row[2] * m->partScale[idx]);
    v.y += (m->inputRest[other].row[3].y - m->inputRest[idx].row[3].y) * (wide ? 0.4f : 0.5f);
    return v;
}

// FUNCTION: 0x00131f60 ?DrawOverlay@SCarDamage@@
// Draws the damage model of the car placed by `carDef`: a red arrow for each of the eight bones, two green rectangles
// where the front and the rear end begin, two red marks on the model's sides, a yellow arrow for each of
// the two pieces of every part, then the boxes of DrawBoxes. The vectors at the top must be shared as they are.
void SCarDamage::DrawOverlay(SCarPartFx *dbg, SCarDefinition *carDef)
{
    // These make no code, but must stay: the compiler numbers what follows differently without them.
    DEAD_LOCALS_64()
    DEAD_LOCALS_64()
    DEAD_LOCALS_64()
    dbg->damage = this;
    if (this == 0)
        return;
    dbg->def = carDef;
    if (carDef == 0)
        return;
    dbg->model = carDef->model;
    if (dbg->model == 0)
        return;
    if (dbg->model->canDeform == 0)
        return;

    CVec4 red, yellow, green, red2;
    red.x = 1.0f;    red.y = 0.0f;    red.z = 0.0f;    red.w = 1.0f;
    yellow.x = 1.0f; yellow.y = 1.0f; yellow.z = 0.0f; yellow.w = 1.0f;
    green.x = 0.0f;  green.y = 1.0f;  green.z = 0.0f;  green.w = 0.5f;
    red2.x = 1.0f;   red2.y = 0.0f;   red2.z = 0.0f;   red2.w = 1.0f;

    // Both arrow loops share these: shaft start, shaft end and the two barb ends.
    CDebugArrow arrow;
    CVec4 tail, tip, barb1, barb2;
    CVec4 minusX;                           // the axis across the arrow (row 0), turned round
    CVec4 centre;                           // scratch point: where the two ends begin, then the middles of the two side marks
    CVec4 dir;                              // scratch: the way from corner to corner, then the point on that line
    for (int i = 0; i < 8; i++) {
        float length = dbg->model->partScale[i];
        const SCarDamage *poses = dbg->damage;
        tail = poses->partInput[i].row[3];
        tip = poses->partInput[i].row[2] * length;
        tip = Vec4Add(tail, tip);
        barb1 = Vec4Sub(poses->partInput[i].row[0], poses->partInput[i].row[2]) * 0.2f * 0.3f;
        barb1 = Vec4Add(tip, barb1);
        minusX = -poses->partInput[i].row[0];
        barb2 = Vec4Sub(minusX, poses->partInput[i].row[2]) * 0.2f * 0.3f;
        barb2 = Vec4Add(tip, barb2);
        CDebugArrow *lines = &arrow;
        lines->Set(red, tail, tip, barb1, barb2);
        BeginSimpleDraw();
        BindDrawTexture(0);
        DrawLines(&dbg->def->m, lines->v, 6);
        ResetAlphaBlend();
    }

    {
        // As high and wide as the car's box, where the front and the rear end begin.
        const SCarPartModel *body = dbg->model;
        const SCarDamage *poses = dbg->damage;
        CVec4 front = PartAnchorAt(poses, body, BONE_FRONT, BONE_ROOF_FRONT, true, centre);
        CVec4 rear = PartAnchorAt(poses, body, BONE_REAR, BONE_ROOF_REAR, false, centre);
        dbg->DrawRect(body->boxMin.x, body->boxMin.y, front.z, body->boxMax.x, body->boxMax.y, front.z, &green);
        body = dbg->model;
        dbg->DrawRect(body->boxMin.x, body->boxMin.y, rear.z, body->boxMax.x, body->boxMax.y, rear.z, &green);
    }

    DrawSideMark(dbg, BONE_REAR_PLUS_X, BONE_FRONT_PLUS_X, &red2, centre, dir);
    DrawSideMark(dbg, BONE_REAR_MINUS_X, BONE_FRONT_MINUS_X, &red2, centre, dir);

    // The arrow of a part's piece: as for the bones above, but yellow, and the piece's place must be worked out.
    for (int i = 0; i < dbg->def->model->numParts; i++) {
        for (int k = 0; k < 2; k++) {
            CMatrix product = dbg->damage->partPairB[i * 2 + k] * dbg->damage->partBase[i];
            CMatrix piece;
            piece = product;
            float length = dbg->damage->pairLength[i * 2 + k];
            tail = piece.row[3];
            tip = piece.row[2] * length;
            tip = Vec4Add(tail, tip);
            barb1 = Vec4Sub(piece.row[0], piece.row[2]) * 0.2f * 0.3f;
            barb1 = Vec4Add(tip, barb1);
            minusX = -piece.row[0];
            barb2 = Vec4Sub(minusX, piece.row[2]) * 0.2f * 0.3f;
            barb2 = Vec4Add(tip, barb2);
            CDebugArrow *lines = &arrow;
            lines->Set(yellow, tail, tip, barb1, barb2);
            BeginSimpleDraw();
            SetDebugUntextured();
            DrawLines(&dbg->def->m, lines->v, 6);
            ResetAlphaBlend();
        }
    }

    CMatrix view = g_graphicsManager.m_currentView->m_target->m_placement.ToMatrix();
    dbg->DrawBoxes();
}
