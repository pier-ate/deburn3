// App tasks: boot/front-end loader glue (provisional; config/tu_split.csv tu 4,
// 0x13EB0-0x146E0). Only the two small state functions are decompiled.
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
#include "world/trafficnet.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"
#include "render/eatrax.h"
#include "cg1/unicode.h"
#include "cg1/fenode.h"
#include "core/vec4.h"
#include "assets/skeldebug.h"
#include <stdio.h>

void DrawEntityBoxes();                                         // 0x00116310 (vehicle_006)
void DrawStreamDebug(CDebugDisplay *d);                         // 0x00116CB0 (vehicle_006; d in EAX)
void DrawTrafficDebug2C640();                                   // 0x0002C640 (track_002)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50 (cdecl)
// One entry of the debug line buffer (stride 0x20; the colour is the packed RGBA at +0x18).
struct SDebugVertex
{
    float          x, y, z;
    float          pad0C[3];
    unsigned int   colour;
    float          pad1C;
    SDebugVertex() {}                   // dp1: puts the buffer into LTCG's block of start-up objects
};
SDebugVertex g_debugVerts4A4390[64];                     // 0x004A4390
int g_420C5C;                                            // 0x00420C5C
int g_420C60;                                            // 0x00420C60



// FUNCTION: 0x00013eb0
void CAppState::Init()
{
    g_420C60 = 0;
    g_420C5C = 0x40;
    ResetDebugDisplay(&debug);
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
    CDebugDisplay *d = &debug;
    if (d->show07)
        d->DrawSkeletons();
    if (d->show08)
        DrawEntityBoxes();
    if (d->show06)
        DrawStreamDebug(d);
    if (d->showCollisionTris)
        d->DrawCollisionTris();
    if (d->showHulls)
        d->DrawHulls();
    if (g_trafficSystem.m_data) {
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

// FUNCTION: 0x00014090 ?Draw@CLine3D@@QAEXPBUCColourF@@@Z
// Queues a coloured 3D line (two vertices) in the debug vertex buffer; when the buffer is full it first
// flushes the queued lines with the same pass as CAppState::DrawDebug. Callers: CText3D::Draw 0x141D0,
// the skeleton/hull/entity debug passes. The out-of-line CRGBA::Set 0x11F10 packs the colour.
#pragma inline_depth(0)
void CLine3D::Draw(const CColourF *colour)
{
    CONV_ALIGN16_OBJ();            // the game's `and esp,-16` frame (the out-of-line CRGBA::Set is a realign16 callee)
    if (g_420C60 > g_420C5C - 1) {
        if (g_420C60 % 2 > 0)
            g_420C60--;
        BeginDebugDraw();
        BindShadowTexture(0);
        D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
        RwXbDrawWithState(2, g_420C60, (int)g_debugVerts4A4390, 0x20);
        ResetAlphaBlend();
        g_420C60 = 0;
    }
    CRGBA rgba;
    rgba.Set(*(const CVec4 *)colour);
#define DV g_debugVerts4A4390
    DV[g_420C60].x = a.x;
    DV[g_420C60].y = a.y;
    DV[g_420C60].z = a.z;
    DV[g_420C60].colour = *(unsigned int *)&rgba;
    g_420C60++;
    DV[g_420C60].x = b.x;
    DV[g_420C60].y = b.y;
    DV[g_420C60].z = b.z;
    DV[g_420C60].colour = *(unsigned int *)&rgba;
    g_420C60++;
#undef DV
}
#pragma inline_depth()

// FUNCTION: 0x00014170
// Debug text: converts a UTF-8 string and draws it in g_graphicsManager.m_font (the arguments after the string are
// forwarded: the caller at 0x14550 passes two pointers, a size of 20.0 and a position).
// Whole-program link: 0 since m1l (AppCallback14470 calls it through DbgBar, so this function has no aligned entry; before, ours
// padded the frame by 4 for DrawFontString).
void __fastcall DrawDebugString(int unused, const char *text, float a, float b, float size, const float *pos)
{
    wchar_t buf[256];
    Utf8ToUnicode(text, (UTF16 *)buf, 256);
    DrawFontString(g_graphicsManager.m_font, buf, a, b, size, pos);
}

// (q27x) The texts of the debug menu. Its code is not in the retail game, so nothing reads them.
const char *g_debugMenuHelp = "A:Select   B:Cancel   X:Back   Y:Log   B/W:Win Select   Left Trig Pin Window"; // 0x003C7DD0
const char *g_debugMenuPages[8] = {                      // 0x003C7DD4
    "0 - General", "1 - AI", "2 - Graphics", "3 - Networking", "4 - Physics", "5 - Sound", "6 - Traffic", "7 - Misc",
};
const char *g_debugGraphScales[4] = { " Constant ", " Variable Relative ", " Variable Absolute ", " Auto " }; // 0x003C7DF4

// The stroke font used by CText3D::Draw: per glyph six line segments of (x0, y0, x1, y1) bytes on a
// 128-unit grid, ended by an all-zero segment. Digits, letters (upper case maps to lower) and the
// punctuation ':' to '@'.
struct CGlyph3D { unsigned char seg[6][4]; };
// q30x: not const: the game has the three tables in .data.
CGlyph3D g_glyphPunct[7] = {               // 0x003C7F70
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

// a + b as a by-value sum (the endpoint b is built as cursor + x + y in fresh registers).
static inline CVec4 Vec4Sum(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

// One stroke of a glyph as a world-space line. The line is built in a helper so that CText3D::Draw itself
// writes no aligned vector object (R11: the game calls CLine3D::Draw with this=EDI).
static __forceinline void DrawGlyphSegment(const CVec4 &cursor, const CMatrix *view, float s, const unsigned char *seg, const CColourF *colour)
{
    CLine3D line;
    CVec4 ya = view->row[1] * s * (float)seg[1];
    // esc667: the X product is stored into the endpoint first, then the endpoint is replaced by the nested
    // by-value sum that reads it (game: `movaps xmm5,xmm1; movaps xmm1,xmm7; addps xmm1,xmm5; addps xmm1,xmm0`).
    line.a = view->row[0] * -s * seg[0];
    line.a = Vec4Sum(Vec4Sum(cursor, line.a), ya);
    line.b = Vec4Sum(Vec4Sum(cursor, view->row[0] * -s * seg[2]), view->row[1] * s * seg[3]);
    line.Draw(colour);
}

// FUNCTION: 0x000141d0 ?Draw@CText3D@@QAEXPAUCFont@@PBDPBUCMatrix@@MPBUCColourF@@@Z (esc667 MATCH 12 -> 0: DrawGlyphSegment's endpoint a is `line.a = X; line.a = Vec4Sum(Vec4Sum(cursor, line.a), ya)`: the destination holds the X product and is overwritten by ONE nested by-value sum that reads it; the same in two statements (`line.a = Vec4Sum(cursor, line.a); line.a = Vec4Sum(line.a, ya)`), with _mm_add_ps, through a local a, or esc666's `xa.v = a.v; a = cursor` move-out all stay 12; history: esc292: endpoint a with an X local (18), `line.a += xa; line.a += ya` (18), the sum written into the X local `xa = cursor + xa + ya` (18): the register choice for a's result stays xmm5; esc257: ddc's forms, *text re-read in every range test (no char copy) and endpoint b as one by-value sum cursor + x + y (Vec4Sum), 31 -> 18; left only endpoint a (game copies the cursor into xmm1 then adds x, y; ours adds into a copy in xmm5); a by-value sum for a too 40. Before: convention, prologue, glyph selection and segment loop match through the Y/X products; left: the game builds each endpoint as a copy of the cursor in a fresh register (movaps xmm1,xmm7; addps xmm1,X; addps xmm1,Y) and keeps xmm7, ours adds in place into the cursor register / xmm5 and the block is 6 bytes shorter; tried: nested _mm_add_ps, operand swap, Vec4Add, stepwise adds; CONV_STACK(font,text,view,colour) needed to keep the stack params)
// Draws `text` as 3D line segments starting at `pos`, along the view matrix's right and up rows
// (identity when view is null); the cursor advances along the right row by 1.3 * scale per
// character. `font` is the debug font object and goes unused.
void CText3D::Draw(CFont *font, const char *text, const CMatrix *view, float scale, const CColourF *colour)
{
    CONV_STACK(font);       // unused; pins on the others made the callers' locals escape (h3s: 0x156D50, 0x156F20)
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

// m1l: the call goes through a helper so that DrawDebugString does not get an aligned entry from 0x14470 (its link score 6 -> 0).
static __forceinline void DbgBar(const char *buf, float a, float b, float s, const float *c)
{
    DrawDebugString(0, buf, a, b, s, c);
}

// esc593: the game's `and esp,-16` frame of 0x14470 from a call-free forceinline helper, not a dead CVec4 in
// the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void AppDebugAlign16()
{
    CVec4 aligned16;        // deleted: gives the game's `and esp,-16` frame
    (void)aligned16;
}

// FUNCTION: 0x00014470 ?AppCallback14470@@YAXPBDMMM_N@Z (esc566 MATCH 7 -> 0 with a MATCH_VOLATILE self-store of X,
// the only exact form; history: only the epilogue differed: the game reloads X at g_app+0x2600 and stores it back before `Y += 16`, and ours drops that self-store; tried: X*=1, X=X, X-=0, a copy local, (float)(double)X, member-wise CVec2 ref, a 2-float struct copy (score 28), a CVec2 ctor or operator+ assign (52-92, bigger frame); esc274: X += 0.0f / -0.0f, 0+X, X/=1, a 0 dx local, reference locals (all folded, 8), x/y locals read at the top (69: spilled), _mm_store_ss(&X, _mm_load_ss(&X)) (14: keeps the store but via a register address); suspect: a cursor struct/helper whose X write the optimiser can't see as a no-op, e.g. a clamp or a write through another type; best score 8; esc325: `_mm_store_ss(&X, _mm_set_ss(X))` keeps the self-store (7: the intrinsic store always takes its address in a register, `mov eax,&X; movss [eax]`, also through a view struct or g_app.pad2600), `X = _mm_set_ss(X).m128_f32[0]` keeps it via a stack round trip (8), _mm_load_ss + m128_f32 (15), a float* cursor with nx/ny locals (8, folded), int-pun copy (8); best score 7)
// Debug text readout at (g_app+0x2600, +0x2604): the label, three numbers in a row and a bar
// of up to ten '*' for the ratio of the last two. The cursor moves down 16 per call.
#define APP_DEBUG_X g_app.m_textX
#define APP_DEBUG_Y g_app.m_textY
#pragma inline_depth(0)
void AppCallback14470(const char *text, float a, float b, float c, bool flag)
{
#pragma inline_depth(1)     // esc593: only this statement, so AppDebugAlign16 expands (esc575)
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
    if (g_app.m_2608 && c > 0.0f) {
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
    // The game's self-store of X: MATCH_VOLATILE is the only form found that keeps it with a direct address
    // (esc566; 25+ non-volatile forms in esc274/esc325 fold it or take the address in a register).
    *(MATCH_VOLATILE float *)&APP_DEBUG_X = APP_DEBUG_X;
    APP_DEBUG_Y += 16.0f;
}
#pragma inline_depth()

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// (q33x: `= false` puts them into the block of the zeros written out, 0x4A1C70)
bool g_reqPauseOn = false;                               // 0x004A1C74
bool g_reqPause = false;                                 // 0x004A1C75
bool g_reqPauseHold = false;                             // 0x004A1C76
bool g_reqPauseState = false;                            // 0x004A1C77
bool g_reqPauseOff = false;                              // 0x004A1C78
bool g_reqShow = false;                                  // 0x004A1C79
// ==== end of data ====
