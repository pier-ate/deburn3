// corona (config/tu_split.csv tu 482, 0x17E490-0x188750): crash effects (placeholder name; the
// range may hold several TUs). See include/physics/corona.h. Not yet attempted: most of the range.
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "core/conv.h"
#include "audio/trackaudio.h"
#include "vehicle/playercar.h"
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "core/matrix.h"

// 0x17E490 (EAX = return slot, EDX = placement): the third column of the placement's rotation,
// from the quaternion scaled by sqrt(2).
CVec4 PlacementDirection(const CQuatPos &q);

// FUNCTION: 0x0017e490 PlacementDirection (NONMATCHING z/w loaded into xmm0/xmm3 swapped (game: w=xmm0, reloads w from memory for r.w) and scheduling differs; tried: operand order, z*x first, r.z first, locals x/y/z/w, int copy of w, w rescaled)
CVec4 PlacementDirection(const CQuatPos &qp)
{
    CVec4 q = qp.rot * 1.4142135f;
    CVec4 r;
    r.x = q.w * q.y + q.z * q.x;
    r.y = q.y * q.z - q.w * q.x;
    r.z = 1.0f - q.x * q.x - q.y * q.y;
    r.w = q.w;
    return r;
}

// FUNCTION: 0x00188720
// Arms a timer record on first use: value 0, state 2, limit 0.8.
void ArmTimer(SFxTimer *t)
{
    if (t->state == 0) {
        t->value = 0.0f;
        t->state = 2;
        t->limit = 0.8f;
    }
}

// FUNCTION: 0x0017f6e0 ClearLists (NONMATCHING: LTCG bases the walk on list+0x10 not +0x12 (movs differ) and puts movzx of the count before the +0xc add; tried: index for, pointer walk, ushort/unsigned counters, list-pointer walk, float* walk)
// Zeroes the m_0c field of every particle in the three lists' live windows.
void CCoronaFx::ClearLists()
{
    for (int l = 0; l < 3; l++) {
        SFxList &list = lists[l];
        unsigned short s = list.start;
        SFxParticle *p = list.items + s;
        unsigned short d = list.end - s;
        if (d) {
            unsigned n = d;
            do {
                p->m_0c = 0.0f;
                p++;
            } while (--n);
        }
    }
}

// FUNCTION: 0x0017f670
// Anchors the effects 2 units behind the current view's placement and empties the lists.
void CCoronaFx::ResetAnchor()
{
    CViewTarget *t = g_currentView->m_target;
    CVec4 dir = PlacementDirection(t->m_placement);
    m_anchor.v = _mm_add_ps(t->m_placement.pos.v, (dir * -2.0f).v);
    for (int l = 0; l < 3; l++)
        lists[l].start = 0;
}

// FUNCTION: 0x0017f730
// Per-car update: the crash particles while the car is live (m_68), then the boost flame glow unless
// the car is flagged out (m_18fa).
void CCoronaFx::Func_17F730(SFxCar *car)
{
    CONV_STACK(car);
    if (car->m_68)
        FxSub187C70(this, car->m_10, car->m_1900);
    if (!car->m_18fa)
        Func_1871E0(car);
}

void BeginShapeParticleDraw();                  // 0x3C2A0
void EndShapeParticleDraw();                    // 0x3C790
void DrawShapePool(CShapeParticlePool *pool, int arg);   // 0x3C390 (pool in EDI, arg on the stack)

// FUNCTION: 0x0017f770
// Draws the mesh particles, the skid marks and (unless the HUD is hidden for the view) the scrapes.
void CCoronaFx::Render(int view)
{
    // g_graphicsManager+0x64: byte flag, set while the 3D scene is being drawn (TODO: name it).
    if (*((bool *)&g_graphicsManager + 0x64)) {
        BeginShapeParticleDraw();
        for (int i = 0; i < 4; i++)
            DrawShapePool(&pools[i], m_poolArg);
        EndShapeParticleDraw();
        ((CSkidMgr *)skidMgr)->Render();
        if ((&g_hudHidden)[view * 0x27E0])
            ((CScrapeMgr *)scrapeMgr)->Render();
    }
}

