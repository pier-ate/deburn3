// Stand-ins for 0xC8F10 (FeTitleSetStyle): globals, the icon textures, the event-text lookup and the
// text sprite set-up (non-LTCG-free, leaf shapes).
#include "frontend/C_vt_003AB5D8.h"
#include <wchar.h>
struct CTextSprite;
#include "core/textbank.h"
#include "core/vec2.h"
#include "common/conv.h"

static void (*volatile g_c8f10Clob)();
static volatile int g_c8f10Sink[8];
float g_fe_5707B0, g_fe_5707EC, g_fe_570748, g_fe_570798, g_fe_5707A8, g_fe_5707BC, g_fe_5707FC;
signed char g_feTitleIconIdx[16];
CTextBank *g_textBank2;
struct CTexture *g_feArrowTexture;
CFeUVRect g_feIconUVs[2];
int g_feScreenPhase;
void *volatile g_c8f10Esc[] = { &g_fe_5707B0, &g_fe_5707EC, &g_fe_570748, &g_fe_570798, &g_fe_5707A8, &g_fe_5707BC,
                                &g_fe_5707FC, g_feTitleIconIdx, &g_textBank2, &g_feArrowTexture, g_feIconUVs,
                                &g_feScreenPhase };
// 0xC8710: no arguments, calls out; returns a text id.
int FeTitleEventTextId() { int a = g_c8f10Sink[1]; return a == g_c8f10Sink[0] ? 10 : g_c8f10Sink[5]; }   // a leaf: no XMM clobber
// 0xF8590: spr=ESI, pos=EBX, pivot=EDI, h/text/maxWidth on the stack, ret 0xC.
void __stdcall SetupTextSprite(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                               const wchar_t *text, float maxWidth)
{
    g_c8f10Sink[1] = (int)spr;
    g_c8f10Clob();
    g_c8f10Sink[2] = (int)pos + (int)pivot + (int)text;
    g_c8f10Sink[3] = (int)(h + maxWidth);
}
// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_c8f10Sink[4] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
