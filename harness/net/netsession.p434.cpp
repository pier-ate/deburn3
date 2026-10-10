// p434_mix: stand-ins for 0xFD830 (NetPollLobbyPeer): the lobby list lookup, the player address setter,
// the voice peer connect and the globals it reads.
#include "core/conv.h"
#include "net/netsession_min.h"
#include "net/netvoice.h"
#include "cg1/lobbyclient.h"

static void (*volatile q4_fp)();
static volatile int q4_s1, q4_s2, q4_s3;

float g_audioTime;                      // 0x004AE200
bool g_fe_57BD1C;                       // 0x0057BD1C

// 0x1BD970: this=EDI, id=EBX.
void *CLobbyClient::FindListEntry(int id)
{
    q4_fp();
    q4_s1 = (int)this;
    q4_s2 = id;
    q4_fp();
    q4_s1 += id;
    q4_s2 += (int)this;
    q4_s3 = id;
    return (void *)q4_s1;
}

// 0x1045F0: this=EBX, playerId=EDX, addr=EDI.
bool CNetComms::ConnectVoicePeer(int playerId, const char *addr)
{
    q4_s3 = playerId;
    q4_fp();
    q4_s1 = (int)this;
    q4_s2 = (int)addr;
    q4_fp();
    q4_s1 += (int)this;
    q4_s2 += (int)addr;
    return true;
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
