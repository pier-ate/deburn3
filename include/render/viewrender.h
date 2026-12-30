// The passes that draw a view (src/render/viewrender.cpp): the block of matrices and shader constants of the current view, the
// environment cube maps the cars reflect, the bloom, the blur at speed and the water textures.
#ifndef RENDER_VIEWRENDER_H
#define RENDER_VIEWRENDER_H

#include "render/graphicsmgr.h"

struct SBlurView;                       // render/blurview.h
void DrawSpeedBlur(SBlurView *rec);               // 0x42AD0 (record in EAX)
void __stdcall EndReflectView(CGraphicsManager *gm);     // 0x405F0 (ret 4) ends ReflectView: the view it saved is current again
void __stdcall InvertRigid(struct CMatrix *m);        // 0x40AE0 (ret 4) inverts a matrix of a rotation and a position
void __stdcall RestoreBackBuffer(class CGraphicsManager *gm);   // 0x402C0 (ret 4)

// 0x40660: refreshes the manager's view block (CGraphicsManager::m_viewMatrix, +0x500, and what follows it) from the camera of the
// current view and the device (block in EDX, manager pushed, ret 4). Must keep gm before block, for 0x3D9E0.
class CGraphicsManager;
void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *block);

// 0x40310: builds the texture-projection matrix `out` from the camera matrix `cam` (EAX,
// ECX) and the manager (pushed, ret 4; it reads the view window, m_viewWindowX and Y).
void __stdcall BuildTexProjMatrix(const struct CMatrix *cam, class CGraphicsManager *gm, struct CMatrix *out);

void __stdcall InitCubeProbe(SCubeProbe *probe);        // 0x40B90 (ret 4)

// 0x40CF0 (face in EAX, probe and position pushed, ret 8).
struct CVec4;
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);

// 0x3FEE0 (stdcall, ret 8): the lobby scene's environment cube map; caller 0x1AE6F0.
void __stdcall RenderLobbyCube(class CGraphicsManager *gm, const CVec4 *pos);
// 0x3FA20 (stdcall, ret 0xC): the race version, per view; caller 0x1AE340 (pos = that player's car).
void __stdcall RenderEnvCube(class CGraphicsManager *gm, const CVec4 *pos, int view);

// 0x3E520 (stdcall, ret 0xC): the view's bloom texture; callers 0x1AE340 and 0x1AE6F0. view = SBlurView::bloom of the current view;
// noTrail (the camera has cut to another view in this frame): nothing of the last frame's bloom is kept.
void __stdcall RenderBloom(class CGraphicsManager *gm, const float *view, unsigned char noTrail);

// 0x40820 (stdcall, ret 4): loads the water textures into the 18-entry array.
class CGtTexture;
bool __stdcall LoadWaterTextures(CGtTexture **out);

// The render states after and for the blur at speed.
void EndScreenBlurStates();                   // 0x41270 after it: depth and culling on again, no textures
void SetSpeedBlurPassStates();                       // 0x40F90 for it (nothing to do with water)

#endif
