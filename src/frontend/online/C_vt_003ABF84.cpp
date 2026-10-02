// Online screen C_vt_003ABF84 (config/tu_split.csv tu 251, 0x96B00-0x977D0, .CRT$XCU segment 239:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <stdlib.h>
#include "frontend/online/screens_C_vt_003ABF84.h"

// FUNCTION: 0x00096b00 ?Slot2@COnlineScreen3ABF84@@
void COnlineScreen3ABF84::Slot2(int arg)
{
    ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b30 ?Slot3@COnlineScreen3ABF84@@
void COnlineScreen3ABF84::Slot3(int arg)
{
    ApplyIncrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b60 ?CompareOnlineRows@@ (NONMATCHING the shared `return 1` block: the game puts it before the score compare and jumps back to it, ours puts it after; tried: nested ifs, ||, locals, split compares)
int __cdecl CompareOnlineRows(const void *a, const void *b)
{
    const SOnlineBoardRow *rowA = (const SOnlineBoardRow *)a;
    const SOnlineBoardRow *rowB = (const SOnlineBoardRow *)b;
    if (!rowB->m_used)
        return -1;
    if (!rowA->m_used)
        return 1;
    int sa = rowA->m_score, sb = rowB->m_score;
    if (sa < sb)
        return 1;
    return (sa <= sb) - 1;
}
