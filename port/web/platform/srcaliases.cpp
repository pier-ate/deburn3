// deburn3 web build: function aliases src/ makes with `#pragma comment(linker, "/alternatename:..")`, which only the
// MSVC linker reads (data aliases are labels in tools/webdata.py's Xbox range instead).
#include <stdio.h>
#include <stdlib.h>

extern "C" int Min_114E0(int a, int b) { return a < b ? a : b; }   // = Min(int, int) (screens/groupboard, C_vt_003AB4D0)

// A virtual function slot of a vtable tools/webdata.py generated whose function is not decompiled (the native
// build's equivalent is a porttraps.cpp trap)
extern "C" void PortVtableTrap(const char *slot)
{
    fprintf(stderr, "deburn3: TRAP: %s is not ported yet (virtual)\n", slot);
    fflush(stderr);
    abort();
}
