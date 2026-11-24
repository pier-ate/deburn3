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

// vtables 0x3AC0B0 / 0x3ABF54 slot 1 = 0x7F9C0 (C_vt_003AC0E8::Slot1: a tail jump to ResetSaveFlows)
void C_vt_003AC0B0::Slot1() { ResetSaveFlows(); }   // PORT 0x0007F9C0
void C_vt_003ABF54::Slot1() { ResetSaveFlows(); }   // PORT 0x0007F9C0
// vtables 0x3ABDF4 / 0x3ABF34 slot 1 = 0xA1AB0 (CB3OnlineLobbyPage::Slot1: clears the lobby buddy callback; no
// use of this)
void C_vt_003ABDF4::Slot1() { ((CB3OnlineLobbyPage *)this)->CB3OnlineLobbyPage::Slot1(); }   // PORT 0x000A1AB0
void C_vt_003ABF34::Slot1() { ((CB3OnlineLobbyPage *)this)->CB3OnlineLobbyPage::Slot1(); }   // PORT 0x000A1AB0

// vtable 0x3AB4A8 (src/frontend/widgets/widgets_007.cpp's B3_MVP block): slot 0 the shared nop
// (CB3GameMode::NopArg 0x249B0), slot 1 Func_ED140 itself.
void CB3TableComponent::Slot0(int) {}            // PORT 0x000249B0
void CB3TableComponent::Release() { Func_ED140(); }   // PORT 0x000ED140

// vtable 0x3AB4B8 slot 1: the shared empty slot 0x20CD0.
void C_vt_003AB4B8::Release() {}                 // PORT 0x00020CD0

// vtable 0x3AB588 (CB3ScrollVSelectComponent) slot 1 = 0xE3980, which src/ names Func_E3980 (the Release: frees the
// row sprites and the bar); leaving Single Event -> Crash set-up trapped here.
void CB3ScrollVSelectComponent::Release() { Func_E3980(); }   // PORT 0x000E3980

// vtable 0x3AB5A0 (the prompt box) slot 1 = 0xCCC90, which src/ names Func_CCC90 (frees the box's sprites, then
// refreshes the prompts bar).
void C_vt_003AB5A0::Release() { Func_CCC90(); }   // PORT 0x000CCC90
