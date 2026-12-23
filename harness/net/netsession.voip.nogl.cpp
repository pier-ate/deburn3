// esc330: DirtySock voice API stand-ins (non-LTCG library code at 0x242740-0x2427B5, so compiled without /GL).
// 0xFC710 calls four of them; with no definition /FORCE:UNRESOLVED sent all four to one address
// (tools/foldaudit.py FOLD/CALL/unres). Bodies follow the game's shapes, so each is distinct.
#include "net/dirtysock_min.h"

static volatile int g_voipSink;

// i4s: 0xFC710's three floats were undefined and shared one address under /FORCE:UNRESOLVED (the score's last 4 points)
float g_net478928;      // 0x00478928
float g_net468924;      // 0x00468924
float g_timeStep;       // 0x004AE1FC

extern "C" {
int VoipLocal(VoipRefT *pVoip) { return ((int *)pVoip)[0x60 / 4]; }                     // 0x00242740
void VoipMicrophone(VoipRefT *pVoip, unsigned int uConnMask) { g_voipSink = (int)pVoip + 4 + uConnMask; } // 0x00242750
void VoipSpeaker(VoipRefT *pVoip, unsigned int uConnMask) { g_voipSink = (int)pVoip + 8 - uConnMask; }    // 0x00242760
int VoipControl(VoipRefT *pVoip, int iControl, int iValue)                                // 0x00242770
{
    if (iControl == VOIP_CTRL_TIME)
        ((int *)pVoip)[0x34 / 4] = iValue;
    else
        g_voipSink = iControl + iValue;
    return 0;
}
}
