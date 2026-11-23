// PC port: RenderWare driver/xbox/xb2drend.c -- the Im2D vertex shaders, created when the device starts.
// Their declarations and microcode are .rdata / .data of the XBE (read at run time; nothing copied into the port).
#include "xbdriver.h"

#include <port/xbedata.h>
#include <xtl.h>

static DWORD s_im2DShaders[3];   // RW 0x0041ADC8 / 0x0041ADCC / 0x0041ADD0

static const DWORD *XbeDwords(unsigned va) { return (const DWORD *)PortXbeAddress(va); }

// RW 0x001E5C20 _rwXbIm2DOpen
RwBool _rwXbIm2DOpen()
{
    static const unsigned decl[3] = {0x0036CF24, 0x0036CF38, 0x0036CF48};   // vertex declarations (.rdata)
    static const unsigned code[3] = {0x003C0BD8, 0x003C0C40, 0x003C0C98};   // microcode (.data)
    for (int i = 0; i < 3; i++)
        if (D3DDevice_CreateVertexShader(XbeDwords(decl[i]), XbeDwords(code[i]), &s_im2DShaders[i], 0) != 0)
            return 0;
    return 1;
}

// RW 0x001E5C80 _rwXbIm2DClose
void _rwXbIm2DClose()
{
    for (int i = 2; i >= 0; i--) {
        if (s_im2DShaders[i]) {
            D3DDevice_DeleteVertexShader(s_im2DShaders[i]);
            s_im2DShaders[i] = 0;
        }
    }
}
