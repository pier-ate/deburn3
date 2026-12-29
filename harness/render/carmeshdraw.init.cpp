// Stand-ins and globals for InitViewsAndFonts (0x2EF90, src/render/carmeshdraw.cpp).
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "track/texdict.h"

static void (*volatile g_initFp)();
static volatile int g_initSink;
static const void *volatile g_initSinkP;

#include "render/bitmapfonts.h"         // the fonts themselves: carmeshdraw.cpp (q36x)
DWORD g_debugVSProgram[4];
extern const char *g_globalFontName;
extern const char *g_headFontName;
extern DWORD g_debugVertexShader;
extern const DWORD g_debugVSDecl[];
extern DWORD g_debugVSProgram[4];
bool g_blurEffectsOn;                   // 0x004A1D28 (render/viewrender.cpp)
struct SReflectionConsts { float f[8]; char pad20[5]; unsigned char b25; };
extern SReflectionConsts g_reflectionTune;
extern char g_modelDrawState[];          // 0x004D6C90 (b7x: g_modelDrawResetState is its start)
// esc336: g_blurEffectsOn and g_reflectionTune escaped again (esc305 had removed them as DIRECT-RW): un-escaped,
// 0x2EF90 InitGraphicsManager went 56 -> 142 (the tune stores stand for reads in other TUs the harness lacks).
void *volatile g_pinInit[] = { &g_debugVertexShader,
                               g_debugVSProgram, (void *)&D3DDevice_CreateVertexShader, &g_blurEffectsOn, &g_reflectionTune, g_modelDrawState };

// esc676: Init2DState = the real batch2d.cpp body (r2d6 case file).

// The font table is read-only in the game, so it is not escaped; a dynamic initialiser stops LTCG folding it.
static void *volatile g_fontSrc;
static struct FontSlotsInit
{
    FontSlotsInit()
    {
        g_fontGlobal.font = (CFont *)g_fontSrc;
        g_fontGlobal.dict = (CTexDict *)g_fontSrc;
        g_fontSmall.font = (CFont *)g_fontSrc;
        g_fontSmall.dict = (CTexDict *)g_fontSrc;
        g_fontHead.font = (CFont *)g_fontSrc;
        g_fontHead.dict = (CTexDict *)g_fontSrc;
        g_debugVSProgram[0] = (DWORD)g_fontSrc;
    }
} g_fontSlotsInit;

// 0x1C1480 FontEqualiseDigits: the real function (render2d/sprites).
#include "../../src/cg1/render2d/sprites.cpp"
