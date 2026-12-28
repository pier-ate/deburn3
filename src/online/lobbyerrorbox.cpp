// Showing an error of the lobby in a message box.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants277(float r) { return r * krPopupTop + r * krPopupWidth; }
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "online/lobbyerrorbox.h"
#include <string.h>
#include "cg1/lobbyclient.h"
#include "cg1/unicode.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/progressiondata.h"
#include "frontend/online/lobbypage.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "game/savegame.h"

// FUNCTION: 0x000b4a90
void __stdcall ShowLobbyError(int code)
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    const unsigned short *text = g_textBank->strings[g_netSession.ErrorTextId(code)];
    FeSetPrompt(MSGBOX_OK, text, ANSWER_OK, false);
}
extern void (*g_onlineFree)(void *mem);     // 0x007593D8

// Two places on the screen; nothing reads them.
#include "core/vec2.h"
CVec2 g_unread406250(200.0f, 120.0f);                    // 0x00406250
CVec2 g_unread406258(220.0f, 120.0f);                    // 0x00406258
