// The end of a front-end view. (Not network code.)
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
CVec2 g_feViewHeader(0.5f, 0.5f);               // 0x00409710


// FUNCTION: 0x000fac70
// Closes the view that is open: draws what is still waiting, hands over the view's bounds, lets the view go and shows the
// picture. (This function's code also depends on FeEndViewQuad in frontend/widgets/satnav.cpp, which takes its
// address for OpenIntro.)
void FeEndView(int unused, const CFeBounds *bounds)
{
    CFeViewRecord *rec = g_feViewRecord;
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
    *(CVec2 *)rec->header = g_feViewHeader;
    rec->bounds.v[0] = bounds->v[0];
    rec->bounds.v[1] = bounds->v[1];
    rec->bounds.v[2] = bounds->v[2];
    rec->bounds.v[3] = bounds->v[3];
    rec->bounds.v[4] = bounds->v[4];
    rec->bounds.v[5] = bounds->v[5];
    rec->m_20 = 0.0f;
    rec->m_24 = 0.0f;
    rec->m_28 = 0.0f;
    rec->m_oneQuad = true;
    if (g_graphicsManager.m_feViewPasses && g_game.current != &g_special) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
    RwObjectRelease((int)g_feView->m_camera);
    g_feView = 0;
    g_feViewRecord = 0;
    g_graphicsManager.RenderWater(0);
    Set2DRenderStates();
}
