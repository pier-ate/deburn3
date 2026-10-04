// C04: does a return value pull a constant into EAX? (0x1B5A80). game: 0 -> EDX, 1 -> EAX.
int g_frameCount; float g_frameStep;
struct C {
    int a, b, c, d, e, start, rate; float tick, time; int newRate; bool running;
    __declspec(noinline) int I0(); __declspec(noinline) int I1(); __declspec(noinline) bool I2();
};
int C::I0() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; return 1; }
int C::I1() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; return newRate; }
bool C::I2() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; return true; }
C g_c[3];
extern "C" __declspec(dllexport) void HarnessEntry() { g_c[0].I0(); g_c[1].I1(); g_c[2].I2(); }
