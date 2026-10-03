// Harness driver for src/fx/fx_001.cpp.
#include "fx/fxtypes.h"
#include "score/scoremessage.h"
#include "common/pin.h"

static void (*volatile g_opaque)();
static volatile int g_sink;

const int g_fxMsgTable[0x40] = { 1 };

// 0x17ADD0: this=ECX (preserved), returns the record in EAX.
static CFxRecord g_rec;
CFxRecord *CFxSlot::NewRecord()
{
    g_sink <<= (int)this;
    __asm xor edx, edx
    return &g_rec;
}

char g_obj[0x400];
CFxSlot g_slot;
void *volatile harness_escape[] = { &g_obj, &g_slot, &g_rec };

extern "C" __declspec(dllexport) void HarnessEntry(int v, const UTF16 **unit, const UTF16 *str, UTF16 *dst, const UTF16 *fmt)
{
    // 0x17AB1A / 0x17AB34: eax = car + 0x2480, edi = the value, kept across both calls
    CFxList *l = (CFxList *)g_obj;
    FxListAdd(l, v);
    g_opaque();
    FxListAdd(l + 1, v);
    g_slot.Expire();
    g_sink = (int)g_slot.NextEntry();
    FormatStrUnit(unit, str, dst, fmt);
}
