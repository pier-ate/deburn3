// CRT stand-ins compiled without /GL (not LTCG in the game): ceil 0x243373.
static volatile double g_tcCeil;
static void (*volatile g_tcCrtClob)();
extern "C" double __cdecl ceil(double x) { g_tcCeil = x; g_tcCrtClob(); return g_tcCeil; }
