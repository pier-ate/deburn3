// Harness driver for src/frontend/screens/C_vt_003AC044.cpp.
#define SS_GLOBALS
#define SS_SETTEXT
#define SS_D4700
#include "screen_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "frontend/C_vt_003AB4E0.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C0.h"
#include "camera/cartables.h"

void FormatOneString(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst);
void __fastcall FeSetScreenHeader(int mode, CgsID id);

int g_gameMode, g_fe_463AFC, g_fe_463B20;
unsigned char g_fe_463C63;
unsigned short *g_feTextHeap;
UTF16 g_playerNames[2][18];
void *volatile g_escapeHeader[] = { &g_gameMode, &g_fe_463AFC, &g_fe_463B20, &g_fe_463C63, &g_feTextHeap, g_playerNames };

// 0xBCEF0 FeLobbyPageTextId: page=EAX, cdecl.
int FeLobbyPageTextId(int page)
{
    g_ssSink[20] = page;
    g_ssClob();
    return g_ssSink[21];
}

CFeLobby g_feLobby;
const int g_carNameIds[NUM_CARS] = { 11, 12, 13 };
void *volatile g_720B0Escape[] = { &g_feLobby, &g_textBank, &g_widgetMgr };

// 0xBEA70: this=ECX, slot=EAX, returns EDX:EAX.
unsigned __int64 CFeLobby::SlotCar(int slot)
{
    g_ssSink[0] = slot;
    g_ssSink[5] <<= (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[1] << 32) | (unsigned)g_ssSink[6];
}
// 0x158A60: cdecl, CgsID on the stack.
int FindCarIndex(CgsID id) { g_ssSink[2] = (int)id + (int)(id >> 32); g_ssClob(); return g_ssSink[3]; }
// 0xBEAE0 EntryFlag (this=EAX, index=EDX): a leaf.
unsigned char C_vt_003AB4E0::EntryFlag(int index) { return ((unsigned char *)this)[index * 12 + 0x1F] ^ (unsigned char)(int)this; }
// 0xBDF10 CanPageForward (this=EAX): a leaf.
bool C_vt_003AB4E0::CanPageForward() { return ((int *)this)[0x244 / 4] > 0; }
// 0xBDF90.
bool FeLobbyCursorHasVariants() { ASM_OPAQUE(); return g_ssSink[30] > 1; }
// 0xCAD90 Release (virtual slot 1, called directly): this=ECX.
void C_vt_003AB4C0::Release() { g_ssSink[24] = (int)this; g_ssClob(); }
void C_vt_003AB4C0::Slot0(int arg) { g_ssSink[4] = arg; }
// 0xC9F50: this=ECX.
bool C_vt_003AB4C0::Func_C9F50() { g_ssSink[10] <<= (int)this; g_ssClob(); return true; }
// 0xC9F10: this on the stack, text=EAX, b=CL, width=XMM0, ret 4.
void C_vt_003AB4C0::SetHelpOne(const unsigned short *text, int b, float width)
{
    CONV_STACK_THIS();
    g_ssSink[25] = (int)text;
    g_ssSink[26] = b;
    g_ssF[5] = width;
    g_ssClob();
}

C_vt_003AC044 *volatile g_pScreen;
extern "C" __declspec(dllexport) void HarnessEntry(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst, int mode, CgsID id)
{
    FormatOneString(arg, fmt, dst);
    FeSetScreenHeader(mode, id);
    g_pScreen->Func_720B0();
}
