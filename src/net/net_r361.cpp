// net_r361: the game's source file of row 361 of config/xcu/header_profiles.csv. Part of net_020.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <string.h>
#include "net/netmsg.h"
#include "net/netvoice.h"

// Owned by the game object (0x004A71A0): the pad that is driving the menus, and whether it is set.
struct SActivePad
{
    char pad;                       // 0x004AED45
    char unk;                       // 0x004AED46
    bool valid;                     // 0x004AED47

    char Port() const
    {
        if (!valid)
            return -1;
        return pad;
    }
};
#define g_activePad IN_OBJECT(g_game, 0x7ba5, SActivePad *)  // 0x004AED45

// FUNCTION: 0x00104440
bool CNetComms::VoiceInit()
{
    if (m_voip == 0) {
        m_numVoicePeers = 0;
        for (int i = 0; i < VOICE_MAX_PEERS; i++) {
            m_voicePeers[i].playerId = -1;
            m_voicePeers[i].active = false;
        }
        m_voip = VoipStartup(VOICE_MAX_PEERS);
        m_voiceMode = VOICE_HEADSET;
        m_voiceModeWanted = VOICE_HEADSET;
        VoipControl(m_voip, VOIP_CTRL_PORT, g_activePad.Port());
    }
    return true;
}
