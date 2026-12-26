// esc333: callees/data of 0xD5180 that were undefined under /FORCE:UNRESOLVED and so shared one address
// (tools/foldaudit.py FOLD/CALL/unres: 0x141010 CSfxPlayer::Play + 0x1C19A0 CFeSprite::SetImage; FOLD/DATA/unres:
// 0x464418 g_feIconTextures + 0x5712F4 g_fe_5712F4).
#include "frontend/widgetmgr.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "audio/sfxplayer.h"
#include "frontend/feicons.h"
#include "common/pin.h"
#include "common/conv.h"

// 0x141010: channel=EAX, `this` unused, six stack dwords, ret 0x18 (harness/audio/sfxplayer.standins.h shape).
static void (*volatile g_d5Clobber)();
static volatile int g_d5Channel;
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_d5Channel = channel;
    g_d5Clobber();
    g_d5Channel = (int)id + (int)volume + (int)pitch + loop + (int)fade;
}

extern float g_fe_5712F4;
// h3s: undefined, these two shared address 0x10000000 as well
extern float g_fe_571364;
#include "frontend/C_vt_003AB5D8.h"
CFeUVRect g_feIconUVs[1];               // 0x005576B0 (q3x)

// 0x1C1930 Draw2DSprite (address only) and 0x1C19A0 CFeSprite::SetImage (the real body).
static volatile int g_d5Sink;
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_d5Sink = (int)spr; }
#define FE_SETIMAGE_COLOUR_FREE     // h3s: 0xD5180's colour locals do not escape into SetImage
#include "frontend/widgets/fe_setimage.h"
