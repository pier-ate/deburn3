#include "common/align.h"
// Harness driver for src/app/app_002.cpp.
// Real d3d8ltcg.lib for D3DDevice_SetVertexShaderConstant4 (RULES 17/19).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "app/appstate.h"
#include "common/conv.h"
#include "common/pin.h"
#include "vehicle/debugdisplay.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"
#include "render/eatrax.h"
#include "cg1/unicode.h"
#include "assets/skeldebug.h"
#define HARNESS_REAL_LINE3D_DRAW
#include "vehicle/debugdraw_standins.h"
void __fastcall DrawDebugString(int unused, const char *text, float a, float b, float size, const float *pos);

extern bool g_reqShow;  extern bool g_reqPauseState;  extern bool g_reqPauseOn;  extern bool g_reqPauseOff;  extern bool g_reqPauseHold;  extern bool g_reqPause;
int  g_420C60, g_420C5C;
AppCallback g_appCallback;
CAppState g_app;                        // 0x004A4B90

static void (*volatile g_opaque)();
static volatile int g_sink;
CB3TrafficSystem g_trafficSystem;
CGraphicsManager g_graphicsManager;
char g_debugVerts4A4390[0x1000];
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, &g_trafficSystem, &g_graphicsManager, g_debugVerts4A4390 };
// Debug passes called by 0x13FB0 (stand-ins; conventions per the original).
void CDebugDisplay::DrawSkeletons() { CONV_STACK_THIS(); g_sink = (int)this; g_opaque(); }
void CDebugDisplay::DrawCollisionTris() { CONV_STACK_THIS(); g_sink = (int)this + 1; g_opaque(); }
void CDebugDisplay::DrawHulls() { CONV_STACK_THIS(); g_sink = (int)this + 2; g_opaque(); }
void DrawEntityBoxes() { g_sink = 3; g_opaque(); }
void DrawStreamDebug(CDebugDisplay *d) { g_sink = (int)d; g_opaque(); }
void DrawTrafficDebug2C640() { g_sink = 4; g_opaque(); }
void DrawNearTrafficBounds() { g_sink = 5; g_opaque(); }
void BeginDebugDraw() { g_opaque(); }
void BindShadowTexture(void *texture) { g_sink = (int)texture + 7; g_opaque(); }
void ResetAlphaBlend() { g_sink = 6; g_opaque(); }
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_sink = mode + b + a + size; g_opaque(); }
PIN_FUNC(RwXbDrawWithState);
CFont *g_font;
void __stdcall DrawFontString(CFont *font, const wchar_t *text, float a, float b, float size, const float *pos)
{
    ALIGN_NEED();
    g_sink = (int)font + (int)text + (int)a + (int)b + (int)size + (int)pos;
    g_opaque();
}
PIN_FUNC(DrawFontString);
static void __fastcall Utf8Sink(int a, const char *src) { g_sink = *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_d3dEscape[0] = dst;
    Utf8Sink(1, src);
    g_opaque();
    g_sink = size;
}
void ResetDebugDisplay(CDebugDisplay *d) { g_sink = (int)d; g_opaque(); }

struct CGlyph3D { unsigned char seg[6][4]; };
extern const CGlyph3D g_glyphPunct[100] = {};
extern const CGlyph3D g_glyphDigits[100] = {};
extern const CGlyph3D g_glyphLetters[100] = {};
CColourF g_textColour;
CMatrix g_textView;
// esc330: 0x141D0's identity rows; undefined, all four sat at the /FORCE:UNRESOLVED address (tools/foldaudit.py).
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
CVec4 g_vecOrigin;                                          // 0x004A1F70
const char *volatile g_textStr;
float g_textScale;
CVec4 g_textPos;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 4) {
        CText3D *t = (CText3D *)&g_textPos;     // 0x156EC2: this=EAX
        // h3s: as at the game's three sites (0x156EC2, 0x156F02, 0x157169) the matrix, text and colour are the caller's
        // locals. With globals here `view` went to ECX and Draw needed a CONV_STACK(view), whose escape cost the callers.
        CMatrix view = g_textView;
        CColourF colour = g_textColour;
        char text[10];
        text[0] = *g_textStr;
        t->Draw((CFont *)&g_app, text, &view, g_textScale, &colour);
        t->Draw((CFont *)&g_app, text, &view, g_textScale, &colour);
        return;
    }
    static float pos[2];
    if (i == 3)
        DrawDebugString(0, (const char *)g_opaque, (float)i, (float)i + 1, 20.0f, pos);     // 0x146A5
    else if (i == 2)
        g_app.DrawDebug();              // 0x1AE5A5: mov edi,0x4A4B90
    else if (i)
        g_app.Init();                   // 0x15C56: mov esi,0x4A4B90
    else
        ApplyPauseRequests(&g_app);     // 0x16623: mov eax,0x4A4B90
}
