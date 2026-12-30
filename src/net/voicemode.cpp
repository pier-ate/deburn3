// Voice output routing for the network comms object (0x0057392C).
// Only the headers with vectors: behind voicepeers.cpp's the game has one more set of them (0x40A3D0) and no number of a header.
#include "core/consts/worldaxes.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/objectaxes.h"
#include "net/netvoice.h"

// `automatic` changes are not remembered as the player's choice (m_voiceModeWanted).
// FUNCTION: 0x00104670
void CNetComms::SetVoiceMode(int mode, bool automatic)
{
    if (m_voip != 0 && mode != m_voiceMode) {
        if (!automatic)
            m_voiceModeWanted = mode;

        if (mode == VOICE_OFF) {
            VoipSpeaker(m_voip, 0);
            VoipMicrophone(m_voip, 0);
            m_voiceMode = mode;
            return;
        }
        if (m_voiceMode == VOICE_OFF) {
            VoipSpeaker(m_voip, (unsigned int)-1);
            VoipMicrophone(m_voip, (unsigned int)-1);
        }
        if (mode == VOICE_HEADSET) {
            VoipControl(m_voip, VOIP_CTRL_SPKR, mode);
            m_voiceMode = mode;
            return;
        }
        if (mode == VOICE_SPEAKERS)
            VoipControl(m_voip, VOIP_CTRL_SPKR, mode);
        m_voiceMode = mode;
    }
}

// Player toggle: headset -> speakers -> off -> headset; the headset setting is skipped when no
// headset is plugged in. Returns the new mode.
// FUNCTION: 0x00104720
int CNetComms::CycleVoiceMode()
{
    int mode = m_voiceMode + 1;
    if (mode >= 3)
        mode = VOICE_HEADSET;
    if (mode == VOICE_HEADSET && !HasHeadset())
        mode = VOICE_SPEAKERS;
    SetVoiceMode(mode, false);
    return m_voiceMode;
}
