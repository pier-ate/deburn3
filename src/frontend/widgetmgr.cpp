// Front-end widget manager TU (config/tu_split.csv tu 116, 0x603A0-0x60570, .CRT$XCU segment 109).
// Owns g_widgetMgr, the single instance of every front-end widget class.
#include "frontend/widgetmgr.h"

CWidgetMgr g_widgetMgr;                 // 0x0054FF30, constructed by this TU's .CRT$XCU segment 109

// FUNCTION: 0x000603a0 ??0CWidgetMgr@@
// Only installs the member vtables; called from the dynamic initialiser 0x269510 (this in EAX).
CWidgetMgr::CWidgetMgr()
{
}
