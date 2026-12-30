// The program's state object (CAppState) and the developers' debug drawing: lines, text in 3D and numbers on the screen.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/conv.h"
#include <xtl.h>
#include "app/appstate.h"
#include "vehicle/debugdisplay.h"
#include "traffic/trafficcar.h"
#include "world/trafficsystem.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"
#include "render/eatrax.h"
#include "cg1/unicode.h"
#include "cg1/fenode.h"
#include "core/vec4.h"
#include "assets/hulldebug.h"
#include <stdio.h>

void DrawEntityBoxes();                                         // 0x00116310 (vehicle/debugdisplay)
void DrawStreamDebug(CDebugDisplay *d);                         // 0x00116CB0 (vehicle/debugdisplay; d in EAX)
void DrawRoadDebug();                                   // 0x0002C640 (track/roaddebug)
extern "C" void RwXbDrawWithState(int mode, int count, int vertices, int stride);    // 0x001D7D50 (cdecl); mode 2 = a list of lines
// One entry of the debug line buffer (stride 0x20; the colour is the packed RGBA at +0x18).
struct SDebugVertex
{
    float          x, y, z;
    float          pad0C[3];
    unsigned int   colour;
    float          pad1C;
    SDebugVertex() {}                   // must stay: it decides where the buffer lies in memory
};
SDebugVertex g_debugVertices[64];                     // 0x004A4390
int g_debugVertexMax;                                            // 0x00420C5C
int g_debugVertexCount;                                            // 0x00420C60



// FUNCTION: 0x00013eb0
void CAppState::Init()
{
    g_debugVertexCount = 0;
    g_debugVertexMax = 0x40;
    ResetDebugDisplay(&debug);
    showNearTrafficBounds = false;
    showRoadDebug = false;
    m_25f2 = false;
    m_25f3 = false;
    m_trafficEnabled = true;
    g_appCallback = DebugReadout;
    m_showRatioBars = true;
    m_25fc = -1;
}

// FUNCTION: 0x00013f10
void ApplyPauseRequests(CAppState *app)
{
    if (g_reqPauseOn) {
        app->pauseLatched = true;
        app->showLatched = true;
        app->running = false;
        app->camerasRun = false;
    }
    if (g_reqPause) {
        app->pauseLatched = true;
        app->running = false;
    }
    if (g_reqPauseOff) {
        app->pauseLatched = false;
        app->showLatched = false;
        app->running = true;
        app->camerasRun = true;
    }
    if (g_reqShow) {
        app->showLatched = false;
        app->camerasRun = true;
    }
    if (app->pauseLatched) {
        if (g_reqStepFrame) {
            app->running = true;
            g_heldFrameRuns = true;
        } else {
            app->running = false;
            g_heldFrameRuns = false;
        }
    }
    if (app->showLatched)
        app->camerasRun = g_heldFrameRuns != false;
    g_reqPauseOn = false;
    g_reqPause = false;
    g_reqStepFrame = false;
    g_heldFrameRuns = false;
    g_reqPauseOff = false;
    g_reqShow = false;
}

// FUNCTION: 0x00013fb0
// Per-frame debug overlays (this = the app object): the debug display's passes, the traffic
// bounds and the lines that CLine3D::Draw has queued. A vertex without a partner is dropped.
void CAppState::DrawDebug()
{
    CDebugDisplay *d = &debug;
    if (d->showHullPass)
        d->DrawBodyHulls();
    if (d->showEntityBoxes)
        DrawEntityBoxes();
    if (d->showTrack)
        DrawStreamDebug(d);
    if (d->showCollisionTris)
        d->DrawCollisionTris();
    if (d->showHulls)
        d->DrawHulls();
    if (g_trafficSystem.m_data) {
        if (showNearTrafficBounds)
            DrawNearTrafficBounds();
        if (showRoadDebug)
            DrawRoadDebug();
    }
    if (g_debugVertexCount % 2 > 0)
        g_debugVertexCount--;
    if (g_debugVertexCount > 0) {
        BeginSimpleDraw();
        BindDrawTexture(0);
        D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
        RwXbDrawWithState(2, g_debugVertexCount, (int)g_debugVertices, 0x20);
        ResetAlphaBlend();
        g_debugVertexCount = 0;
    }
}

