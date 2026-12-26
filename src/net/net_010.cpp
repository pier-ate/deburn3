// Message-state reset for the online session and its players.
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
#include "core/consts/oldnames.h"
#include "net/netsession_min.h"
#include "core/conv.h"

// FUNCTION: 0x000FBED0
void CNetPlayer::ResetMessages()
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        m_inSlots[i].msg->Reset();
        if (m_outSlots[i].msg)
            m_outSlots[i].msg->Reset();
    }
}
