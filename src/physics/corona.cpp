// corona (config/tu_split.csv tu 482, 0x17E490-0x188750): crash effects (placeholder name; the
// range may hold several TUs). See include/physics/corona.h. Not yet attempted: most of the range.
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "core/conv.h"
#include "audio/trackaudio.h"

// 0x17E490 (EAX = return slot, EDX = placement): a direction derived from a placement; the
// callers need it as a vector. Not yet decompiled.
CVec4 PlacementDirection(const CQuatPos &q);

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

// FUNCTION: 0x00186bb0
// Plays the hit sound for a car at its anchor, and for types 3 and 5..6 also runs the second effect.
void SFxHitCar::HitSound(int type, int arg)
{
    CVec4 pos = m_vecs->v30;
    g_trackAudio.Func_14E510(type, &pos, 1, m_194);
    if (type == 3 || (type > 4 && type <= 6))
        Func_187E40(arg, &g_fxTable60DFD0);
}
