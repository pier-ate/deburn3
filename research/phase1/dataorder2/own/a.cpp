// own/a: includes hdr.h but never calls hi(); has a dead (unreferenced) function using DEAD_SHARED.
#include "hdr.h"
__declspec(noinline) int a_f(int i) { return "A_live"[i]; }
int a_dead(int i) { return "DEAD_SHARED"[i]; }
