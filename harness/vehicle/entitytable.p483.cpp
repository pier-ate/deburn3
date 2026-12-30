// p483_mix: stand-ins for the callees of 0x110AF0 (UpdateEntityPhysics) that no other surfaces file provides.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/crashdirector.h"

static int g_p483s;
static void (*volatile g_p483clob)(int);

// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
#include <stddef.h>
static void *volatile g_p483esc[4];
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_p483esc[0] = base;
    g_p483s = n + size;
    g_p483s += cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

// 0x10D1C0 (crashdirector.cpp): stack only, ret 8.
void __stdcall UpdateCrashDirector(CB3CrashActionDirector *table, float dt)
{
    CONV_STACK(table); CONV_STACK(dt);
    g_p483s = (int)table;
    g_p483clob(0);
}
