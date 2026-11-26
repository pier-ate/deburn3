// PC port: C versions of the small leaf functions the XBE's data points at (docs/research/pc-port.md "XBE leaves
// in C"). Each `// PORT 0x<va> Name` line binds the function below it to that XBE address (tools/portcode.py kind 2),
// so every data slot holding the address (vtables, RenderWare Audio property tables, XDK interface tables) is
// pointed at the compiled C instead of the XBE's bytes.
//
// Every function reproduces its XBE body exactly as seen from a caller: the same return value in EAX (also where
// the original only leaves an argument there), the same stack clean-up (`ret N` = __stdcall with N/4 arguments; a
// body that reads ECX = __fastcall with an unused EDX), the same memory reads and writes in the same order (so
// overlapping arguments behave the same), and integer copies for the words the original moves with integer
// registers. x87 arithmetic (`fld a; fmul b; fld c; fmul d; fsubp`) is written in double: the float products are
// exact in double, so one rounding to double and one to float give the x87's result at its default 53-bit
// precision. B3_LEAFCHECK=1 runs each one against a copy of the XBE's bytes (port/xbeleaves/leafcheck.cpp).
#pragma once

#include <stddef.h>

namespace xbeleaf {

inline unsigned &U32(void *p, unsigned off) { return *(unsigned *)((char *)p + off); }
inline int &I32(void *p, unsigned off) { return *(int *)((char *)p + off); }
inline float &F32(void *p, unsigned off) { return *(float *)((char *)p + off); }
inline unsigned char &U8(void *p, unsigned off) { return *((unsigned char *)p + off); }
inline signed char &S8(void *p, unsigned off) { return *((signed char *)p + off); }
inline void *&PTR(void *p, unsigned off) { return *(void **)((char *)p + off); }

// a game global at its Xbox address (the port keeps the XBE's data image there: port/platform/xbedata.cpp)
template <class T> inline T &XbeGlobal(unsigned va) { return *(T *)(size_t)va; }

// n dwords from src to dst in ascending order, one read then one write each (the XBE's `mov` pairs / `rep movsd`)
inline void CopyWords(void *dst, const void *src, unsigned n)
{
    unsigned *d = (unsigned *)dst;
    const unsigned *s = (const unsigned *)src;
    for (unsigned i = 0; i < n; i++)
        d[i] = s[i];
}

// x87 `a*b - c*d` of four floats at 53-bit precision, stored as float
inline float CrossTerm(float a, float b, float c, float d) { return (float)((double)a * b - (double)c * d); }

}  // namespace xbeleaf