// FUNCTION: 0x0017e550
// The velocity of a hit entity: kind 3 scales its direction by the car's speed; the car kinds ask the car
// for its velocity at p; anything else gives zero (w is left as it was).
CVec4 __stdcall FxHitVelocity(SFxHitEnt *e, const CVec4 *p)
{
    CVec4 vel;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    unsigned char k = e->kind;
    if (k == 3) {
        float speed = *(float *)((char *)e->car + 0xC4);
        vel = e->dir->v20 * speed;
    } else if (k == 2 || k == 0 || k == 1 || k == 4 || k == 6 || k == 7) {
        vel = e->car->VelocityAt(p);
    }
    return vel;
}

// FUNCTION: 0x001805b0
// Moves a colour byte towards target * 255 by at most step * 510 per call.
void FxFadeByte(unsigned char *p, float target, float step)
{
    float cur = (float)*p;
    float tgt = target * 255.0f;
    float v;
    if (tgt > cur)
        v = MinF(cur + step * 510.0f, tgt);
    else
        v = MaxF(cur - step * 510.0f, tgt);
    *p = (unsigned char)(unsigned int)(v + 0.5f);
}

// FUNCTION: 0x00187be0
// Queues a glow sprite whose direction is vel scaled by the (positive) alignment of a with b.
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size)
{
    float d = b->Dot(*a);
    if (d > 0.0f) {
        CVec4 dir = *vel * d;
        owner->pool.Add(*pos, dir, 400.0f, size, 0.5f);
    }
}

// FUNCTION: 0x00180520 FxCrashUpdate (NONMATCHING only the wheel-state compare encodes base/index swapped: game `cmp byte [ecx+eax+0x4ac],3` (damage pointer as base), ours `[eax+ecx+0x4ac]`; everything else matches; tried: wheel[table], signed/unsigned flip, struct-field vs pointer local)
// Per-car crash update: refreshes the car's wheel points, runs the wheel effect for each wheel whose
// state is not 3 (the wheel order flips with bit 0 of a counter), updates the crashing-vehicle
// effect points and kicks the sound manager.
void FxCrashUpdate(CCoronaFx *fx, SFxCrashCar *car)
{
    struct { SFxDamage *dmg; SFxPoints pts; } s;
    s.dmg = car->damage;
    FxPoints180650(car->def + 0x5C, &s.pts);
    int flip = fx->m_64584 & 1;
    for (int i = 0; i < car->numWheels; i++) {
        int wheel = i ^ flip;
        if (s.dmg->wheelState[wheel] != 3)
            FxWheelEffect(fx, car, wheel, 0, &s.pts, 1, -1);
    }
    FxUpdatePoints(car, &s.pts, fx);
    FxSoundSub(&g_soundMgr.m_pad47A0[256], car);        // 0x40FBB0 = g_soundMgr + 0x48A0
}

// FUNCTION: 0x00186bb0
// Plays the hit sound for a car at its anchor, and for types 3 and 5..6 also runs the second effect.
void SFxHitCar::HitSound(int type, int arg)
{
    CVec4 pos = m_vecs->v30;
    g_trackAudio.Func_14E510(type, &pos, 1, m_194);
    if (type == 3 || (type > 4 && type <= 6))
        Func_187E40(arg, &g_fxTable60DFD0);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
char g_fxTable60DFD0;                                    // 0x0060dfd0
// ==== end datadefs ====

// FUNCTION: 0x0017e7f0
CVec4 FxPlacePos(SFxPlaceCar *car, const CVec4 *pos)
{
    if (g_playerFlows[car->m_racer->progress.playerIndex].m_flags & 0x20) {
        CVec4 local;
        local = TransformPoint(car->m_70, *pos);
        if (local.z > 0.0f) {
            float s = -1.0f;
            CVec4 r;
            r.v = _mm_add_ps(pos->v, (car->m_matrix->row[2] * s).v);
            return r;
        }
    }
    return *pos;
}
