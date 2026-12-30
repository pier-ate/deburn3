// Voice chat queries and peer management for the network comms object (0x0057392C).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include <string.h>
#include "net/netvoice.h"

// Out-of-line copy of the header inline (it is inlined into CycleVoiceMode, net/voicemode). It sits at
// the start of this module, before the module's own functions.
// FUNCTION: 0x001044C0 ?HasHeadset@CNetComms@@
HEADER_INLINE(bool CNetComms::HasHeadset())

// The icon of the local player's voice chat (VOICEICON_). The caller (0x9FBA5, frontend/online/lobbypage.cpp) makes a VOICESTATE_
// of it and sends that to the others (net/netmsgvoicestate.cpp).
// FUNCTION: 0x001044E0
int CNetComms::GetVoiceIcon()
{
    if (m_voip != 0) {
        int status = VoipLocal(m_voip);
        if (status & VOIP_LOCAL_HEADSETOK) {
            if (m_voiceMode == VOICE_SPEAKERS)
                return VOICEICON_SPEAKERS;
            return m_voiceMode == VOICE_OFF ? VOICEICON_OFF : VOICEICON_HEADSET;
        }
        if (!(status & VOIP_LOCAL_NOHEADSET))
            return m_voiceMode == VOICE_SPEAKERS ? VOICEICON_SPEAKERS : VOICEICON_OFF;
    }
    return VOICEICON_NONE;
}

// FUNCTION: 0x00104530
bool CNetComms::RemoveVoicePeer(int playerId)
{
    for (int i = 0; i < m_numVoicePeers; i++) {
        if (m_voicePeers[i].playerId == playerId) {
            VoipDisconnect(m_voip, m_voicePeers[i].connId);
            m_voicePeers[i].playerId = -1;
            m_voicePeers[i].active = false;
            m_voicePeers[i].addr[0] = 0;
            for (int j = i; j < m_numVoicePeers - 1; j++)
                m_voicePeers[j] = m_voicePeers[j + 1];
            m_numVoicePeers--;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x001045F0
bool CNetComms::ConnectVoicePeer(int playerId, const char *addr)
{
    for (int i = 0; i < VOICE_MAX_PEERS; i++) {
        if (m_voicePeers[i].playerId == playerId) {
            m_voicePeers[i].active = true;
            strcpy(m_voicePeers[i].addr, addr);
            m_voicePeers[i].connId = VoipConnect(m_voip, -1, 0, SocketInTextGetAddr(addr), 6000, 6000);
            return true;
        }
    }
    return false;
}
