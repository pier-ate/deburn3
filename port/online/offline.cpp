// PC port: what is left of the offline online layers (docs/research/pc-port.md "Workstreams" 6). Since on1
// (2026-11-29) the port builds the decompiled EA online SDK (src/eaonline/) and the XNet / XOnline layer under it is
// port/online/xonline.cpp, so only the Xbox voice wrapper stays a stub here, plus the game-side names of EA SDK
// functions whose src/eaonline/ name differs (the game's headers and the SDK's own decompilation named some of
// the same addresses differently): those forward to the real body.

#include "eaonline/lobbyapi.h"
#include "eaonline/lobbysession.h"
#include "eaonline/xluserxbox.h"

// The voice wrapper's configuration (three words the game passes at start-up: a codec word, 0x12, 0x1A); the
// voice library itself is not ported.
extern int s_xvoiceCfgA;   // PORT 0x0041D298
extern int s_xvoiceCfgB;   // PORT 0x0041D28C
extern int s_xvoiceCfgC;   // PORT 0x0041D290

extern "C" {
// PORT 0x002423E0 VoipSetEffects
void VoipSetEffects(int a, int b, int c)
{
    s_xvoiceCfgA = a;
    s_xvoiceCfgB = b;
    s_xvoiceCfgC = c;
}

// ---- the DirtySock voice library (0x241FE0-0x243215, include/net/dirtysock_min.h): not ported (on3) ----
// CNetComms::VoiceInit 0x104440 starts it when an online session starts, and the lobby and race screens poll it.
// The stub is a voice object with no headset (VoipLocal: VOIP_LOCAL_NOHEADSET, so GetVoiceIcon shows none) whose
// connections carry nothing; the game's voice port 6000 is never opened.
struct VoipRefT { int connections; };
static VoipRefT s_voip;
// PORT 0x00242400 VoipStartup
VoipRefT *VoipStartup(int) { s_voip.connections = 0; return &s_voip; }
// PORT 0x00242640 VoipConnect: a connection id (the game keeps it for VoipDisconnect)
int VoipConnect(VoipRefT *v, int iConnID, int, unsigned int, int, int)
{
    return iConnID >= 0 ? iConnID : (v ? v->connections++ & 31 : 0);
}
// PORT 0x002426E0 VoipDisconnect, 0x00242710 VoipRemote (no remote talker), 0x00242740 VoipLocal (no headset)
void VoipDisconnect(VoipRefT *, int) {}
int VoipRemote(VoipRefT *, int) { return 0; }
int VoipLocal(VoipRefT *) { return 0x10; }
// PORT 0x00242750 VoipMicrophone, 0x00242760 VoipSpeaker, 0x00242770 VoipControl
void VoipMicrophone(VoipRefT *, unsigned int) {}
void VoipSpeaker(VoipRefT *, unsigned int) {}
int VoipControl(VoipRefT *, int, int) { return 0; }

// LobbyRequestGetId (0x1B35F0, the ICF-folded getter of request+0x18)
int LobbyRequestGetId(void *request) { return request ? *(int *)((char *)request + 0x18) : 0; }

// ---- game-side names of EA SDK functions (include/cg1/*.h) -> the src/eaonline/ bodies ----
// PORT 0x00216460 LobbyApiGetInfo = LobbyApiGetRecord
void *LobbyApiGetInfo(LobbyApiT *api, int tag) { return LobbyApiGetRecord(api, tag); }
// PORT 0x0021B0A0 LobbyApiDestroySession = LobbySessionDestroy
void LobbyApiDestroySession(LobbySessionT *session) { LobbySessionDestroy(session); }
// PORT 0x00210D80 XlUserGetLanguage = XlUserGetName (the state text of the friend whose invitation was accepted; 1 when there is one)
int XlUserGetLanguage(char *buf, int size) { return XlUserGetName(buf, (unsigned)size); }
}

// PORT 0x00210CC0 SessionHelper_210CC0 = XlUserLaunch (the exit prompt's default arm: on the Xbox it leaves for the
// dashboard; the port has none, so it does nothing)
void SessionHelper_210CC0(int, int) {}
