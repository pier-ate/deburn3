// The front end's off-screen 3D view record (0xFAC70 closes it).
//
// A record (0x34 bytes) is filled while a view is open: a 2-word header, the view's bounds
// (six floats) and a few flags; the 3D passes at 0x41480/0x41EC0 read it.
#ifndef FRONTEND_FEVIEW_H
#define FRONTEND_FEVIEW_H

#include "core/inobject.h"
#include "cg1/twod.h"
#include "render/graphicsmgr.h"
#include "game/b3game.h"

// What FeEndView puts into the record: the settings of the speed blur (mask size, distances of the samples, strength), not a
// rectangle.
struct CSpeedBlurSettings
{
    float v[6];
};

// The speed blur of the current view (g_graphicsManager.m_currentView2). render/water.cpp, which draws it, has the names of the
// fields (SFeViewBlurRec); `header` is the centre of the mask.
struct CFeViewRecord
{
    unsigned int header[2];             // +0x00 copied from g_feViewHeader
    CSpeedBlurSettings    blur;                // +0x08
    float        m_20, m_24, m_28;      // +0x20 cleared
    int          m_2C;                  // +0x2C
    bool         m_oneQuad;             // +0x30 blur with one quad over the whole picture (SFeViewBlurRec in render/water.cpp)
};

#define g_feView IN_OBJECT(g_graphicsManager.m_currentView, 0, CViewCamera **)  // 0x004D6520 the current view (cg1/viewcamera.h)
#define g_feViewRecord IN_OBJECT(g_graphicsManager.m_currentView2, 0, CFeViewRecord **)  // 0x004D6524
extern CVec2 g_feViewHeader;                    // 0x00409710 (0.5, 0.5)

// 0x1C6F30 HudEndBatch (render2d/batch2d, app/racetask.h): closes the 2D batch.
void HudEndBatch();
// 0x41480 (record in EBX) and 0x41EC0 (record in ESI): the view's 3D passes.
void FeViewPassA(CFeViewRecord *rec);
void FeViewPassB(CFeViewRecord *rec);
// 0x1D9280 RwObjectRelease (RenderWare, cdecl, object on the stack; game/gameobj.cpp declares it too).
void RwObjectRelease(int obj);
// 0x1C6B30: presents the 2D layer (tail-called).
void Set2DRenderStates();

// 0xFAC70: closes the open view with its bounds (the first argument is unused).
void FeEndView(int unused, const CSpeedBlurSettings *bounds);

#endif
