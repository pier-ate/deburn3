// Front-end widget C_vt_003AB4E0 (config/tu_split.csv tu 288, 0xBCA70-0xBEB10, .CRT$XCU segment
// 273: headers H1 H2 H3 H5 H4 H6). 29 functions; only slot 0 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/screenmgr.h"         // g_feScreenPhase

// FUNCTION: 0x000bd9a0
// NONMATCHING: harness artefact only. The code is identical (`mov eax,ecx; cmp; jne; jmp Update; ret 4`), but tools/harness.py reads the tail jump as an internal branch when the stand-in lies after the target in our image, because the `jne` over it extends the function (wave3-frontend-2.md, friction).
// Slot 0: update only while the screen is idle (tail call).
void C_vt_003AB4E0::Slot0(int arg)
{
    if (g_feScreenPhase == 5)
        Update(arg);
}
