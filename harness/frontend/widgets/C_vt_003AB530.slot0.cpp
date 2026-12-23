// Callee stand-ins of CB3GlobeComponent::Slot0 (0xC6720): the real CSprite::SetAngles / SetScale (0xF3170, 0xF31B0),
// the out-of-line CVec4 copies (operator= 0x116A0), CFeSprite::SetImage (0x1C19A0, the real body),
// SetupStyledTextB (0x1C4EE0), FloorF (0x1AF40) and the globe sound cue (0x141520).
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fe3d.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/maths.h"

#pragma inline_depth(0)
#include "../../../src/core/vec4.cpp"
#pragma inline_depth()

static void (*volatile g_s0Fp)();
static volatile int g_s0Sink[8];

CSfxPlayer g_sfx;                       // 0x411560
// 0x141520: this=EAX, a leaf that cues a sound.
__declspec(noinline) void CSfxPlayer::PlayGlobeHigh()
{
    g_s0Sink[0] = (int)this;
    g_s0Fp();
}

void CSprite::SetAngles(float pitch, float yaw)
{
    float p = pitch * (1.0f / 180.0f);
    float y = yaw * (1.0f / 360.0f);
    angle0 = (unsigned short)(p * 65535.0f);
    angle1 = (unsigned short)(y * 65535.0f);
}

void CSprite::SetScale(float x, float y)
{
    scale0 = (unsigned short)(x * 65535.0f);
    scale1 = (unsigned short)(y * 65535.0f);
}

// i2w: a COMDAT, as the game's out-of-line copy of the header inline: the caller keeps no XMM register across it.
extern inline float FloorF(float x)
{
    return Floor(x);
}
float FloorUser(float x) { return FloorF(x); }

void Draw2DSprite(CFeSprite *spr, void *ctx) { g_s0Sink[1] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

void CFeSpriteDef::SetupStyledTextB(float u0, float u1, float height, int style, const unsigned short *text,
                                    const CVec2 *scale, const CVec2 *anchor, const CVec2 *pivot,
                                    const CVec4 *colour, CFont *font)
{
    // esc352: render2d_005's body (0x1C4EE0) over the c5b20 file's game-body SetupFontText, for the game's
    // convention (style=EAX, text=EDX, scale=EDI, height XMM2; the opaque stand-in built regs[ecx edx] xmm0
    // ret 0x18): 0xC6720 2253 -> 2213.
    CONV_STACK_THIS();   // w46b: this on the stack as in the game (ret 0x14; ours took it in ECX, ret 0x10)
    SetupFontText(height, font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale->x / size.x, scale->y / size.y);
    textScale = *(CFeTextScale *)&ts;
}
