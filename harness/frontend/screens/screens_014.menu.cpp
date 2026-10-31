// Stand-ins for the callees of 0x7A6C0 C_vt_003ABFDC::Slot0 (the name-entry screen): the menu input
// queries (real bodies), the keyboard widget's page selectors and the sound cues come from
// screens_019.menu.cpp (the same widget, driven by 0x7EC80); the rest is here.
#include "screens_019.menu.cpp"
#include "frontend/felist.h"
#include "game/gameobj.h"

// 0x141400 / 0x141440: this=EAX, calls out.
void CSfxPlayer::Func_141400() { g_pgSink[13] = (int)this; g_pgClob(); }
void CSfxPlayer::Func_141440() { g_pgSink[14] = (int)this; g_pgClob(); }

// 0xCBDC0 CFeListPos::Next (this=EAX): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

// 0x15530: this=EAX, name=ECX; clobbers like a call.
void CViewSlot::SetName(const UTF16 *name) { g_pgSink[1] = (int)this; g_pgSink[2] = (int)name; g_pgClob(); }
CViewSlot g_viewSlots[2];               // 0x4CFAD0
#include "game/savegame.h"
SProfileRecord *g_profile;              // 0x44CFBC

// 0xF1DB0 CB3VSelectComponent::Release: this=ECX.
struct CPgPin014 { void Touch(); };
void CPgPin014::Touch() { g_pgSink[3] = (int)this; g_pgClob(); }
typedef void (CPgPin014::*PFN_PgTouch)();
PFN_PgTouch volatile g_pinPgTouch = &CPgPin014::Touch;
void CB3VSelectComponent::Release() { ((CPgPin014 *)this)->Touch(); g_pgSink[4] = 1; }

// 0xD0120: this=ECX (shift count), value=EAX.
void CB3OnScreenKeyboardComponent::Func_D0120(int value)
{
    g_pgSink[5] = value << (int)this;
    g_pgClob();
}

// 0xD0060: this on the stack, text=ECX, flag on the stack, ret 8.
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_pgSink[6] <<= (int)text;          // first use as a shift count: text in ECX (dds1, from ddc)
    g_pgClob();
    g_pgSink[7] = flag + (int)this;
}
