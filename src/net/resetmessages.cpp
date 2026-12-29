// Clearing the messages of one player: those to him and those from him, of every registered type. The session's own are
// cleared in sessionreset.cpp.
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
#include "net/netsession_min.h"
#include "core/conv.h"

// FUNCTION: 0x000FBED0
void CNetPlayer::ResetMessages()
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        m_sendSlots[i].msg->Reset();
        if (m_receiveSlots[i].msg)
            m_receiveSlots[i].msg->Reset();
    }
}
