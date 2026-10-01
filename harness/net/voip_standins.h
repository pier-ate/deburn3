// Stand-ins for the EA SDK voice entry points (cdecl, pinned). Include in exactly one harness
// source per case. Each body makes an indirect call so that LTCG assumes every volatile register
// (EAX/ECX/EDX) is clobbered, as with the real SDK code; otherwise callers keep values in EDX
// across the call.
#include "common/pin.h"
#include "net/dirtysock_min.h"

static int g_voipSink;
static int VoipSinkFn(int x) { return g_voipSink += x; }
static int (*volatile g_voipClobber)(int) = VoipSinkFn;

extern "C" {
unsigned int SocketInTextGetAddr(const char *p) { return g_voipClobber(p[0]); }
VoipRefT *VoipStartup(int n) { return (VoipRefT *)g_voipClobber(n); }
int  VoipConnect(VoipRefT *v, int id, int f, unsigned int a, int lp, int rp) { return g_voipClobber(id + f + a + lp + rp + (int)v); }
void VoipDisconnect(VoipRefT *v, int id) { g_voipClobber((int)v + id); }
int  VoipRemote(VoipRefT *v, int id) { return g_voipClobber((int)v + id); }
int  VoipLocal(VoipRefT *v) { return g_voipClobber((int)v); }
void VoipMicrophone(VoipRefT *v, unsigned int m) { g_voipClobber((int)v - m); }
void VoipSpeaker(VoipRefT *v, unsigned int m) { g_voipClobber((int)v ^ m); }
int  VoipControl(VoipRefT *v, int c, int x) { return g_voipClobber((int)v + c * x); }
}

PIN_FUNC(SocketInTextGetAddr);
PIN_FUNC(VoipStartup);
PIN_FUNC(VoipConnect);
PIN_FUNC(VoipDisconnect);
PIN_FUNC(VoipRemote);
PIN_FUNC(VoipLocal);
PIN_FUNC(VoipMicrophone);
PIN_FUNC(VoipSpeaker);
PIN_FUNC(VoipControl);