// FUNCTION: 0x00014090 ?Draw@CLine3D@@QAEXPBUCColourF@@@Z
// Queues a coloured 3D line (two vertices) in the debug vertex buffer; when the buffer is full it first
// flushes the queued lines with the same pass as CAppState::DrawDebug. Callers: CText3D::Draw 0x141D0,
// the skeleton/hull/entity debug passes. The out-of-line CRGBA::Set 0x11F10 packs the colour.
#pragma inline_depth(0)
void CLine3D::Draw(const CColourF *colour)
{
    CONV_ALIGN16_OBJ();            // the game's `and esp,-16` frame (the out-of-line CRGBA::Set is a realign16 callee)
    if (g_debugVertexCount > g_debugVertexMax - 1) {
        if (g_debugVertexCount % 2 > 0)
            g_debugVertexCount--;
        BeginSimpleDraw();
        BindDrawTexture(0);
        D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
        RwXbDrawWithState(2, g_debugVertexCount, (int)g_debugVertices, 0x20);
        ResetAlphaBlend();
        g_debugVertexCount = 0;
    }
    CRGBA rgba;
    rgba.Set(*(const CVec4 *)colour);
#define DV g_debugVertices
    DV[g_debugVertexCount].x = a.x;
    DV[g_debugVertexCount].y = a.y;
    DV[g_debugVertexCount].z = a.z;
    DV[g_debugVertexCount].colour = *(unsigned int *)&rgba;
    g_debugVertexCount++;
    DV[g_debugVertexCount].x = b.x;
    DV[g_debugVertexCount].y = b.y;
    DV[g_debugVertexCount].z = b.z;
    DV[g_debugVertexCount].colour = *(unsigned int *)&rgba;
    g_debugVertexCount++;
#undef DV
}
#pragma inline_depth()

// FUNCTION: 0x00014170
// Debug text: converts a UTF-8 string and draws it in g_graphicsManager.m_font at (x, y); `colour` is four floats, r g b a.
// The only caller is DebugReadout.
void __fastcall DrawDebugString(int unused, const char *text, float x, float y, float size, const float *colour)
{
    wchar_t buf[256];
    Utf8ToUnicode(text, (UTF16 *)buf, 256);
    DrawFontString(g_graphicsManager.m_font, buf, x, y, size, colour);
}

// The texts of the debug menu. Its code is not in the retail game, so nothing reads them.
const char *g_debugMenuHelp = "A:Select   B:Cancel   X:Back   Y:Log   B/W:Win Select   Left Trig Pin Window"; // 0x003C7DD0
const char *g_debugMenuPages[8] = {                      // 0x003C7DD4
    "0 - General", "1 - AI", "2 - Graphics", "3 - Networking", "4 - Physics", "5 - Sound", "6 - Traffic", "7 - Misc",
};
const char *g_debugGraphScales[4] = { " Constant ", " Variable Relative ", " Variable Absolute ", " Auto " }; // 0x003C7DF4

