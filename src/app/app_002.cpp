// App tasks: boot/front-end loader glue (provisional; config/tu_split.csv tu 4,
// 0x13EB0-0x146E0). Only the two small state functions are decompiled.
#include "core/hconst.h"
#include <xtl.h>
#include "app/appstate.h"
#include "vehicle/debugdisplay.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"
#include "render/eatrax.h"
#include "cg1/unicode.h"

void DrawEntityBoxes();                                         // 0x00116310 (vehicle_006)
void DrawDebugDisplay116CB0(CDebugDisplay *d);                  // 0x00116CB0 (vehicle_006; d in EAX)
void DrawTrafficDebug2C640();                                   // 0x0002C640 (track_002)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50 (cdecl)
// 0x001C1250 (render2d_005; placeholder name/params): draws a wide string in a font, cdecl-looking
// but callee-pop (ret 0x18). The last pointer is the screen position.
void __stdcall DrawFontString(CFont *font, const wchar_t *text, int a, int b, float size, const float *pos);
extern char g_debugVerts4A4390[];                               // 0x004A4390 (debug vertex buffer)

// FUNCTION: 0x00013eb0
void CAppState::Init()
{
    g_420C60 = 0;
    g_420C5C = 0x40;
    ResetDebugDisplay((CDebugDisplay *)debug);
    m_25f0 = false;
    m_25f1 = false;
    m_25f2 = false;
    m_25f3 = false;
    m_25f4 = true;
    g_appCallback = AppCallback14470;
    m_2608 = true;
    m_25fc = -1;
}

// FUNCTION: 0x00013f10
void ApplyPauseRequests(CAppState *app)
{
    if (g_reqPauseOn) {
        app->pauseLatched = true;
        app->showLatched = true;
        app->paused = false;
        app->showA = false;
    }
    if (g_reqPause) {
        app->pauseLatched = true;
        app->paused = false;
    }
    if (g_reqPauseOff) {
        app->pauseLatched = false;
        app->showLatched = false;
        app->paused = true;
        app->showA = true;
    }
    if (g_reqShow) {
        app->showLatched = false;
        app->showA = true;
    }
    if (app->pauseLatched) {
        if (g_reqPauseHold) {
            app->paused = true;
            g_reqPauseState = true;
        } else {
            app->paused = false;
            g_reqPauseState = false;
        }
    }
    if (app->showLatched)
        app->showA = g_reqPauseState != false;
    g_reqPauseOn = false;
    g_reqPause = false;
    g_reqPauseHold = false;
    g_reqPauseState = false;
    g_reqPauseOff = false;
    g_reqShow = false;
}

// FUNCTION: 0x00013fb0
// Per-frame debug overlays (this = the app object): the debug display's passes, the traffic
// bounds and, while the fade counter runs, the queued debug geometry.
void CAppState::DrawDebug()
{
    CDebugDisplay *d = (CDebugDisplay *)debug;
    if (d->show07)
        d->DrawSkeletons();
    if (d->show08)
        DrawEntityBoxes();
    if (d->show06)
        DrawDebugDisplay116CB0(d);
    if (d->showCollisionTris)
        d->DrawCollisionTris();
    if (d->showHulls)
        d->DrawHulls();
    if (g_trafficWorld.m_data) {
        if (m_25f0)
            DrawNearTrafficBounds();
        if (m_25f1)
            DrawTrafficDebug2C640();
    }
    if (g_420C60 % 2 > 0)
        g_420C60--;
    if (g_420C60 > 0) {
        BeginDebugDraw();
        BindShadowTexture(0);
        D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
        RwXbDrawWithState(2, g_420C60, (int)g_debugVerts4A4390, 0x20);
        ResetAlphaBlend();
        g_420C60 = 0;
    }
}

// FUNCTION: 0x00014170
// Debug text: converts a UTF-8 string and draws it in g_font (the arguments after the string are
// forwarded: the caller at 0x14550 passes two pointers, a size of 20.0 and a position).
void __fastcall DrawDebugString(int unused, const char *text, int a, int b, float size, const float *pos)
{
    wchar_t buf[256];
    Utf8ToUnicode(text, (UTF16 *)buf, 256);
    DrawFontString(g_font, buf, a, b, size, pos);
}
