// Stand-ins for 0xDAED0 (p488_fe): GetTrackMapMarks (0x1586F0, out=ESI, id on the stack, caller-pop),
// CFeCamera::SetupScaled (0x1C58A0, this=ESI, size=ECX, scale=EDI, pivot=EBX, three stack args, ret 0xC),
// the per-track value table (const data in the game), g_feCamera, g_audioTime, g_movieState.
#include "core/inobject.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"             // CFeSpriteDef, DrawMovieSprite (SetupScaled's real body)
#include "camera/tracktables.h"
#include "assets/events.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_daClob)();
static volatile int g_daSink[8];

extern "C" float g_trackValuesStorage[NUM_TRACKS];
float g_trackValuesStorage[NUM_TRACKS] = { 1.0f, 2.0f };
#pragma comment(linker, "/alternatename:?g_startFlagAngle@@3QBMB=_g_trackValuesStorage")

#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#define g_movieState IN_OBJECT(g_game, 0x2d0a4, int *)  // 0x004D4244
// esc312: re-escaped g_movieState (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_drvEscapeDAED0b[] = { &g_frontEnd.m_movie, &g_audioTime, g_trackValuesStorage, &g_movieState };

// 0x1586F0: out=ESI (used twice after the call), id on the stack, caller-pop.
// i6w: the real body (tracktables.cpp). 0xDB4E0 keeps its zero in XMM6 across it (480 -> 443); esc416 had found no
// effect on the draft of that time.
extern "C" int g_trackInfoStorage[NUM_TRACKS][10];
int g_trackInfoStorage[NUM_TRACKS][10] = { { 1, 2 } };
#pragma comment(linker, "/alternatename:?g_trackInfo@@3QBUCTrackMapMarks@@B=_g_trackInfoStorage")
void *volatile g_daEscTrackInfo[] = { g_trackInfoStorage };
// c1x: now by including tracktables.cpp itself (satnav.camera002.cpp).

// 0x1C58A0: this=ESI, size=ECX, scale=EDI, pivot=EBX; out/anchor/colour on the stack, ret 0xC.
// The real body (render2d/batch2d, 16): the sink body built as regs[ecx eax] + 5 stack args (esc209 standinaudit).
// esc676: DrawMovieSprite = the real batch2d.cpp body (r2d6 case file).
// esc676: SetupMovieSpriteWithBorder = the real batch2d.cpp body (r2d6 case file).
