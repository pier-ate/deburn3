// CStateMachine::SetState: leaves the current state of a state machine and enters another. Also the unit axes g_vecX,
// g_vecY, g_vecZ and the origin, which all other files read.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/constvector.h"
extern const CConstVector kXAxis, kYAxis, kZAxis;       // 0x003F8110, 0x003F8120, 0x003F8130: see g_middleGrey below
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "core/conv.h"
#include <xtl.h>
#include <stdio.h>
#include <string.h>
#include "input/options.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "frontend/screenmgr.h"
#include "frontend/carpictures.h"
#include "frontend/widgetmgr.h"         // g_widgetMgr.m_carView.m_slotB
#include "audio/musicplayer.h"
#include "game/b3game.h"
#include "app/appstate.h"
#include "render/graphicsmgr.h"
#include "cg1/audioengine.h"
#include "core/valuedb.h"
#include "game/eventrequest.h"
#include "frontend/raceresults.h"
#include "frontend/menuflow.h"
#include "audio/soundmgr.h"
#include "audio/trackaudio.h"
#include "cg1/audiostream.h"
#include "gamemodes/memorymanagerxbox.h"
#include "game/memoryblock.h"
#include "world/environment.h"
#include "world/statictrack.h"
#include "net/netsession.h"
#include "game/memorymanager.h"
#include "audio/sfxplayer.h"
#include "core/loadqueue.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krStateMachineValue250 = 250.0f;                            // no reader found, the meaning is not known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants6(float r) { return r * krStateMachineValue250 + r * krHalfFrame; }

// FUNCTION: 0x000146e0 ?SetState@CStateMachine@@
// Leaves the current state and enters the one with the id `id`. `arg` goes to both; what it means is up to the states. Nothing happens
// if that state is current already. If the table has no such id (STATEID_NONE), no state is current afterwards.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    CState *next = FindState(id);
    if (m_current == next)
        return;
    OnLeave(next, arg);
    CState *prev = m_current;
    m_current = next;
    if (m_clock) {
        m_enterTime = m_clock->m_time;
        if (next)
            next->m_enterTime = m_clock->m_time;
    }
    OnEnter(prev, arg);
}

// The origin and the unit axes of core/vec4.h, and a grey. The two that are defined here must be CVec4F: a CVec4 with four numbers
// would be start-up code (core/vec4init.h).
#include "core/vec4init.h"
// g_vecX, g_vecY and g_vecZ are other names of kXAxis, kYAxis and kZAxis (0x3F8110-0x3F813F, core/consts/worldaxes.h) in this
// file, so these three must be visible to the linker (the `extern` line at the top).
CVec4F g_middleGrey(0.5f, 0.5f, 0.5f, 1.0f);           // 0x003F8200 a middle grey; nothing reads it
CVec4F g_vecOriginData(0.0f, 0.0f, 0.0f, 0.0f);          // 0x004A1F70
// CVec4 is a struct, so its letter in these names must be U. With another letter the linker reports nothing, and every reader
// of an axis gets wrong numbers.
#pragma comment(linker, "/alternatename:?g_vecX@@3UCVec4@@B=?kXAxis@@3UCConstVector@@B")
#pragma comment(linker, "/alternatename:?g_vecY@@3UCVec4@@B=?kYAxis@@3UCConstVector@@B")
#pragma comment(linker, "/alternatename:?g_vecZ@@3UCVec4@@B=?kZAxis@@3UCConstVector@@B")
#pragma comment(linker, "/alternatename:?g_vecOrigin@@3UCVec4@@A=?g_vecOriginData@@3UCVec4F@@A")
