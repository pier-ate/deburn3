// PC port partial override of src/render/radialblur.cpp (docs/research/pc-port.md "Port build": a partial override
// includes the src/ TU through PORT_ORIGINAL_TU; "Ultrawide: Widescreen Fill").
//
// CGraphicsManager::SetView 0x2F380 and SetSplitViews 0x2F480 give the views their shape (ratio, view-window scale)
// from m_widescreen. Widescreen Fill widens them to the display's aspect, which a member defined here cannot do: the
// class declares SetView / SetSplitViews once, in include/render/graphicsmgr.h. So the original bodies are renamed
// in this TU only (the macros rename the class's declarations, the definitions and InitViewsAndFonts' own SetView(0)
// call, which runs once at start-up and is caught by the per-frame pass), and port/render/wideviews.cpp defines the
// real members: each calls the original through the forwarders below, then applies Fill.
#define SetView(view) SetView_Xbox(view)
#define SetSplitViews() SetSplitViews_Xbox()
#include PORT_ORIGINAL_TU
#undef SetView
#undef SetSplitViews

void PortSetViewXbox(CGraphicsManager *gm, int view) { gm->SetView_Xbox(view); }
void PortSetSplitViewsXbox(CGraphicsManager *gm) { gm->SetSplitViews_Xbox(); }
