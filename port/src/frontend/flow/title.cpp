// PC port partial override of src/frontend/flow/title.cpp (docs/research/pc-port.md "The PAL release"): with a PAL disc START on
// the title goes to the language screen the first time (PAL 0x6C410); the USA release never shows that screen. The state
// "main menu" that the title's OnMessage names once becomes the one to go to.
#include "frontend/flow.h"
#include "game/eventrequest.h"
#include <port/region.h>

static unsigned __int64 StateAfterTitle()
{
    return PortIsPal() && !g_eventRequest.m_languagePicked ? kMenuStateLanguageSelect : kMenuStateMainMenu;
}

#define kMenuStateMainMenu StateAfterTitle()
#include PORT_ORIGINAL_TU
#undef kMenuStateMainMenu
