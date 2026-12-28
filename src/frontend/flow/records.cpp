// Menu-flow state of the player's own records (CB3MyBurnoutRecordsState, g_menuFlow+0x2C8): the choice of the kind of
// event and the region, and the screen with the records of the tracks or junctions there.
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
#include "core/consts/highlightfade.h"

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants155(float r) { return r * krPopupWidth; }
#include "frontend/flow.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00069210
// Shows the choice screen (g_screenMgr+0x3294); accepting it opens the detail screen
// (g_screenMgr+0xFF8) for the two stored choices, "back" returns to the driver details, or from
// the records to the choice screen. ChoiceViewShow (0x89950) must be called in each arm by itself.
void CB3MyBurnoutRecordsState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        ChoiceViewShow((CChoiceView *)&g_screenMgr.m_recordsSelect, 0);
        m_mode = MODE_CHOICE;
        return;

    case FLOW_MSG_RESULT:
        if (b != CFeFade::RESULT_DONE_0) {
            if (b != CFeFade::RESULT_BACK)
                return;
            switch (m_mode) {
            case MODE_CHOICE:
                g_menuFlow.SetState(kMenuStateMyBurnout, 0);
                m_mode = MODE_CHOICE;
                return;
            case MODE_RECORDS:
                ChoiceViewShow((CChoiceView *)&g_screenMgr.m_recordsSelect, 1);
                m_mode = MODE_CHOICE;
                return;
            }
            return;
        }
        OpenDetail(&g_screenMgr.m_myBurnoutRecords, g_screenMgr.m_recordsSelect.m_choiceA, g_screenMgr.m_recordsSelect.m_choiceB);
        m_mode = MODE_RECORDS;
        return;
    }
}
