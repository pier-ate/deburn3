// app_r006. Part of feloadtask.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/constvector.h"
extern const CConstVector kXAxis, kYAxis, kZAxis;       // 0x003F8110, 0x003F8120, 0x003F8130: see g_unread3F8200 below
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
#include "frontend/felobby.h"
#include "frontend/widgetmgr.h"         // g_widgetMgr.m_w60C0.m_slotB (the lobby cursor; esc71)
#include "audio/musicplayer.h"
#include "game/raceobj.h"
#include "app/appstate.h"
#include "render/graphicsmgr.h"
#include "cg1/audioengine.h"
#include "core/valuedb.h"
#include "game/eventrequest.h"
#include "frontend/loadscreen.h"
#include "frontend/menuflow.h"
#include "audio/soundmgr.h"
#include "audio/trackaudio.h"
#include "cg1/audiostream.h"
#include "gamemodes/statustable_aae48.h"
#include "game/locks.h"
#include "world/environment.h"
#include "world/trackbloom.h"
#include "net/netsession_min.h"
#include "game/statustable.h"
#include "audio/sfxplayer.h"
#include "core/loadqueue.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 6 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krStateMachineValue250 = 250.0f;                            // no reader found, the meaning is not known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants6(float r) { return r * krStateMachineValue250 + r * krHalfFrame; }

// FUNCTION: 0x000146e0 ?SetState@CStateMachine@@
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

// (q33x) The unit axes of core/vec4.h, from core/vecdata.cpp: the first constant vectors of the program lie among this file's data (row 6).
// A CVec4 with four numbers is start-up code for our compiler, a CVec4F is not (core/vec4init.h); the header's names are aliases.
#include "core/vec4init.h"
// (dp1) The axes are no objects of their own: 0x3F8110-0x3F813F are the first vectors of this row, kXAxis, kYAxis and kZAxis of worldaxes.h. Other files
// read this file's copy, as they would through an inline function of a header whose first copy LTCG keeps; such a function is not written, so the three get
// external linkage here (in front of the include) and the names of core/vec4.h are tied to them.
CVec4F g_unread3F8200(0.5f, 0.5f, 0.5f, 1.0f);           // 0x003F8200 (q38x: a middle grey; nothing reads it)
CVec4F g_vecOriginData(0.0f, 0.0f, 0.0f, 0.0f);          // 0x004A1F70 (q35x: from net/C_vt_003AC6E8.cpp; row 6 like the axes, in the block of the zero vectors)
// (q35x) CVec4 is a struct: U in the names. From q33x until now the three aliases had V (class) and tied nothing, so in the linked program every reader of
// an axis (all identity matrices) read the first bytes of the image instead. tools/objextent.py lists such names as UNDEF.
#pragma comment(linker, "/alternatename:?g_vecX@@3UCVec4@@B=?kXAxis@@3UCConstVector@@B")
#pragma comment(linker, "/alternatename:?g_vecY@@3UCVec4@@B=?kYAxis@@3UCConstVector@@B")
#pragma comment(linker, "/alternatename:?g_vecZ@@3UCVec4@@B=?kZAxis@@3UCConstVector@@B")
#pragma comment(linker, "/alternatename:?g_vecOrigin@@3UCVec4@@A=?g_vecOriginData@@3UCVec4F@@A")
