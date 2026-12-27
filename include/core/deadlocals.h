#pragma once
// DEAD_LOCALS_64(): 64 int locals that nothing reads. They make no instruction and take no stack. The compiler numbers everything it meets
// in a function, and these numbers decide the order of the operands of sums and products behind it ([ecx+esi] or [esi+ecx]). The original
// had other declarations or inlined helpers in that place that also left no code; these stand in for their number
// (docs/research/ltcg-matching.md "t1x: operand order"). Only where a function needs it (first use: 0x12C860).
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define DEAD_LOCALS_8()  { int s; int a = s * 3; int b = a * 3 + s; int c = b * 3 + s; int d = c * 3 + s; int e = d * 3 + s; int f = e * 3 + s; int g = f * 3 + s; }
#define DEAD_LOCALS_64() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8()
#else
#define DEAD_LOCALS_8()
#define DEAD_LOCALS_64()
#endif
