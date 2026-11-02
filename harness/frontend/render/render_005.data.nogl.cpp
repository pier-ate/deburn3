// esc335: globals the render_005 harness left to /FORCE:UNRESOLVED (one shared address: foldaudit FOLD/DATA unres
// row of 0xF8B90). Address-only: non-LTCG, stand-in layouts with the real class-keys (the mangled names).
struct CFont;
struct CTexture;
struct CVec2 { float x, y; };
struct CVec4 { float x, y, z, w; };
CFont   *g_fontTitle;                   // 0x004D6184
float    g_textShadowScale;             // 0x00572528
float    g_textGlowShiftX;              // 0x0057254C
float    g_textGlowShiftY;              // 0x00572530
CVec4    g_titleGradient[6];            // 0x004090C0
CTexture *g_2dTexture;                  // 0x004A1B78
unsigned int g_2dBatchCount;            // 0x004A1B9C
CTexture *g_2dBoundTexture;             // 0x0075DB70
CVec2    g_2dCorners[508];              // 0x0049FAD0
CVec2    g_2dUVs[508];                  // 0x004A0AB0

struct D3DPalette;
static volatile int g_r5pal[2];
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_r5pal[0] = (int)stage;
    g_r5pal[1] = (int)palette;
}
