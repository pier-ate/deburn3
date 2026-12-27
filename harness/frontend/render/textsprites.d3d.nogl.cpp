// esc335: D3DDevice_SetPalette (XDK, non-LTCG: __stdcall, ret 8) was left to /FORCE:UNRESOLVED.
struct D3DPalette;
static volatile int g_r4pal[2];
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_r4pal[0] = (int)stage;
    g_r4pal[1] = (int)palette;
}
