// C_vt_003A9044: the game's source file of row 460 of config/xcu/header_profiles.csv. Part of ai_001.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "core/conv.h"

static const CgsID kStateDefault = 0xBA38E6DC828A38A1ui64;

class C_vt_003A9044 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

// FUNCTION: 0x00168cf0
// Plays the camera request passed in b, then returns to the default state on 0x0E.
void C_vt_003A9044::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        flow->m_camera = *(const CFlowCamera *)b;
        flow->m_camera.Start();
        break;
    case STATEMSG_UPDATE:
        flow->m_camera.Update();
        // fall through
    case STATEMSG_NOTIFY:
        if (a == 0x0E)
            flow->SetState(kStateDefault, b);
        break;
    }
}
