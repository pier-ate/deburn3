// esc335: globals the render_005 harness left to /FORCE:UNRESOLVED (one shared address: foldaudit FOLD/DATA unres
// row of 0xF8B90). Address-only: non-LTCG, stand-in layouts with the real class-keys (the mangled names).
struct CFont;
struct CTexture;
struct CVec2 { float x, y; };
struct CVec4 { float x, y, z, w; };
CFont   *g_fontTitle;                   // 0x004D6184
float    g_textShadowScale = 1.0f;             // 0x00572528
float    g_textGlowShiftX = 1.0f;              // 0x0057254C
float    g_textGlowShiftY = 1.0f;              // 0x00572530
CTexture *g_2dTexture;                  // 0x004A1B78
unsigned int g_2dBatchCount;            // 0x004A1B9C
CTexture *g_2dBoundTexture;             // 0x0075DB70
struct S2dScratch { CVec2 corners[508]; CVec2 uvs[508]; };
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
// h9p: initialised with the game's values, so that it lands in .data away from the strips. In .bss
// g_titleGradient[4] sat at g_2dCorners - 0x20, the address of `g_2dCorners[count - 4]`, and one address of ours
// stood for two of the game's (0x409100 and 0x49FAB0).
CVec4    g_titleGradient[6] = {         // 0x004090C0
    { 0.85f, 0.14f, 0.12f, 1.0f }, { 0.5f, 0.02f, 0.06f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f },    { 0.8f, 0.21f, 0.25f, 1.0f },
    { 0.15f, 0.86f, 0.88f, 1.0f }, { 0.3f, 0.19f, 0.19f, 1.0f },
};

struct D3DPalette;
static volatile int g_r5pal[2];
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_r5pal[0] = (int)stage;
    g_r5pal[1] = (int)palette;
}
