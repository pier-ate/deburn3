// Stand-ins and globals for InitBlurEffects (0x2EF90, src/render/radialblur.cpp).
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "track/texdict.h"

static void (*volatile g_initFp)();
static volatile int g_initSink;
static const void *volatile g_initSinkP;

struct CFont;
struct SFontSlot { CFont *font; CTexDict *dict; int flags; };
SFontSlot g_fontSlots[3];
const char *g_globalFontName = "GlobalFont";
const char *g_headFontName = "HeadFont";
DWORD g_debugVertexShader;
extern const DWORD g_blurVSDecl[4] = { 1, 2, 3, 4 };
DWORD g_blurVSProgram[4];
bool g_blurEffectsOn;
struct SBlurTune { float f[8]; char pad20[5]; unsigned char b25; };
SBlurTune g_blurTune;
int g_modelBlurResetState[6];
// esc336: g_blurEffectsOn and g_blurTune escaped again (esc305 had removed them as DIRECT-RW): un-escaped,
// 0x2EF90 InitGraphicsManager went 56 -> 142 (the tune stores stand for reads in other TUs the harness lacks).
void *volatile g_pinInit[] = { &g_debugVertexShader,
                               g_blurVSProgram, (void *)&D3DDevice_CreateVertexShader, &g_blurEffectsOn, &g_blurTune, g_modelBlurResetState };

// esc676: Init2DState = the real render2d_006.cpp body (r2d6 case file).

// The font table is read-only in the game, so it is not escaped; a dynamic initialiser stops LTCG folding it.
static void *volatile g_fontSrc;
static struct FontSlotsInit
{
    FontSlotsInit()
    {
        g_fontSlots[0].font = (CFont *)g_fontSrc;
        g_fontSlots[0].dict = (CTexDict *)g_fontSrc;
        g_fontSlots[1].font = (CFont *)g_fontSrc;
        g_fontSlots[1].dict = (CTexDict *)g_fontSrc;
        g_fontSlots[2].font = (CFont *)g_fontSrc;
        g_fontSlots[2].dict = (CTexDict *)g_fontSrc;
    }
} g_fontSlotsInit;

// 0x1C1480 FontEqualiseDigits: the real function (render2d_005).
#include "../../src/cg1/render2d/render2d_005.cpp"
