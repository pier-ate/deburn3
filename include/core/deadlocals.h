#pragma once
// DEAD_LOCALS_64(): 64 int locals that nothing reads (t1x, 0x12C860). They make no instruction and take no stack, but VC7.1 numbers the
// symbols of a function in the order it meets them, names and expression temporaries alike (about 3 per local here), and it sorts the
// operands of an add or a product by a hash of these numbers (docs/research/ltcg-matching.md "t1x: operand order"). So the number of symbols
// IN FRONT of an expression decides between [ecx+esi] and [esi+ecx]. The original had other declarations or inlined helpers there that also
// left no code; these stand in for their number. Only for a function that matches with it and not without: `python tools/symscan.py 0x<va>`
// finds the window, which must be wide. The numbers start again in every function, so the result does not depend on the rest of the program.
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define DEAD_LOCALS_8()  { int s; int a = s * 3; int b = a * 3 + s; int c = b * 3 + s; int d = c * 3 + s; int e = d * 3 + s; int f = e * 3 + s; int g = f * 3 + s; }
#define DEAD_LOCALS_64() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8() DEAD_LOCALS_8()
#else
#define DEAD_LOCALS_8()
#define DEAD_LOCALS_64()
#endif
