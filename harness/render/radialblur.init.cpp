// Stand-ins and globals for InitBlurEffects (0x2EF90, src/render/radialblur.cpp).
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "track/texdict.h"

static void (*volatile g_initFp)();
static volatile int g_initSink;
static const void *volatile g_initSinkP;

struct CFont;
extern CFont *g_globalFont, *g_smallFont, *g_headFont;                  // q31x: radialblur.cpp has them
extern CTexDict *g_globalFontDict, *g_smallFontDict, *g_headFontDict;
DWORD g_blurVSProgram[4];
extern const char *g_globalFontName;
extern const char *g_headFontName;
extern DWORD g_debugVertexShader;
extern const DWORD g_blurVSDecl[];
extern DWORD g_blurVSProgram[4];
bool g_blurEffectsOn;                   // 0x004A1D28 (render/water.cpp)
struct SBlurTune { float f[8]; char pad20[5]; unsigned char b25; };
extern SBlurTune g_blurTune;
extern char g_blurSlotTable[];          // 0x004D6C90 (b7x: g_modelBlurResetState is its start)
// esc336: g_blurEffectsOn and g_blurTune escaped again (esc305 had removed them as DIRECT-RW): un-escaped,
// 0x2EF90 InitGraphicsManager went 56 -> 142 (the tune stores stand for reads in other TUs the harness lacks).
void *volatile g_pinInit[] = { &g_debugVertexShader,
                               g_blurVSProgram, (void *)&D3DDevice_CreateVertexShader, &g_blurEffectsOn, &g_blurTune, g_blurSlotTable };

// esc676: Init2DState = the real render2d_006.cpp body (r2d6 case file).

// The font table is read-only in the game, so it is not escaped; a dynamic initialiser stops LTCG folding it.
static void *volatile g_fontSrc;
static struct FontSlotsInit
{
    FontSlotsInit()
    {
        g_globalFont = (CFont *)g_fontSrc;
        g_globalFontDict = (CTexDict *)g_fontSrc;
        g_smallFont = (CFont *)g_fontSrc;
        g_smallFontDict = (CTexDict *)g_fontSrc;
        g_headFont = (CFont *)g_fontSrc;
        g_headFontDict = (CTexDict *)g_fontSrc;
        g_blurVSProgram[0] = (DWORD)g_fontSrc;
    }
} g_fontSlotsInit;

// 0x1C1480 FontEqualiseDigits: the real function (render2d_005).
#include "../../src/cg1/render2d/render2d_005.cpp"
