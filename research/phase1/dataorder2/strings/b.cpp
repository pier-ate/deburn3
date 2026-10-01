// strings/b.
#include "common.h"
__declspec(noinline) int b_f1(int i) { return "B_f1"[i] + "SHARED_AB"[i] + "SHARED_ABC"[i] + hdr_inl(i) + hdr_noinl(i); }
int b_small(int i) { return "B_small_inlinable"[i]; }  // not inline-declared; LTCG may inline it into main
