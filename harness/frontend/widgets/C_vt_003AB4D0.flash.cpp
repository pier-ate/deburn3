// Stand-ins for src/frontend/widgets/C_vt_003AB4D0.cpp's FeDrawFlash 0xD77A0 (p493_fe): the 2D library
// callees it calls and the globals it reads. TransformPoints is the real (matching) body.
#include "../../../src/render/render_024.cpp"
#include "cg1/twod.h"
#include "cg1/wstring.h"
#include "hud/awardswidget.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_flFp)();
static const void *volatile g_flEsc;
static volatile int g_flSink[4];

CVec2 g_2dCorners[508];
C2DTexture *g_2dTexture;                // 0x4A1B78
unsigned int g_2dBatchCount;            // 0x4A1B9C
C2DTexture *g_2dBoundTexture;           // 0x75DB70
UTF16 g_minusSign = '-';                // 0x3F7B0C
HudDrawFn g_hudFontTextDraw;            // 0x3A7B88
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_2dBoundTexture, g_2dTexture, g_2dBatchCount
void *volatile g_flGlobals[] = { 0  };

// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_flEsc = palette;
    g_flFp();
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x1C6AF0 Set2DTextureOutOfLine: tex=ESI.
// esc676: Set2DTextureOutOfLine = the real render2d_006.cpp body (r2d6 case file).
// 0x1C7710 Draw2DTexturedStrip: pts=EAX, colour=ECX, three on the stack; 8-aligned frame.
// esc100: the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
int g_stripColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_flSink[1] = (int)dst;
    g_flSink[2] = value;
    g_flFp();
    g_flSink[3] = minDigits + separator;
    return (UTF16 *)g_flSink[1];
}
