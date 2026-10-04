// C03: CRaceClock::Init via inline helpers / params (0x1B5A80). game: 0 -> EDX, 1 -> EAX.
#include "common/pin.h"
int g_frameCount; float g_frameStep;
struct C {
    int a, b, c, d, e, start, rate; float tick, time; int newRate; bool running;
    void Reset() { a = 0; b = 0; c = 0; d = 0; e = 0; }
    void SetRate(int r) { rate = r; newRate = r; }
    void I0(); void I1(); void I2(); void I3(); void I4(int r); void I5();
};
void C::I0() { start = g_frameCount; tick = g_frameStep; Reset(); rate = 1; newRate = 1; running = false; time = 0.0f; }
void C::I1() { start = g_frameCount; tick = g_frameStep; Reset(); SetRate(1); running = false; time = 0.0f; }
void C::I2() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; SetRate(1); running = false; time = 0.0f; }
void C::I3() { int one = 1; start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = one; newRate = one; running = false; time = 0.0f; }
void C::I4(int r) { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = r; newRate = r; running = false; time = 0.0f; }
void C::I5() { int z = 0; start = g_frameCount; tick = g_frameStep; a = z; b = z; c = z; d = z; e = z; rate = 1; newRate = 1; running = z; time = 0.0f; }
typedef void (C::*PM)();
PIN_METHOD(C, I0, PM); PIN_METHOD(C, I1, PM); PIN_METHOD(C, I2, PM); PIN_METHOD(C, I3, PM); PIN_METHOD(C, I5, PM);
C g_c;
extern "C" __declspec(dllexport) void HarnessEntry() { g_c.I0(); g_c.I1(); g_c.I2(); g_c.I3(); g_c.I4(1); g_c.I5(); }
