// PC port partial override of src/frontend/screens/mainmenuupdate.cpp (docs/research/pc-port.md "PC SETTINGS and
// QUIT in the main menu").
//
// CB3MainMenuPage::Update (0x782C0) is renamed here to Update_Xbox, and the real one asks PortMainMenuUpdate first, which runs the
// PC SETTINGS and QUIT rows. The rest of the file is unchanged. The headers come first, so that only the definition is renamed;
// the macro around screenmgr.h declares the second name next to PollPrompt, which only CB3MainMenuPage has in there.
#define PollPrompt PollPrompt(); void Update_Xbox
#include "frontend/screenmgr.h"
#undef PollPrompt
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "net/netsession.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/boardinput.h"
#include "frontend/flowscreens.h"
#include "frontend/feheap.h"
#include "frontend/femisc.h"
#include "frontend/backgroundstart.h"
#include "app/feloader.h"
#include "core/conv.h"
#include "core/startvalue.h"
#include "cg1/wstring.h"
#include "score/crashmessage.h"

#include <port/mpmenu.h>

#define Update Update_Xbox
#include PORT_ORIGINAL_TU
#undef Update

void CB3MainMenuPage::Update()
{
    if (!PortMainMenuUpdate())
        Update_Xbox();
}
