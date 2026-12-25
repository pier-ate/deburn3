// The front end's off-screen 3D view record (net_002 0xFAC70 closes it). Placeholder names.
//
// A record (0x34 bytes) is filled while a view is open: a 2-word header, the view's bounds
// (six floats) and a few flags; the 3D passes at 0x41480/0x41EC0 read it through EBX/ESI.
#ifndef FRONTEND_FEVIEW_H
#define FRONTEND_FEVIEW_H

#include "core/inobject.h"
#include "cg1/twod.h"
#include "render/graphicsmgr.h"
#include "game/raceobj.h"

struct CFeBounds
{
    float v[6];
};

struct CFeViewRecord
{
    unsigned int header[2];             // +0x00 copied from kFeViewHeader
    CFeBounds    bounds;                // +0x08
    float        m_20, m_24, m_28;      // +0x20 cleared
    int          m_2C;                  // +0x2C
    bool         m_30;                  // +0x30 set once the record is complete
};

struct CFeView
{
    char  pad00[0x58];
    void *handle;                       // +0x58 the RenderWare object released at the end
};

extern class CViewCamera *g_currentView;  // 0x004D6520
#define g_feView IN_OBJECT(g_currentView, 0, CFeView **)  // 0x004D6520
extern void *g_currentView2;  // 0x004D6524
#define g_feViewRecord IN_OBJECT(g_currentView2, 0, CFeViewRecord **)  // 0x004D6524
extern bool           g_feViewPasses;           // 0x004D61D2 run the extra 3D passes
extern unsigned int   g_feViewHeader[2];        // 0x00409710

// 0x1C6F30 HudEndBatch (render2d_006, app/racetask.h): closes the 2D batch. esc230: it was declared here as
// Finish2D, a name with no body (a trap in the final link).
void HudEndBatch();
// 0x41480 (record in EBX) and 0x41EC0 (record in ESI): the view's 3D passes.
void FeViewPassA(CFeViewRecord *rec);
void FeViewPassB(CFeViewRecord *rec);
// 0x1D9280 RwObjectRelease (RenderWare, cdecl, object on the stack; game/gameobj.cpp declares it too). esc230: it
// was declared here as FeReleaseHandle, a name with no body (a trap in the final link).
void RwObjectRelease(int obj);
// 0x1C6B30: presents the 2D layer (tail-called).
void Present2D();

// 0xFAC70: closes the open view with its bounds (the first argument is unused).
void FeEndView(int unused, const CFeBounds *bounds);

#endif
