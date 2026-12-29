// Stand-ins for src/frontend/widgets/recordlist.cpp's Setup (0xE9DA0).
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/loadscreen.h"
#include "cg1/fenode.h"
#include "common/conv.h"
#include "common/xmmparam.h"
#include "render/eatrax.h"      // CFont / CFontGlyph for the SetupFontText game body (esc352)

static void (*volatile g_suClob)();
static volatile int g_suSink[16];
static volatile float g_suFSink[4];
static void *volatile g_suEsc[8];

bool  g_showAllAwards;

CFrontEndRequest g_frontEndRequest;
extern const int g_goalGroupTextIds[4] = { 0x6da, 0x6db, 0x6dc, 0x6dd };
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571AFC, g_showAllAwards
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// h13w: g_textBank escapes in the whole-program link; without it 0xE9DA0's label loop loads it before the sprite store (6 -> 0)
struct CTextBank;
#define g_textBank IN_OBJECT(g_game, 0x2e18c, CTextBank **)  // 0x004D532C
void *volatile g_suEscape[] = { &g_frontEndRequest, &g_frontEndShared.m_strings.m_next, &g_textBank };

// 0x1C1530 CGt2dFrame::AddChild, 0x1C1B20 SetupFontText: recordlist.r2d5.cpp (j1x: the real sprites.cpp).
// 0x627B0 FindGoalSlot: req and cur on the stack, plain=AL, key=EDI (callee-pop, ret 8).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, int key, bool plain)
{
    // The real body (src/frontend/loadscreen.cpp): a leaf that touches no XMM register, so callers keep
    // constants in XMM across it (0xEA220).
    CONV_STACK(req);
    CONV_STACK(cur);
    if (plain) {
        for (int i = cur + 1; i < 20; i++)
            if (g_goalGroupTable[i] == key || key == 4)
                return i;
    } else {
        int n = *(signed char *)((char *)req + 0x35C);
        int i = 0;
        if (i < n) {
            const int *p = (const int *)((char *)req + 0xE4);
            do {
                int v = *p;
                if (v != -1 && v > cur && (g_goalGroupTable[v] == key || key == 4))
                    return ((const int *)((char *)req + 0xE4))[i];
                i++; p++;
            } while (i < n);
        }
    }
    return -1;
}
extern const int g_goalGroupTable[20] = { 0 };
// esc404: the game's Setup 0xE9DA0 reads g_2dTextDraw[1] from memory ([0x3A7AE0]); this /GL const definition folds
// it to `mov edx,0`. Moving the table into recordlist.rdata.nogl.cpp (stub entries) gave the memory read but
// Setup went 544 -> 574 in its current first-draft form: retry once Setup's body is closer.
// w52b: now defined in recordlist.rdata.nogl.cpp (stub entries, memory read as in the game).
