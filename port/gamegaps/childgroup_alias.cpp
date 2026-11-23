// PORT-ALIAS: the matched source names the vtable 0x3A9AEC component twice: C_vt_003A9AEC (include/frontend/
// component.h: g_game +0x2D2C0, the per-player objects, g_widgetMgr +0x60E0, C_vt_003AB4E8) declares its six
// virtuals and defines none; CChildGroup (include/cg1/childgroup.h, src/cg1/render2d/refcounted_3a9aec.cpp) is the
// same class with the bodies (0x1C8720..0x1C8850). The port's C_vt_003A9AEC vtable reaches these forwarders until
// src/ merges the two names. Same layout (0x50 bytes: +0x44 items, +0x48 count, +0x4C flag).
#include "core/vec4.h"
#include "cg1/childgroup.h"
#include "frontend/component.h"

#include <string.h>

static CChildGroup *Group(C_vt_003A9AEC *c) { return reinterpret_cast<CChildGroup *>(c); }

void C_vt_003A9AEC::Reset() { Group(this)->CChildGroup::Init(); }
void C_vt_003A9AEC::ClearFlag() { Group(this)->CChildGroup::Deactivate(); }
void C_vt_003A9AEC::Slot2() { Group(this)->CChildGroup::Activate(); }
void C_vt_003A9AEC::Slot3() { Group(this)->CChildGroup::Stop(); }
void C_vt_003A9AEC::Slot4(float dt)
{
    int arg;                       // 0x1C8740 passes the stack argument through to the children: its bits
    memcpy(&arg, &dt, 4);
    Group(this)->CChildGroup::Notify(arg);
}
void C_vt_003A9AEC::SetItems(void *items, int count) { Group(this)->CChildGroup::SetChildren((SGroupChild *)items, count); }
