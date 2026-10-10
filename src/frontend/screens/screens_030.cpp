// Front-end screens, TU 0x8BD20-0x8C920 (config/tu_split.csv tu 240, .CRT$XCU segment 229:
// headers H1 H2 H3 H5 H4 H6). The online results board: BoardShow (0x8BD20); the BoardApply
// (0x8BFF0) and the sprite layout (0x8C670) follow.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"
#include "core/textbank.h"
#include "vehicle/collisionhull.h"      // Vec4Min (inline-asm componentwise min)
#include <stddef.h>

// The board's tables (defined in C_vt_003ABF04.cpp / the data of 0x8A0E0).
struct SFeCell { float a; float b; bool c; };           // 12 bytes
struct SFeStep { int a; int b; int c; };                // 12 bytes
extern SFeCell g_fe_467980[14];                         // 0x00467980 (9 cells, then the extra row of 5)
extern SFeStep g_fe_467760[9][5];                       // 0x00467760
extern CFeTextRecord g_fe_56D850;                       // 0x0056D850 the record template
extern CFeTextRecord g_fe_56C850[9];                    // 0x0056C850 the results board records
extern float g_fe_56E008, g_fe_56DFA0, g_fe_56DDE4, g_fe_56E000;    // 0x0056E008, 0x0056DFA0, 0x0056DDE4, 0x0056E000
extern char g_fe_56C880[], g_fe_56C884[], g_fe_56C898[];    // 0x0056C880, 0x0056C884, 0x0056C898 (fields of g_fe_56C850's rows, 0x50 apart)
extern const char *g_fe_56C988, *g_fe_56C9D8;               // 0x0056C988, 0x0056C9D8 (row 3 / row 4 text)
void BoardRowText();                                 // 0x8B440 (no arguments)
// 0x1C3A80 / 0x1C4850: the row cell callbacks.
void DrawFeCellFitA();
void FeDrawCellTextA();

// FUNCTION: 0x0008bd20 BoardShow (NONMATCHING draft: frame (and esp,-16; sub esp,0x24) matches; the game hoists the template loads (esi/edi/xmm1-3) and copies the record in a different order, the cell constants are stored in a different order, and the three CVec2 temporaries behind Func_ECB60's pointers are guessed; tried: split names for the row fields (g_fe_56C880/84/98) to stop store forwarding, flat SFeStep stride)
// Lays the results board out: the grid constants, one record per row copied from the template (rows
// 3 and 4 get their title text, the others none) with the row's cell callbacks, then the screen's
// two corner points and the board widget's set-up.
void __stdcall BoardShow(C_vt_003ABF04 *screen)
{
    InitBoardLayout();
    RawAt<int>(g_fe_56D810, 8) = g_raceState.numRacers + 1;
    BoardRowText();
    g_fe_467980[9].b = 110.0f;
    g_fe_467980[9].a = -110.0f;
    g_fe_467980[10].b = 40.0f;
    g_fe_467980[11].b = 120.0f;
    g_fe_467980[12].b = 140.0f;
    g_fe_467980[10].a = 0.0f;
    g_fe_467980[11].a = 5.0f;
    g_fe_467980[12].a = 5.0f;
    g_fe_467980[13].a = 5.0f;
    g_fe_467980[13].b = 80.0f;
    float zero = 0.0f;
    for (int row = 2; row < RawAt<int>(g_fe_56D810, 12); row++) {
        CFeTextRecord *rec = &g_fe_56C850[row];
        rec->m_10 = g_fe_56D850.m_10;
        rec->m_14 = g_fe_56D850.m_14;
        rec->m_18 = g_fe_56D850.m_18;
        rec->m_1c = g_fe_56D850.m_1c;
        rec->m_34 = g_fe_56D850.m_34;
        rec->m_44 = g_fe_56D850.m_44;
        rec->m_text = g_fe_56D850.m_text;
        rec->m_00 = g_fe_56D850.m_00;
        rec->m_20 = g_fe_56D850.m_20;
        rec->m_30 = g_fe_56D850.m_30;
        rec->m_38 = g_fe_56D850.m_38;
        rec->m_3c = g_fe_56D850.m_3c;
        rec->m_40 = g_fe_56D850.m_40;
        rec->m_4c = g_fe_56D850.m_4c;
        // The game reaches these fields through other names (no store forwarding with the copy above).
        if (row == 3)
            g_fe_56C988 = (const char *)g_textBank->strings[0xB9C / 4];
        else if (row == 4)
            g_fe_56C9D8 = (const char *)g_textBank->strings[0xBAC / 4];
        else
            *(const char **)(g_fe_56C898 + row * 0x50) = 0;
        *(float *)(g_fe_56C880 + row * 0x50) = zero;
        *(float *)(g_fe_56C884 + row * 0x50) = zero;
        if (*(const char **)(g_fe_56C898 + row * 0x50)) {
            SFeStep *step = &((SFeStep *)g_fe_467760)[row];
            step->a = (int)DrawFeCellFitA;
            step->c = (int)rec;
            step->b = (int)FeDrawCellTextA;
        }
    }
    CVec2 corner0(g_fe_56E008, g_fe_56DFA0);
    CVec2 corner1(0.0f, 0.0f);
    CVec2 corner2(g_fe_56DDE4, g_fe_56E000);
    RawAt<CVec2>(screen, 8) = corner0;
    RawAt<CVec2>(screen, 0x10) = corner1;
    RawAt<CVec2>(screen, 0x18) = corner2;
    g_widgetMgr.m_w49D0.Func_ECB60(0, &corner2, &corner1, &corner0, false, g_fe_56D810, g_fe_467738);
    g_widgetMgr.m_w49D0.Func_ED6C0();
    SBoardFlag on;
    on.on = 1;
    BoardApply(on);
}

