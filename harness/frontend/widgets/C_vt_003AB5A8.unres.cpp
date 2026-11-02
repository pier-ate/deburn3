// esc350: callees/globals of 0xCE2B0 that were unresolved in this TU's link (tools/unresaudit.py MISSING).
#include "track/texdict.h"
#include "core/vec4.h"
#include "common/conv.h"

static void (*volatile g_u5a8Clob)();
static volatile int g_u5a8Sink[4];

CTexDict *g_feTextures;                 // 0x004D41D0
CVec4 g_feKbIconColour;                 // 0x00407950 (white)
// 0x2DDF0: this=ESI, name on the stack, ret 4 (as harness/frontend/online/C_vt_003AC094.slot0.cpp).
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_u5a8Sink[0] = (int)name;
    g_u5a8Clob();
    g_u5a8Sink[1] = count;
    return entries[g_u5a8Sink[1]].tex;
}
