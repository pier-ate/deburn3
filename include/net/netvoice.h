// Voice chat part of the network comms object. That object is a 0x8300-byte member of the
// network session (session 0x00572980 + 0xFAC = 0x0057392C; the session constructor 0xFC420
// passes session+0xFAC to 0xFFF00) and its voice fields sit at +0x820C..+0x82FC. The voice back
// end is the EA SDK's Voip module (net/dirtysock_min.h).
#ifndef NET_NETVOICE_H
#define NET_NETVOICE_H

#include "core/inobject.h"
#include "core/defs.h"
#include "net/dirtysock_min.h"

enum
{
    VOICE_MAX_PEERS = 8,
};

// Output routing, cycled by the player (CycleVoiceMode).
enum EVoiceMode
{
    VOICE_HEADSET  = 0,         // 'spkr' 0
    VOICE_SPEAKERS = 1,         // 'spkr' 1
    VOICE_OFF      = 2,         // microphone and speaker masks cleared
};

// How this player talks, as CNetComms::GetVoiceIcon answers it.
enum
{
    VOICEICON_NONE     = 0,     // no headset, or no voice chat
    VOICEICON_HEADSET  = 2,
    VOICEICON_OFF      = 4,
    VOICEICON_SPEAKERS = 5
};

// The voice state that the consoles send each other for the lobby's table (CNetMsgVoiceState).
enum
{
    VOICESTATE_NONE     = 0,
    VOICESTATE_HEADSET  = 1,
    VOICESTATE_SPEAKERS = 2,
    VOICESTATE_OFF      = 4
};

// One remote talker, 0x1C bytes.
struct SVoicePeer
{
    int  connId;                // +0x00 VoipConnect id
    char addr[16];              // +0x04 "a.b.c.d"
    int  playerId;              // +0x14 -1 = free
    bool active;                // +0x18
};

// The voice chat of the session.
class CNetComms
{
public:
    char       pad[0x820c];
    VoipRefT  *m_voip;                          // +0x820C
    int        m_numVoicePeers;                 // +0x8210
    SVoicePeer m_voicePeers[VOICE_MAX_PEERS];   // +0x8214
    int        m_voiceMode;                     // +0x82F4 EVoiceMode
    int        m_voiceModeWanted;               // +0x82F8

    bool VoiceInit();                                   // 0x00104440, net/voiceinit.cpp
    // 0x001044C0; CycleVoiceMode (0x104720) expands it.
    bool HasHeadset()
    {
        if (m_voip == 0)
            return false;
        return (VoipLocal(m_voip) & VOIP_LOCAL_HEADSETOK) != 0;
    }


    int  GetVoiceIcon();
    bool RemoveVoicePeer(int playerId);
    bool ConnectVoicePeer(int playerId, const char *addr);
    void SetVoiceMode(int mode, bool automatic);        // net/voicemode
    int  CycleVoiceMode();

    // 0x00104790 (this=EDI, callback and user on the stack, ret 8):
    // calls `cb(playerId, talking, user)` for each connected talker until it returns false.
    typedef bool (*TalkerCb)(int playerId, char talking, void *user);
    void ForEachTalker(TalkerCb cb, void *user);

    // 0x00104770 (this=EAX, port=ECX): VoipControl 'port'.
    void SetVoicePort(int port);
};

#ifndef OWN_g_netComms
#define g_netComms IN_OBJECT(g_netSession, 0xfac, CNetComms *)  // 0x0057392C (= session + 0xFAC)
#else
extern CNetComms g_netComms;  // 0x0057392C
#endif

#endif