// The icon strip's sprite layout (callback of the results board, 0x8C670).
struct SBoardIconCtx : SOnlineIconCtx           // 0x44 bytes: an icon plus the repeat count
{
    int  count;                                 // +0x40 (SOnlineIconCtx is padded to 0x40)
};
typedef char CheckSize_SBoardIconCtx[offsetof(SBoardIconCtx, count) == 0x40 ? 1 : -1];
struct SBoardTint                               // the placement it is drawn into
{
    char  pad[0x20];
    CVec2 pos;                                  // +0x20
    CVec2 size;                                 // +0x28
    CVec4 colour;                               // +0x30
};

// FUNCTION: 0x0008c670 (NONMATCHING)
// Differs: frame (game sub esp,0x104, ours 0xf4) and the order of the CVec2 temporaries: the game builds step, base and
// the sprite position as named locals through return slots ([0x48]->[0x60], [0x58]->[0x70], ...), copies the sprite
// position/size into a second record and passes `one` and the product by pointer to Vec4Min.
// Tried: scalar vs CVec2-operator forms (pivot*scale vs scale*pivot), Vec4Min with named product, CVec4 field-wise `one`.
// Draws ctx->count copies of the icon, one every ctx->size.x to the right of origin + scale * pivot,
// each through the placement `tint` (position, scale and a colour multiplied in, clamped to 1).
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const SBoardTint *tint,
                            const SBoardIconCtx *ctx)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    for (int i = 0; i < ctx->count; i++) {
        CVec2 step = ctx->pivot * *scale;
        CVec2 base = *origin + step;
        CVec2 at;
        at.x = base.x + (float)i * ctx->size.x;
        at.y = base.y;
        CFeSprite spr;
        spr.SetImage(&at, &ctx->pivot, &ctx->size, &ctx->colour, ctx->texture, &ctx->uv0, &ctx->uv1, 0);
        CFeSprite out;
        CVec2 p(tint->pos.x + tint->size.x * spr.pos.x, tint->pos.y + tint->size.y * spr.pos.y);
        CVec2 s = tint->size * spr.size;
        out.pos = p;
        out.size = s;
        CVec4 lit = spr.colour * tint->colour;
        out.colour = Vec4Min(lit, one);
        spr.draw(&out, (char *)&spr + 0x20);
    }
}
