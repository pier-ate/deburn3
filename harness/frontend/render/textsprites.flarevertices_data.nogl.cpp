// esc335: globals the render/flarevertices harness left to /FORCE:UNRESOLVED (one shared address: foldaudit FOLD/DATA unres
// row of 0xF8B90). Address-only: non-LTCG, stand-in layouts with the real class-keys (the mangled names).
struct CFont;
class CGtTexture;
struct CVec2 { float x, y; };
struct CVec4 { float x, y, z, w; };
extern CGtTexture *g_2dTexture;
extern unsigned int g_2dBatchCount;
extern CGtTexture *g_2dBoundTexture;
struct S2dScratch { CVec2 corners[508]; CVec2 uvs[508]; };
extern S2dScratch g_2dScratch;

struct D3DPalette;
static volatile int g_r5pal[2];
