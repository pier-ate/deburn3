// PC port: the game-side graphics settings (docs/research/pc-port.md "Graphics settings"): Bloom, Motion blur and
// Scenery detail. Vehicle detail is applied with Widescreen Fill's LOD scaling in port/render/wideviews.cpp; the
// picture-side settings (anti-aliasing, anisotropic filtering, sharpening, the overlay) live in port/gfx and port/xd3d.
//
// - Bloom: CGraphicsManager::CompositeView 0x3DA90 (renamed in port/src/render/viewrender.cpp) adds the bloom texture with
//   the weight min(view[1] / 2, 1); the member below scales view[1] (a copy of the view record's first floats; the
//   original reads only [1]). RenderBloom 0x3E520 itself (the bright pass, the blur, the trail over the previous
//   frame's bloom) is unchanged, so the bloom keeps its shape and only its strength follows the slider.
// - Motion blur: port/src/render/viewrender.cpp (the race's speed blur, SpeedBlurPassB's strength) and
//   port/src/render/zoomblur.cpp (the boost zoom blur, DrawScreenBlur2's alpha) read PortMotionBlurScale.
// - Scenery detail: CInstancedMesh::Setup 0x3A740 (renamed in port/src/render/trackmesh.cpp) gets the instanced
//   scenery's switch distance between its detailed (mode 1) and far (mode 2) model; High doubles it (4x squared),
//   Ultra moves it to the type's draw distance (the detailed model everywhere it is drawn, the far one never). The
//   draw distance itself is the game's.
#include "render/graphicsmgr.h"
#include "render/instancedmesh.h"

#include <port/settings.h>

#include <stdio.h>

void PortCompositeViewXbox(CGraphicsManager *gm, const float *view);   // port/src/render/viewrender.cpp
void PortInstancedMeshSetupXbox(CInstancedMesh *lv, void *vb, int mode, const SMeshBox &box, int *type, float nearSq,
                              float farSq, float turnsPerSecond, bool rotate);   // port/src/render/trackmesh.cpp

float PortMotionBlurScale()
{
    int v = PortSettingsGet().motionBlur;
    return v >= 100 ? 1.0f : v <= 0 ? 0.0f : (float)v / 100.0f;
}

void CGraphicsManager::CompositeView(const float *view)
{
    int b = PortSettingsGet().bloom;
    static int s_logged = -1;
    static float s_loggedView = -1.0f;
    if (b != s_logged || view[1] != s_loggedView) {   // once per change: the game's weight and ours
        s_logged = b;
        s_loggedView = view[1];
        fprintf(stderr, "deburn3: bloom %d%%: composite weight %.3f -> %.3f\n", b, view[1] > 2.0f ? 1.0f : view[1] * 0.5f,
                (view[1] > 2.0f ? 1.0f : view[1] * 0.5f) * (b >= 100 ? 1.0f : b <= 0 ? 0.0f : (float)b / 100.0f));
    }
    if (b >= 100) {
        PortCompositeViewXbox(this, view);
        return;
    }
    float v[4] = {view[0], view[1], view[2], view[3]};
    float w = v[1] > 2.0f ? 2.0f : v[1];   // the original's clamp (weight <= 1), then the setting
    v[1] = b <= 0 ? 0.0f : w * ((float)b / 100.0f);
    PortCompositeViewXbox(this, v);
}

void CInstancedMesh::Setup(void *vb, int mode, const SMeshBox &box, int *type, float nearSq, float farSq, float spin,
                         bool rotate)
{
    int detail = PortSettingsGet().sceneryDetail;
    if ((mode == 1 || mode == 2) && detail != DETAIL_ORIGINAL && nearSq < farSq) {
        float n = detail == DETAIL_HIGH ? nearSq * 4.0f : farSq;   // squared distances: 2x the distance
        nearSq = n < farSq ? n : farSq;
    }
    PortInstancedMeshSetupXbox(this, vb, mode, box, type, nearSq, farSq, spin, rotate);
}
