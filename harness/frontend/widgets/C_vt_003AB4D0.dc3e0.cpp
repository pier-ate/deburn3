// Stand-ins for src/frontend/widgets/C_vt_003AB4D0.cpp 0xDC3E0 (Func_DC3E0, p532_fe): CTexDict::Find (this=ESI,
// name on the stack, ret 4), CFeSprite::SetText (this and 7 more on the stack, ret 0x20, text=EAX, pivot=ECX),
// the out-of-line Min (0x114E0, cdecl) and the globals only this function reads.
#include "frontend/C_vt_003AB4D0.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fesprite.h"
#include "track/texdict.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"

static void (*volatile g_dcClob)();
static volatile int g_dcSink[8];

#include "net/fesprites.h"
CVec4 g_feTextColour, g_feTextColour2;  // 0x005578C0, 0x005578D0
// 0xFAE00 DrawFePanelEx: only its address is taken.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_dcSink[7] = (int)spr; }
CTexDict *g_feTextures;                 // 0x004D41D0
CVec4 g_fePanelColourA;                 // 0x005579A0
CVec4 g_fe557970;                       // 0x00557970
struct CTexture *g_feTexture464658;            // 0x00464658
struct CTexture *g_fe464660;            // 0x00464660
int g_fe55A078;                         // 0x0055A078
void *volatile g_dcEscape[] = { &g_feTextures, &g_fePanelColourA, &g_fe557970, &g_feTexture464658, &g_fe464660, &g_fe55A078 };

// 0x2DDF0 CTexDict::Find: this=ESI (used after the call), name on the stack.
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_dcSink[0] = (int)this;
    g_dcClob();
    g_dcSink[1] += (int)this;
    g_dcSink[2] = (int)name;
    return (CTexture *)g_dcSink[3];
}

// 0xF68E0 CFeSprite::SetText.
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(colour); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_dcSink[4] = (int)text;
    g_dcSink[5] = (int)pivot;
    g_dcClob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}

// 0x114E0 Min (cdecl, both on the stack).
extern "C" int __cdecl Min_114E0(int a, int b) { g_dcSink[6] = a; g_dcClob(); return b; }   // esc174: COMDAT asm original = full clobbers (R8)
PIN_FUNC(Min_114E0);
