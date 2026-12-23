// Stand-ins for 0xDAED0 (p488_fe): GetTrackInfo (0x1586F0, out=ESI, id on the stack, caller-pop),
// CFeCamera::SetupScaled (0x1C58A0, this=ESI, size=ECX, scale=EDI, pivot=EBX, three stack args, ret 0xC),
// the per-track value table (const data in the game), g_feCamera, g_audioTime, g_fe_4D4244.
#include "frontend/fecommon.h"
#include "frontend/feicons.h"             // CFeSpriteDef, DrawFeCameraSprite (SetupScaled's real body)
#include "camera/tracktables.h"
#include "assets/events.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_daClob)();
static volatile int g_daSink[8];

extern "C" float g_trackValuesStorage[NUM_TRACKS];
float g_trackValuesStorage[NUM_TRACKS] = { 1.0f, 2.0f };
#pragma comment(linker, "/alternatename:?g_trackValues@@3QBMB=_g_trackValuesStorage")

CFeCamera g_feCamera;
float g_audioTime;
int g_fe_4D4244;
// esc312: re-escaped g_fe_4D4244 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_drvEscapeDAED0b[] = { &g_feCamera, &g_audioTime, g_trackValuesStorage, &g_fe_4D4244 };

// 0x1586F0: out=ESI (used twice after the call), id on the stack, caller-pop.
// i6w: the real body (camera_002.cpp). 0xDB4E0 keeps its zero in XMM6 across it (480 -> 443); esc416 had found no
// effect on the draft of that time.
extern "C" int g_trackInfoStorage[NUM_TRACKS][10];
int g_trackInfoStorage[NUM_TRACKS][10] = { { 1, 2 } };
#pragma comment(linker, "/alternatename:?g_trackInfo@@3QBUCTrackInfo@@B=_g_trackInfoStorage")
void *volatile g_daEscTrackInfo[] = { g_trackInfoStorage };
void GetTrackInfo(CgsID id, CTrackInfo *out)
{
    int i = FindTrackIndex(id);
    out->data[0] = g_trackInfo[i].data[0];
    out->data[1] = g_trackInfo[i].data[1];
    out->data[2] = g_trackInfo[i].data[2];
    out->data[3] = g_trackInfo[i].data[3];
    out->data[4] = g_trackInfo[i].data[4];
    out->data[5] = g_trackInfo[i].data[5];
    out->data[6] = g_trackInfo[i].data[6];
    out->data[7] = g_trackInfo[i].data[7];
    out->data[8] = g_trackInfo[i].data[8];
    out->data[9] = g_trackInfo[i].data[9];
}

// 0x1C58A0: this=ESI, size=ECX, scale=EDI, pivot=EBX; out/anchor/colour on the stack, ret 0xC.
// The real body (render2d_006, 16): the sink body built as regs[ecx eax] + 5 stack args (esc209 standinaudit).
// esc676: DrawFeCameraSprite = the real render2d_006.cpp body (r2d6 case file).
// esc676: FeCameraSetupScaled = the real render2d_006.cpp body (r2d6 case file).
