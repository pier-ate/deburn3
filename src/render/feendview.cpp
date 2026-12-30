// The end of a view of the menus, with its speed blur.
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
#include <string.h>
#include "frontend/barsprites.h"
#include "frontend/feview.h"
#include "cg1/viewcamera.h"
#include "frontend/scrollbar.h"
CVec2 g_feBlurCentre(0.5f, 0.5f);               // 0x00409710


// FUNCTION: 0x000fac70
// The draw function of a sprite (PFN_FeSpriteDraw) that draws nothing itself: what was drawn before it gets the speed blur, what comes
// after it stays sharp. It draws the 2D batch that is still waiting, runs the two passes of the blur (unless they are switched off or
// two players share the screen), ends the view's camera and begins the view of the whole screen, in the 2D library's state. `unused`
// is the sprite; `settings` are its members from +0x20 on, filled by FeEndViewQuad (frontend/widgets/satnav.cpp) for the map's intro,
// the only user.
// (This function's code also depends on FeEndViewQuad, which takes its address.)
void FeEndView(int unused, const CSpeedBlurSettings *settings)
{
    SBlurView *rec = g_feViewRecord;
    if (g_2dBatchCount > 0)
        Flush2D();
    End2D();
    *(CVec2 *)&rec->centreX = g_feBlurCentre;
    rec->sizeW = settings->v[0];
    rec->sizeH = settings->v[1];
    rec->tapX = settings->v[2];
    rec->tapY = settings->v[3];
    rec->f18 = settings->v[4];
    rec->strength = settings->v[5];
    rec->dir.x = 0.0f;
    rec->dir.y = 0.0f;
    rec->dir.z = 0.0f;
    rec->oneQuad = true;
    if (g_graphicsManager.m_screenBlurOn && g_game.current != &g_splitScreenStage) {
        SpeedBlurPassA(rec);
        SpeedBlurPassB(rec);
    }
    RwCameraEndUpdate(g_feView->m_camera);
    g_feView = 0;
    g_feViewRecord = 0;
    g_graphicsManager.StartView(0);
    Set2DRenderStates();
}
