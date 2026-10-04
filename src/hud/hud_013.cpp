// HUD TU 107 (provisional; config/tu_split.csv, 0x58AD0-0x59850, .CRT$XCU seg 101). Only the
// speed accessor at its end is decompiled; the widget at 0x58AD0-0x59837 (Init, Update, a 2.2 KB
// Refresh) is not attempted yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/racestate.h"
#include "hud/hud013widget.h"

// FUNCTION: 0x00059840
float CPlayerCar::GetSpeed() const
{
    return speed;
}

// 0x00058F80 (not decompiled): ret 4, the widget on the stack.
void __stdcall Func_58F80(CHudWidget3AB3C8 *w);

// FUNCTION: 0x00058f70 ?Update@CHudWidget3AB3C8@@
// Slot 0 forwards `this` to 0x58F80 as a tail call (dt is unused).
void CHudWidget3AB3C8::Update(float dt)
{
    Func_58F80(this);
}
