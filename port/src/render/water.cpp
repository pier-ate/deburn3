// PC port partial override of src/render/water.cpp (docs/research/pc-port.md "Port build": a partial override includes
// the src/ TU through PORT_ORIGINAL_TU; "Graphics settings": the Bloom and Motion blur sliders).
//
// - CGraphicsManager::CompositeView 0x3DA90 adds the view's bloom texture (+0x8D8) to the scene with the weight
//   min(view[1] / 2, 1) (pixel constant c0.a, ps = 2 * (t0 + t1 * c0.a)). The member cannot be redefined after the
//   class, so it is renamed here (the macro renames the class's declaration and the definition) and
//   port/render/postfx.cpp defines the real member, which calls the original through the forwarder below with view[1]
//   scaled by the Bloom setting.
// - FeViewDrawPasses 0x42AD0 runs the race's per-frame speed blur: FeViewPassA 0x41480 smears the picture into the
//   320x240 target gm+0x8A8 (no blending), FeViewPassB 0x41EC0 lays it over the back buffer with SRCALPHA /
//   INVSRCALPHA and the alpha strength * 255 (record +0x1C). The Motion blur setting scales that strength for pass B
//   only, so the blend weight follows the slider linearly; 0 skips both passes, 100 % calls the original.
#define CompositeView(view) CompositeView_Xbox(view)
#define FeViewDrawPasses(rec) FeViewDrawPasses_Xbox(rec)
#include PORT_ORIGINAL_TU
#include "render/graphicsmgr.h"
#undef CompositeView
#undef FeViewDrawPasses

float PortMotionBlurScale();   // port/render/postfx.cpp: the Motion blur setting, 0..1

void PortCompositeViewXbox(CGraphicsManager *gm, const float *view) { gm->CompositeView_Xbox(view); }

void (FeViewDrawPasses)(CFeViewRecord *rec)
{
    float k = PortMotionBlurScale();
    if (k >= 1.0f) {
        FeViewDrawPasses_Xbox(rec);
        return;
    }
    if (k <= 0.0f || !g_graphicsManager.m_feViewPasses || (void *)g_session == (void *)&g_game.crashSetup2P)
        return;
    FeViewPassA(rec);
    SFeViewBlurRec *r = (SFeViewBlurRec *)rec;
    float saved = r->strength;
    r->strength = saved * k;
    FeViewPassB(rec);
    r->strength = saved;
}
