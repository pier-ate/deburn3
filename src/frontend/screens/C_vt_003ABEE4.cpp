// Front-end screen C_vt_003ABEE4 (g_screenMgr+0x2F0) and its text helpers (config/tu_split.csv tu 212,
// 0x7BDD0-0x7CD40). Only the formatting wrapper is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003ABEE4.h"
#include "core/textbank.h"

// FUNCTION: 0x0007bdd0
void FormatBankText(unsigned short *out, ...)
{
    const int *args = reinterpret_cast<const int *>(&out + 1);
    FormatTextArgs(args, out, g_textBank->strings[0x3B5], args + 1);
}
