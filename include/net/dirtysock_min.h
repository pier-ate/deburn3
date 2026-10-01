// Minimal declarations for the EA online SDK (DirtySock family) and its voice module, as called
// from Criterion's game code. Only what the decompiled game code needs; the SDK itself is not
// decompiled (docs/research/text-regions.md: 0x210710-0x2276E9 is the SDK, 0x241FE0-0x243215 the
// voice module that wraps XHV).
//
// Every entry point is called with standard cdecl conventions (arguments pushed, caller pops),
// even though both blocks are LTCG code. Harness stand-ins must therefore be pinned
// (harness/common/pin.h).
//
// Names follow DirtySock's public API where the evidence supports them; see
// docs/research/wave1-net.md for the evidence and the confidence of each name.
#ifndef NET_DIRTYSOCK_MIN_H
#define NET_DIRTYSOCK_MIN_H

#ifdef __cplusplus
extern "C" {
#endif

// Four-character selectors for VoipControl/VoipStatus, written the DirtySock way ('spkr').
#define VOIP_SEL(a, b, c, d) (((a) << 24) | ((b) << 16) | ((c) << 8) | (d))

// ---- DirtySock socket layer (0x210710-0x2276E9) --------------------------------------------

// 0x00214C90: parses "a.b.c.d" (via 0x214A30, SockaddrInSetAddrText) and returns the address in
// host order.
unsigned int SocketInTextGetAddr(const char *pAddrText);

// ---- Voice (0x241FE0-0x243215) -------------------------------------------------------------

typedef struct VoipRefT VoipRefT;

// VoipLocal() status bits used by the game.
enum
{
    VOIP_LOCAL_NOHEADSET = 0x10,    // tested clear before the "speaker" icon states
    VOIP_LOCAL_HEADSETOK = 0x40,    // a headset is plugged into the active pad
};

// VoipControl() selectors.
#define VOIP_CTRL_PORT  VOIP_SEL('p', 'o', 'r', 't')    // controller port of the local talker (-1 = none)
#define VOIP_CTRL_SPKR  VOIP_SEL('s', 'p', 'k', 'r')    // route remote voice to the TV speakers
#define VOIP_CTRL_TIME  VOIP_SEL('t', 'i', 'm', 'e')

VoipRefT *VoipStartup(int iMaxPeers);                                   // 0x00242400
int       VoipConnect(VoipRefT *pVoip, int iConnID, int iFlags,
                      unsigned int uAddr, int iLocalPort, int iRemotePort); // 0x00242640; iConnID -1 = allocate
void      VoipDisconnect(VoipRefT *pVoip, int iConnID);                 // 0x002426E0
int       VoipRemote(VoipRefT *pVoip, int iConnID);                     // 0x00242710
int       VoipLocal(VoipRefT *pVoip);                                   // 0x00242740: VOIP_LOCAL_* flags
void      VoipMicrophone(VoipRefT *pVoip, unsigned int uConnMask);      // 0x00242750
void      VoipSpeaker(VoipRefT *pVoip, unsigned int uConnMask);         // 0x00242760
int       VoipControl(VoipRefT *pVoip, int iControl, int iValue);       // 0x00242770

#ifdef __cplusplus
}
#endif

#endif
