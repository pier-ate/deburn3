// L03: which if/else arm VC7.1 moves out of line when both arms only test-and-fail into a shared tail (0x28310/0x288A0).
volatile int g_sink; char g_c, g_g; int g_h, g_l;
struct L { virtual bool Conn(); virtual bool Owner(); };
bool L::Conn() { return g_sink != 0; } bool L::Owner() { return g_sink == 3; }
L g_lob; L *volatile g_pl = &g_lob;
struct M { int pad[24]; int st; bool E1(); bool E2(); bool E3(); bool E4(); bool E5(); bool E6(); bool E7(); bool E8(); bool E9(); };
#define LOB (*(L *)&g_lob)
#define PRE if (!(LOB.Conn() || g_c)) return false;
#define TAIL if (st >= 10 && st <= 12) return true; return false;
__declspec(noinline) bool M::E1() { PRE if (g_g) { if (!LOB.Owner()) return false; } else { if (g_h != g_l) return false; } TAIL }
__declspec(noinline) bool M::E2() { PRE if (!g_g) { if (g_h != g_l) return false; } else { if (!LOB.Owner()) return false; } TAIL }
__declspec(noinline) bool M::E3() { PRE if (g_g) { if (!LOB.Owner()) return false; } else if (g_h != g_l) return false; TAIL }
__declspec(noinline) bool M::E4() { PRE bool ok; if (g_g) ok = LOB.Owner(); else ok = g_h == g_l; if (!ok) return false; TAIL }
__declspec(noinline) bool M::E5() { PRE if (g_g ? !LOB.Owner() : g_h != g_l) return false; TAIL }
__declspec(noinline) bool M::E6() { PRE if ((g_g && !LOB.Owner()) || (!g_g && g_h != g_l)) return false; TAIL }
__declspec(noinline) bool M::E7() { PRE if (g_g) { if (LOB.Owner()) goto ok; } else if (g_h == g_l) goto ok; return false; ok: TAIL }
__declspec(noinline) bool M::E8() { PRE if (g_g ? LOB.Owner() : g_h == g_l) { TAIL } return false; }
__declspec(noinline) bool M::E9() { PRE if (!g_g) { if (g_h == g_l) goto ok; return false; } if (!LOB.Owner()) return false; ok: TAIL }
M g_m;
extern "C" __declspec(dllexport) void HarnessEntry() { M *m = &g_m; g_sink = m->E1()+m->E2()+m->E3()+m->E4()+m->E5()+m->E6()+m->E7()+m->E8()+m->E9(); }
