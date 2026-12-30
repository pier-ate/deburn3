// Helpers of the Xbox Live network link (CXNetLink, include/cg1/xnetlink.h): the parity of a packet's first byte, the title key and the
// state before the link is up. The rest of the link is in netpeers.cpp, as the order of the texts shows (0x3B12F8-0x3B133F).
#include <stdio.h>
#include <string.h>
#include "cg1/xnetlink.h"
#include "core/conv.h"

#include "eaonline/onlinemessage.h"     // XlUserDefaultConfig 0x36EEE8, the library's sign-in messages

unsigned char g_titleKey[32];       // 0x0049C124
bool          g_titleKeySet = false; // 0x004A1EBC

// First byte of a network packet: two flag bits (NETMSG_PENDING and NETMSG_STALE of net/netmsg.h) and a 6-bit XOR parity.
struct SPacketHeader
{
    unsigned char flag1  : 1;
    unsigned char flag2  : 1;
    unsigned char parity : 6;
};

// FUNCTION: 0x001b5d90 ?CheckPacketParity@@YA_NPAEH@Z
// The first byte of a packet holds an XOR of the whole packet in its upper six bits; bits 0 and 1
// are flags. Recomputes it in place and restores the byte when it doesn't match.
bool CheckPacketParity(unsigned char *pkt, int len)
{
    unsigned char saved = pkt[0];
    unsigned char sum = 0;
    unsigned char flag1 = pkt[0] & 1;
    unsigned char flag2 = pkt[0] & 2;
    pkt[0] = 0;
    for (int i = 0; i < len; i++)
        sum ^= pkt[i];
    sum &= ~1;
    sum |= flag1;
    sum &= ~2;
    sum |= flag2;
    pkt[0] = sum;
    if (pkt[0] == saved)
        return true;
    pkt[0] = saved;
    return false;
}

// FUNCTION: 0x001b5de0
// Keeps the 32-byte title key. Nothing reads `text`, a list of its bytes; probably a debug build printed it.
void SetTitleKey(const char *key)
{
    char text[160];
    text[0] = 0;
    for (int i = 0; i < 32; i++) {
        char num[12];
        sprintf(num, "%d,", key[i]);
        strcat(text, num);
    }
    memcpy(g_titleKey, key, sizeof(g_titleKey));
    g_titleKeySet = true;
}

// FUNCTION: 0x001b5e70
void CXNetLink::Reset()
{
    // ONLY-MATCHING: both stores must be volatile to stay in front of the strncpy.
    *(MATCH_VOLATILE int *)&m_status = 0;
    *(MATCH_VOLATILE int *)&m_state = 0;
    m_users = NULL;
    m_recvBuf = NULL;
    m_recvBufSize = -1;
    m_recvSize = -1;
    m_errorKind = 0;
    m_connected = false;
    m_sendHook = NULL;
    strncpy(m_addrText, "0.0.0.0", sizeof(m_addrText));
    memset(m_2c, 0, sizeof(m_2c));
    m_keyRegistered = false;
    m_socket = INVALID_SOCKET;
}
