// CHull::MakeBox (0x156510, matching) as the real callee of BindMgrObj 0x1069C0 (p265_vehi).
#include "assets/hull.h"
#include "../../src/assets/assets_002.cpp"

CHullVec g_axisNegY;                    // 0x00413110 (needed by MakeBox)
void *volatile harness_escape_hull[] = { &g_axisNegY };
