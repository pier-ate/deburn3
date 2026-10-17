// Front-end screens, TU 0x8BD20-0x8C920 (config/tu_split.csv tu 240, .CRT$XCU segment 229:
// headers H1 H2 H3 H5 H4 H6). The online results board: BoardShow (0x8BD20); the BoardApply
// (0x8BFF0) and the sprite layout (0x8C670) follow.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "frontend/fetext.h"
#include "core/maths.h"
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
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);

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

// One entry of the table at 0x004686C0 as BoardApply reads it (SOnlineBoardRow keeps only the used flag and
// the score named).
struct SBoardEntry
{
    char  used;                                 // +0x00
    char  f1;                                   // +0x01 set: draw the icon strip
    char  f2;                                   // +0x02
    char  f3;                                   // +0x03 set: show the time
    char  pad04[4];
    float time;                                 // +0x08
    char  pad0c[4];
    int   count;                                // +0x10 icon count (clamped to 5)
    char  pad14[0x2c - 0x14];
    int   score;                                // +0x2C
    char  pad30[4];
    const char *name;                           // +0x34
};
typedef char CheckSize_SBoardEntry[sizeof(SBoardEntry) == 0x38 ? 1 : -1];
typedef SBoardIconCtx SBoardIconSlot;           // 0x50 apart (16-aligned), from 0x0056DB60
typedef char CheckSize_SBoardIconSlot[sizeof(SBoardIconSlot) == 0x50 ? 1 : -1];

extern UTF16 g_fe_467A28[9][5][35];             // 0x00467A28 (shared with 0x96FE0)
extern SBoardIconSlot g_fe_56DB60[8];           // 0x0056DB60 the icon-strip contexts
extern CVec4 g_feCaptionColour[2];              // 0x00557A00 (+0x10: the second caption colour)
extern struct CTexture *g_fe_4608F4;            // 0x004608F4 the icon texture
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3750
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const struct SBoardTint *tint,
                            const SBoardIconCtx *ctx);

#define BOARD_COPY_TEMPLATE(rec)                                                                       \
    do {                                                                                               \
        const CFeTextRecord &t_ = g_fe_56D850;                                                         \
        (rec)->m_00.v = t_.m_00.v;                                                                     \
        (rec)->m_10 = t_.m_10;                                                                         \
        (rec)->m_14 = t_.m_14;                                                                         \
        (rec)->m_18 = t_.m_18;                                                                         \
        (rec)->m_1c = t_.m_1c;                                                                         \
        (rec)->m_20.v = t_.m_20.v;                                                                     \
        (rec)->m_30 = t_.m_30;                                                                         \
        (rec)->m_34 = t_.m_34;                                                                         \
        (rec)->m_38 = t_.m_38;                                                                         \
        (rec)->m_3c = t_.m_3c;                                                                         \
        (rec)->m_40 = t_.m_40;                                                                         \
        (rec)->m_44 = t_.m_44;                                                                         \
        (rec)->m_text = t_.m_text;                                                                     \
        (rec)->m_4c = t_.m_4c;                                                                         \
    } while (0)

// Bounded copy of a UTF-16 string into a 0x23-character cell (Criterion's inline wcsncpy).
#define BOARD_COPY_TEXT(dst, src)                                                                      \
    do {                                                                                               \
        UTF16 *d_ = (dst);                                                                             \
        const UTF16 *s_ = (src);                                                                       \
        *d_ = *s_;                                                                                     \
        for (;;) {                                                                                     \
            if (d_ >= (dst) + 0x22) {                                                                  \
                *d_ = 0;                                                                               \
                break;                                                                                 \
            }                                                                                          \
            if (*s_ == 0)                                                                              \
                break;                                                                                 \
            s_++;                                                                                      \
            d_++;                                                                                      \
            *d_ = *s_;                                                                                 \
        }                                                                                              \
    } while (0)

// The game calls the header inline Min (0x114E0, core/maths.h) out of line here; the harness stand-in is
// this extern "C" name and the final link resolves it to the out-of-line copy.
extern "C" int __cdecl Min_114E0(int a, int b);
#pragma comment(linker, "/alternatename:_Min_114E0=?Min@@YAHHH@Z")

