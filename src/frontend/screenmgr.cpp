// Front-end screen manager TU (config/tu_split.csv tu 120, 0x63B80-0x63F50, .CRT$XCU segment 113).
// Owns g_screenMgr, the single instance of every front-end screen class.
#include "frontend/screenmgr.h"

CScreenMgr g_screenMgr;                 // 0x00559390, constructed by this TU's .CRT$XCU segment 113

// FUNCTION: 0x00063b80 ??0CScreenMgr@@
// Only installs the member vtables; called from the dynamic initialiser 0x26AED0 (this in EAX).
CScreenMgr::CScreenMgr()
{
}
