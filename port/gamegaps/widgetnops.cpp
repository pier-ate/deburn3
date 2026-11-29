// PORT-GAP: widget virtuals the matched source declares and never defines because the game's body is empty: the
// XBE vtable slot holds 0x249B0 (CB3GameMode::NopArg, the ICF-folded `ret 4` every empty one-argument member
// shares) or 0x20CD0 (NullFunction, `ret`). Without a definition the port linked them to traps (the race-intro
// loading screen's hint panel C_vt_003AB548 reached one). Listed with build/agent_port6/nopslots.py from the trap
// table against the XBE vtables; remove a line once src/ defines the member.
#include "core/hconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/C_vt_003AB498.h"
#include "frontend/C_vt_003AB528.h"
#include "frontend/C_vt_003AB548.h"
#include "frontend/C_vt_003AB568.h"
#include "frontend/C_vt_003AB580.h"
#include "frontend/C_vt_003AB5B0.h"
#include "frontend/C_vt_003AB5C8.h"

void C_vt_003AB498::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB498)
void C_vt_003AB4D8::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB4D8)
void C_vt_003AB508::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB508)
void C_vt_003AB528::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB528)
void C_vt_003AB548::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB548)
void C_vt_003AB550::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB550)
void C_vt_003AB568::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB568)
void C_vt_003AB570::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB570)
void C_vt_003AB580::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB580)
void C_vt_003AB5B0::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB5B0)
void C_vt_003AB5C8::Slot0(int) {}     // PORT 0x000249B0 (vtable 0x3AB5C8)
void CB3ChatDisplayComponent::Slot0(int) {}   // PORT 0x000249B0 (vtable 0x3AB540; on3: the lobby's chat box)
void C_vt_003ABFFC_2::Slot0() {}      // PORT 0x00020CD0 (vtable 0x3ABFFC)
void C_vt_003ABFFC_2::Slot1() {}      // PORT 0x00020CD0 (vtable 0x3AC000)
