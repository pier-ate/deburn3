// own/b: calls hi() and uses DEAD_SHARED live.
#include "hdr.h"
__declspec(noinline) int b_f(int i) { return hi(i) + "DEAD_SHARED"[i] + "B_live"[i]; }