// The stroke font used by CText3D::Draw: per glyph six line segments of (x0, y0, x1, y1) bytes on a
// 128-unit grid, ended by an all-zero segment. Digits, letters (upper case maps to lower) and the
// punctuation ':' to '@'.
struct CGlyph3D { unsigned char seg[6][4]; };
// The four tables must not be const.
CGlyph3D g_glyphSigns[15] = {              // 0x003C7E08 '!' to '/'; Draw never uses it
    { 64, 0, 64, 16, 64, 32, 64, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 32, 96, 32, 128, 96, 96, 96, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 32, 0, 32, 128, 96, 0, 96, 128, 0, 32, 128, 32, 0, 96, 128, 96, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 128, 0, 128, 0, 128, 64, 128, 64, 0, 64, 0, 64, 0, 128, 0, 128, 128, 128, 64, 0, 64, 128 },
    { 0, 0, 128, 128, 0, 112, 16, 128, 112, 0, 128, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 64, 96, 64, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 96, 128, 64, 96, 64, 96, 64, 32, 64, 32, 96, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 32, 128, 64, 96, 64, 96, 64, 32, 64, 32, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 64, 0, 64, 128, 0, 64, 128, 64, 32, 32, 96, 96, 32, 96, 96, 32, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 64, 32, 64, 96, 32, 64, 96, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 64, 0, 96, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 32, 64, 96, 64, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 64, 0, 64, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
CGlyph3D g_glyphPunct[7] = {              // 0x003C7F70
    { 64, 0, 64, 16, 64, 128, 64, 112, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 32, 0, 64, 32, 64, 128, 64, 112, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 128, 0, 64, 0, 64, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 32, 128, 32, 0, 96, 128, 96, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 128, 64, 128, 64, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
CGlyph3D g_glyphDigits[10] = {             // 0x003C8018
    { 0, 0, 128, 0, 128, 0, 128, 128, 128, 128, 0, 128, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 0, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 128, 128, 128, 128, 128, 64, 128, 64, 0, 64, 0, 64, 0, 0, 0, 0, 128, 0, 0, 0, 0, 0 },
    { 0, 128, 128, 128, 128, 128, 128, 0, 128, 0, 0, 0, 128, 64, 0, 64, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 0, 64, 0, 64, 128, 64, 128, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 128, 0, 128, 0, 128, 0, 64, 0, 64, 128, 64, 128, 64, 128, 0, 128, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 128, 0, 128, 0, 128, 0, 0, 0, 0, 128, 0, 128, 0, 128, 64, 128, 64, 0, 64, 0, 0, 0, 0 },
    { 0, 128, 128, 128, 128, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 128, 0, 128, 0, 128, 128, 128, 128, 0, 128, 0, 128, 0, 0, 0, 64, 128, 64, 0, 0, 0, 0 },
    { 0, 0, 128, 0, 128, 0, 128, 128, 128, 128, 0, 128, 0, 128, 0, 64, 0, 64, 128, 64, 0, 0, 0, 0 },
};
CGlyph3D g_glyphLetters[26] = {            // 0x003C8108
    { 0, 0, 64, 128, 64, 128, 128, 0, 32, 64, 96, 64, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 0, 0, 0, 0, 128, 0, 128, 0, 128, 64, 128, 64, 0, 64, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 128, 0, 128, 0, 128, 0, 0, 0, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 128, 0, 128, 128, 64, 128, 64, 128, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 128, 0, 128, 0, 128, 0, 0, 0, 0, 128, 0, 0, 64, 64, 64, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 128, 0, 128, 0, 128, 0, 0, 0, 64, 64, 64, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 128, 0, 128, 0, 128, 0, 0, 0, 0, 128, 0, 128, 0, 128, 64, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 0, 0, 0, 64, 128, 64, 128, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 64, 0, 64, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 128, 0, 128, 0, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 128, 128, 0, 0, 64, 0, 64, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 128, 0, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 128, 0, 128, 64, 0, 64, 0, 128, 128, 128, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 128, 0, 128, 128, 128, 128, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 128, 0, 128, 0, 128, 128, 128, 128, 0, 128, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 128, 0, 128, 128, 128, 128, 128, 128, 64, 128, 64, 0, 64, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 0, 128, 128, 128, 128, 0, 128, 0, 128, 0, 64, 0, 64, 128, 64, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 128, 0, 128, 128, 128, 128, 128, 128, 64, 128, 64, 0, 64, 0, 64, 128, 0, 0, 0, 0, 0 },
    { 0, 0, 128, 0, 128, 0, 128, 64, 128, 64, 0, 64, 0, 64, 0, 128, 0, 128, 128, 128, 0, 0, 0, 0 },
    { 0, 128, 128, 128, 64, 128, 64, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 0, 0, 0, 0, 128, 0, 128, 0, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 64, 0, 64, 0, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 0, 0, 0, 0, 64, 128, 64, 128, 128, 0, 128, 0, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 128, 128, 0, 0, 0, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 128, 0, 128, 0, 128, 128, 0, 128, 0, 64, 0, 64, 128, 64, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 128, 0, 0, 0, 0, 0, 128, 128, 128, 128, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

// a + b as a new vector.
static inline CVec4 Vec4Sum(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

// One stroke of a glyph as a world-space line. Must be a function of its own, not part of
// CText3D::Draw.
static __forceinline void DrawGlyphSegment(const CVec4 &cursor, const CMatrix *view, float s, const unsigned char *seg, const CColourF *colour)
{
    CLine3D line;
    CVec4 ya = view->row[1] * s * (float)seg[1];
    // ONLY-MATCHING: `line.a` holds the x part first and is then replaced by the sum that reads it.
    line.a = view->row[0] * -s * seg[0];
    line.a = Vec4Sum(Vec4Sum(cursor, line.a), ya);
    line.b = Vec4Sum(Vec4Sum(cursor, view->row[0] * -s * seg[2]), view->row[1] * s * seg[3]);
    line.Draw(colour);
}

// FUNCTION: 0x000141d0 ?Draw@CText3D@@QAEXPAUCFont@@PBDPBUCMatrix@@MPBUCColourF@@@Z
// The game's own mistake: the sign's place in g_glyphPunct is counted from '!', but the table starts at ':'.
// Draws `text` as 3D line segments starting at `pos`, along rows 0 (left) and 1 (up) of the
// view matrix (identity when view is null); the cursor advances against row 0, to the right, by 1.3 * scale per
// character. `font` is the debug font object and goes unused.
void CText3D::Draw(CFont *font, const char *text, const CMatrix *view, float scale, const CColourF *colour)
{
    CONV_STACK(font);       // unused; the callers 0x156D50 and 0x156F20 need only this one here
    CMatrix identity;
    if (!view) {
        identity.row[0] = g_vecX;
        identity.row[1] = g_vecY;
        identity.row[2] = g_vecZ;
        identity.row[3] = g_vecOrigin;
        view = &identity;
    }
    CVec4 cursor;
    cursor = pos;
    if (*text) {
        do {
            const CGlyph3D *table;
            int index;
            if (*text >= '0' && *text <= '9') {
                table = g_glyphDigits;
                index = *text - '0';
            } else if (*text >= 'a' && *text <= 'z') {
                table = g_glyphLetters;
                index = *text - 'a';
            } else if (*text >= 'A' && *text <= 'Z') {
                table = g_glyphLetters;
                index = *text - 'A';
            } else if (*text >= ':' && *text <= '@') {
                table = g_glyphPunct;
                index = *text - '!';
            } else {
                goto advance;
            }
            {
                float s = scale * 0.0078125f;
                const unsigned char *seg = table[index].seg[0];
                while (seg[0] || seg[2] || seg[1] || seg[3]) {
                    DrawGlyphSegment(cursor, view, s, seg, colour);
                    seg += 4;
                }
            }
advance:
            cursor.v = _mm_add_ps(cursor.v, (view->row[0] * -1.3f * scale).v);
        } while (*++text);
    }
}

// ONLY-MATCHING: 0x14470 must call DrawDebugString through a function of its own.
static __forceinline void DbgBar(const char *stars, float x, float y, float size, const float *colour)
{
    DrawDebugString(0, stars, x, y, size, colour);
}

// ONLY-MATCHING: gives 0x14470 its 16-byte aligned stack. Must be a function of its own, not a CVec4 in the body.
static __forceinline void AppDebugAlign16()
{
    CVec4 aligned16;        // leaves no code
    (void)aligned16;
}

// FUNCTION: 0x00014470 ?DebugReadout@@YAXPBDMMM_N@Z
// Debug text readout at (g_app+0x2600, +0x2604): the label, three numbers in a row and a bar of '*' for how far `b` is below
// `c`: one star when they are equal, ten when b is 0. `flag` makes it red. The cursor moves down 16 per call.
// Nothing in the retail game calls it: it is only stored in g_appCallback, which nothing reads.
#define APP_DEBUG_X g_app.m_textX
#define APP_DEBUG_Y g_app.m_textY
#pragma inline_depth(0)
void DebugReadout(const char *text, float a, float b, float c, bool flag)
{
#pragma inline_depth(1)     // must be 1 for this statement only
    AppDebugAlign16();
#pragma inline_depth(0)
    CColourF colour;
    if (flag) {
        colour.r = 1.0f; colour.g = 0.0f; colour.b = 0.0f; colour.a = 1.0f;
    } else {
        colour.r = 1.0f; colour.g = 1.0f; colour.b = 1.0f; colour.a = 1.0f;
    }
    wchar_t wtext[256];
    char buf[32];
    Utf8ToUnicode(text, (UTF16 *)wtext, 256);
    DrawFontString(g_graphicsManager.m_font, wtext, APP_DEBUG_X, APP_DEBUG_Y, 20.0f, &colour.r);
    sprintf(buf, "%.03f", (double)a);
    Utf8ToUnicode(buf, (UTF16 *)wtext, 256);
    DrawFontString(g_graphicsManager.m_font, wtext, APP_DEBUG_X + 270.0f, APP_DEBUG_Y, 20.0f, &colour.r);
    sprintf(buf, "%.03f", (double)b);
    Utf8ToUnicode(buf, (UTF16 *)wtext, 256);
    DrawFontString(g_graphicsManager.m_font, wtext, APP_DEBUG_X + 340.0f, APP_DEBUG_Y, 20.0f, &colour.r);
    sprintf(buf, "%.03f", (double)c);
    Utf8ToUnicode(buf, (UTF16 *)wtext, 256);
    DrawFontString(g_graphicsManager.m_font, wtext, APP_DEBUG_X + 410.0f, APP_DEBUG_Y, 20.0f, &colour.r);
    if (g_app.m_showRatioBars && c > 0.0f) {
        int n = Clamp(1 - (int)((1.0f - b / c) * -10.0f), 0, 10);
        if (n > 0) {
            buf[n] = 0;
            int i = n;
            do {
                i--;
                buf[i] = '*';
            } while (i != 0);
#pragma inline_depth(1)
            DbgBar(buf, APP_DEBUG_X + 500.0f, APP_DEBUG_Y, 20.0f, &colour.r);
#pragma inline_depth(0)
        }
    }
    // ONLY-MATCHING: the game stores X into itself here; without the volatile the compiler drops it.
    *(MATCH_VOLATILE float *)&APP_DEBUG_X = APP_DEBUG_X;
    APP_DEBUG_Y += 16.0f;
}
#pragma inline_depth()

// ==== data this file owns (values and order from the XBE) ====
// `= false` must stay written out: it decides where they lie in memory (0x4A1C70 on).
bool g_reqPauseOn = false;                               // 0x004A1C74
bool g_reqPause = false;                                 // 0x004A1C75
bool g_reqStepFrame = false;                             // 0x004A1C76
bool g_heldFrameRuns = false;                            // 0x004A1C77
bool g_reqPauseOff = false;                              // 0x004A1C78
bool g_reqShow = false;                                  // 0x004A1C79
// ==== end of data ====
