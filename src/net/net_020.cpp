// 0x104410: receive side of a variable-length net message (payload size at +0x10, data at +0x18).
// 0x104440: voice chat start-up for the online manager.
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

struct CNetMsgData : CNetMsgHeader
{
    int  size;                      // +0x10
    int  pad14;                     // +0x14
    char data[1];                   // +0x18

    bool Receive(void *out);
};

// FUNCTION: 0x00104410
bool CNetMsgData::Receive(void *out)
{
    if (flags & NETMSG_PENDING) {
        memcpy(out, data, size);
        flags &= ~NETMSG_PENDING;
        return true;
    }
    return false;
}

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
