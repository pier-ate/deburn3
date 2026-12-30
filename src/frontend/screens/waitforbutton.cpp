// The update of two screens that only wait for a button (CWaitForButtonPage, CB3AwardPresentationPage).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants244(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"

// FUNCTION: 0x0008d6c0
// Slot 0 of both CWaitForButtonPage (g_screenMgr+0x37F4) and CB3AwardPresentationPage (+0xD88): once
// pad 0 confirms, start the fade-out.
void CWaitForButtonPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN && g_game.input.MenuAccept(0))
        BeginScreenExit(false);
}
