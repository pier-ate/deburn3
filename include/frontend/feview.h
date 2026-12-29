// The front end's 3D view and the speed blur over it: FeEndView (0xFAC70) sets the blur, draws it with the passes at 0x41480 and
// 0x41EC0 and closes the view.
#ifndef FRONTEND_FEVIEW_H
#define FRONTEND_FEVIEW_H

#include "core/inobject.h"
#include "cg1/twod.h"
#include "render/graphicsmgr.h"
#include "render/blurview.h"
#include "game/b3game.h"

// What FeEndView puts into the record: the settings of the speed blur (mask size, distances of the samples, strength), not a
// rectangle.
struct CSpeedBlurSettings
{
    float v[6];
};

#define g_feView IN_OBJECT(g_graphicsManager.m_currentView, 0, CViewCamera **)  // 0x004D6520 the current view (cg1/viewcamera.h)
#define g_feViewRecord IN_OBJECT(g_graphicsManager.m_currentBlurView, 0, SBlurView **)  // 0x004D6524 its effects (render/blurview.h)
extern CVec2 g_feBlurCentre;                    // 0x00409710 (0.5, 0.5)

// 0x1C6F30 HudEndBatch (render2d/batch2d, app/racetask.h): closes the 2D batch.
void HudEndBatch();
// 0x41480 (record in EBX) and 0x41EC0 (record in ESI): the two passes of the speed blur over a view.
void SpeedBlurPassA(SBlurView *rec);
void SpeedBlurPassB(SBlurView *rec);
// 0x1D9280 is RenderWare's RwCameraEndUpdate (rw/rwcore.h): it ends the drawing through a camera and releases nothing, whatever
// this name says. `obj` is the RwCamera * (cdecl, on the stack; game/gameobj.cpp declares it too).
void RwObjectRelease(int obj);
// 0x1C6B30: puts the device into the 2D library's state.
void Set2DRenderStates();

// 0xFAC70: draws the speed blur with these settings and closes the open view (the first argument is unused).
void FeEndView(int unused, const CSpeedBlurSettings *settings);

#endif
