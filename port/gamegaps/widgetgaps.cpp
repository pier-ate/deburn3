// PORT-GAP: front-end widget and screen virtuals the matched source defines only for the MVP link (`#ifdef B3_MVP`,
// which the port does not define) or not at all, whose XBE slot is an ICF-shared body of a member src/ does define.
// Each line names its XBE vtable slot.
#include "core/hconst.h"
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4B8.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/savegame.h"

// (p5x: the screens' shared slots are aliases in nullslots.cpp now, the empty widget slots are in src/frontend/widgetmgr.cpp)
// vtable 0x3AB4A8 (src/frontend/widgets/widgets_007.cpp's B3_MVP block): slot 1 is Func_ED140 itself.
void CB3TableComponent::Release() { Func_ED140(); }   // PORT 0x000ED140

// vtable 0x3AB588 (CB3ScrollVSelectComponent) slot 1 = 0xE3980, which src/ names Func_E3980 (the Release: frees the
// row sprites and the bar); leaving Single Event -> Crash set-up trapped here.
void CB3ScrollVSelectComponent::Release() { Func_E3980(); }   // PORT 0x000E3980

// vtable 0x3AB5A0 (the prompt box) slot 1 = 0xCCC90, which src/ names Func_CCC90 (frees the box's sprites, then
// refreshes the prompts bar).
void C_vt_003AB5A0::Release() { Func_CCC90(); }   // PORT 0x000CCC90