// FUNCTION: 0x0008bff0 BoardApply (NONMATCHING frame and first loop agree; block layout, spill slots, row-pointer base and template-copy order differ; esc174: Min_114E0 driver stand-in clobbers like the COMDAT original, 756 -> 741)
// Differs: the game's board-row cursor is based on the second flag byte (ecx -> row+1, `[eax-1]` for the used
// flag) and its n/idx spill slots are [esp+0x14]/[esp+0x10] (ours 0x18/0x1c); the name-cell loop falls into the
// text copy where ours lays the Utf8ToUnicode arm first (tried `idx <= n || !used` if/else flip: no change);
// the game loads the record template in a different order and hoists its stack CVec2 pairs before the loop.
// tried: inline_depth(0) (kills RawAt/CVec ctors), extern "C" Min_114E0 forwarder (kept), CVec2 temporaries for
// m_30/m_34 (kept, frame 0x44 now equal), field-wise vs macro template copy.
// Fills the results board's cells: how many rows are still racing (racers not finished, board entries
// not yet done), then for each board row the name cell (column 2), the time / status cell (column 3)
// and the score cell (column 4), each a copy of the record template plus its draw callback.
void __stdcall BoardApply(SBoardFlag flag)
{
    int count = g_raceState.numRacers;
    int n = count;
    for (int i = 0; i < count; i++) {
        if (*((char *)g_raceState.racers[i] + 0x1170))
            n--;
    }
    SBoardEntry *board = (SBoardEntry *)g_onlineBoard;
    for (int r = 0; r < *(int *)(g_fe_56D810 + 8); r++) {
        if (board[r].used && !board[r].f1)
            n--;
    }
    CFeTextRecord (*recs)[5] = (CFeTextRecord (*)[5])g_fe_56C850;
    SBoardEntry *cur = board;
    for (int idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        UTF16 *name = g_fe_467A28[idx - 1][1];
        if (idx <= n || !cur->used) {
            BOARD_COPY_TEXT(name, g_textBank->strings[0x958 / 4]);
        } else {
            Utf8ToUnicode(cur->name, name, 0x23);
            cur++;
        }
        CFeTextRecord *rec = &recs[idx][2];
        BOARD_COPY_TEMPLATE(rec);
        rec->m_text = (const char *)name;
        SFeStep *step = &g_fe_467760[idx][2];
        step->c = (int)rec;
        rec->m_20.v = g_feColourSelected.v;
        *(CVec2 *)&rec->m_30 = CVec2(0.0f, 0.5f);
        step->a = (int)DrawFeCellFitA;
    }
    cur = board;
    // (loop 2 and 3 below)
    for (int idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        if (idx > n && cur->used) {
            UTF16 *text = g_fe_467A28[idx - 1][2];
            SFeStep *step = &g_fe_467760[idx][3];
            if (!cur->f1) {
                CFeTextRecord *rec = &recs[idx][3];
                BOARD_COPY_TEMPLATE(rec);
                *(CVec2 *)&rec->m_30 = CVec2(0.5f, 0.0f);
                if (cur->f3) {
                    FormatTime(text, cur->time);
                    rec->m_20.v = g_feColourSelected.v;
                    step->a = (int)DrawFeCellFitB;
                    rec->m_text = (const char *)text;
                    step->c = (int)rec;
                } else {
                    if (cur->f2) {
                        BOARD_COPY_TEXT(text, g_textBank->strings[0x2c60 / 4]);
                        rec->m_20.v = g_feCaptionColour[1].v;
                    } else {
                        BOARD_COPY_TEXT(text, g_textBank->strings[0xba8 / 4]);
                        rec->m_20.v = g_feCaptionColour[0].v;
                    }
                    step->a = (int)DrawFeCellFitA;
                    rec->m_text = (const char *)text;
                    step->c = (int)rec;
                }
            } else {
                SBoardIconSlot *icon = &g_fe_56DB60[idx - 1];
                icon->count = Min_114E0(5, cur->count);
                icon->texture = g_fe_4608F4;
                icon->size = CVec2(28.0f, 28.0f);
                icon->colour = g_feColourSelected;
                icon->uv0 = CVec2(0.0f, 0.0f);
                icon->uv1 = CVec2(1.0f, 1.0f);
                icon->pivot = CVec2(0.0f, 0.5f);
                step->c = (int)icon;
                step->a = (int)BoardIconStrip;
            }
            cur++;
        }
    }
    cur = board;
    for (int idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        if (idx > n && cur->used) {
            UTF16 *text = g_fe_467A28[idx - 1][3];
            UTF16 *digits = text;
            int score = cur->score;
            if (score < 0) {
                *text = g_minusSign;
                score = -score;
                digits = text + 1;
            }
            IntToWStr(digits, score, 1, 0);
            CFeTextRecord *rec = &recs[idx][4];
            BOARD_COPY_TEMPLATE(rec);
            SFeStep *step = &g_fe_467760[idx][4];
            rec->m_20.v = g_feCaptionColour[0].v;
            rec->m_text = (const char *)text;
            step->a = (int)DrawFeCellFitB;
            step->c = (int)rec;
            cur++;
        }
    }
    if (flag.on)
        g_widgetMgr.m_w49D0.Func_ED6C0();
}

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
