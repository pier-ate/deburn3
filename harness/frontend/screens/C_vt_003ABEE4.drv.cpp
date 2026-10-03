// Harness driver for src/frontend/screens/C_vt_003ABEE4.cpp.
#include "frontend/C_vt_003ABEE4.h"
#include "core/textbank.h"
#include "common/conv.h"

CTextBank *g_textBank;
static void (*volatile g_clob7BDD0)();
static volatile int g_sink7BDD0[4];
// 0x7CC90: args=EAX (read first through memory), three stack arguments, caller-pop.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest)
{
    CONV_STACK(out);
    CONV_STACK(format);
    CONV_STACK(rest);
    g_sink7BDD0[0] = *args;
    g_clob7BDD0();
    g_sink7BDD0[1] = (int)out + (int)format + (int)rest;
}

extern "C" __declspec(dllexport) void HarnessEntry(unsigned short *buf, int value, int id)
{
    FormatBankText(buf, value, id);
}
