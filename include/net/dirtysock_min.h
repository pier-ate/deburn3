// What the game's own code calls of EA's online library (DirtySock, 0x210710-0x2276E9, src/eaonline/) and of its voice module
// (0x241FE0-0x243215), which wraps the Xbox voice library XHV.
//
// Every entry point has the plain cdecl calling convention.
//
// Names follow DirtySock's public API where the evidence supports them: VoipControl's selectors ('port', 'spkr', 'time')
// and the (ref, ..) arguments; -1 = a new id in VoipConnect. VoipMicrophone and VoipSpeaker may be the other way round.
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
