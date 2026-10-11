// Stand-ins for 0xDAED0 (p488_fe): GetTrackInfo (0x1586F0, out=ESI, id on the stack, caller-pop),
// CFeCamera::SetupScaled (0x1C58A0, this=ESI, size=ECX, scale=EDI, pivot=EBX, three stack args, ret 0xC),
// the per-track value table (const data in the game), g_feCamera, g_audioTime, g_fe_4D4244.
#include "frontend/fecommon.h"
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
void *volatile g_drvEscapeDAED0b[] = { &g_feCamera, &g_audioTime, &g_fe_4D4244, g_trackValuesStorage };

// 0x1586F0: out=ESI (used twice after the call), id on the stack, caller-pop.
void GetTrackInfo(CTrackInfo *out, CgsID id)
{
    g_daSink[0] = (int)id;
    g_daClob();
    out->data[0] = g_daSink[1];
    out->data[1] = g_daSink[2];
}

// 0x1C58A0: this=ESI, size=ECX, scale=EDI, pivot=EBX; out/anchor/colour on the stack, ret 0xC.
void CFeCamera::SetupScaled(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *size,
                            const CVec2 *scale, const CVec2 *pivot)
{
    CONV_STACK(out);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_daSink[2] = (int)size;
    g_daClob();
    g_daSink[3] = (int)scale;
    g_daSink[4] = (int)pivot;
    g_daClob();
    g_daSink[5] = (int)this + (int)scale;
    g_daSink[6] = (int)pivot + (int)this;
}
