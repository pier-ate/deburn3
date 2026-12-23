// p434_mix: stand-ins for 0xFD830 (NetPollLobbyPeer): the lobby list lookup, the player address setter,
// the voice peer connect and the globals it reads. i3n: the lookup and the connect are the real bodies
// (110 -> 59; the opaque ones took `this` in other registers).
#include "core/conv.h"
#include <string.h>
#include "net/netsession_min.h"
#include "net/netvoice.h"
#include "cg1/lobbyclient.h"

static void (*volatile q4_fp)();
static volatile int q4_s1, q4_s2;

float g_audioTime;                      // 0x004AE200
bool g_fe_57BD1C;                       // 0x0057BD1C

// 0x1BD970: this=EDI, id=EBX (the real body, src/cg1/online/online_006.cpp).
void *CLobbyClient::FindListEntry(int id)
{
    LobbyListUpdate(m_3f0);
    for (int i = 0; i < LobbyListCount(m_3f0); i++) {
        int *entry = (int *)LobbyListGet(m_3f0, i);
        if (entry && *entry == id)
            return (char *)entry + 0x198;
    }
    return 0;
}

// 0x1045F0: this=EBX, playerId=EDX, addr=EDI (the real body, src/net/net_021.cpp).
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

// 0xFBE80: this=EDX, ip on the stack (ret 4).
struct CNetPlayerAddr
{
    char     pad[0x14];
    char     addrText[16];
    unsigned addr;
    void SetAddress(unsigned int ip);
};
static int __fastcall FSinkA(int a, int b) { q4_s1 = a + b; q4_fp(); return q4_s1; }
static int (__fastcall *volatile g_fsinkA)(int, int) = FSinkA;
void CNetPlayerAddr::SetAddress(unsigned int ip)
{
    CONV_STACK(ip);
    g_fsinkA(0, (int)this);
    q4_s2 = ip;
}
