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
// esc416: the real body (with FindTrackIndex = the e1ca0 leaf stand-in and g_trackInfo storage) changed no score
// although the game keeps XMM6 across it in 0xDB4E0 (xmmclobber --gp MORE!): the opaque stand-in stays.
void GetTrackInfo(CTrackInfo *out, CgsID id)
{
    g_daSink[0] = (int)id;
    g_daClob();
    out->data[0] = g_daSink[1];
    out->data[1] = g_daSink[2];
}

// 0x1C58A0: this=ESI, size=ECX, scale=EDI, pivot=EBX; out/anchor/colour on the stack, ret 0xC.
// The real body (render2d_006, 16): the sink body built as regs[ecx eax] + 5 stack args (esc209 standinaudit).
void DrawFeCameraSprite(CFeSpriteDef *spr, void *ctx) { g_daSink[7] = (int)spr + (int)ctx; }
void __stdcall FeCameraSetupScaled(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                                   const CVec2 *size, const CVec2 *scale, const CFeCamera *camera)
{
    CONV_STACK_ASM(out);                // esc237: CONV_STACK(&out) made every store a possible alias of out
    CONV_STACK(anchor);
    CONV_STACK(colour);
    const SFeViewport *vp = camera->m_fixed ? 0 : &camera->m_views[camera->m_cur];
    out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width, (float)vp->height);
    *(const CFeCamera **)&out->m_30 = camera;
    *((unsigned char *)out + 0x34) = 1;
    CVec2 ratio(scale->x / size->x, scale->y / size->y);
    *(CVec2 *)&out->m_28 = ratio;
    CVec2 scaled = *pivot * *size;
    out->pos = *anchor - scaled;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawFeCameraSprite;
}
