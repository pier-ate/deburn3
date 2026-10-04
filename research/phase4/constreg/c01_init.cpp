// C01: which register a repeated constant 0 / 1 gets in a store-only Init (CRaceClock::Init 0x1B5A80 shape).
// game: xor edx,edx (0 -> EDX), mov eax,1 (1 -> EAX) after the g_frameCount load in EAX.
#include "common/pin.h"
extern int g_frameCount; extern float g_frameStep;
int g_frameCount; float g_frameStep;
struct C {
    int a, b, c, d, e, start, rate; float tick, time; int newRate; bool running;
    void I0(); void I1(); void I2(); void I3(); void I4(); void I5(); void I6(); void I7();
};
// base = current src
void C::I0() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; }
// no int load
void C::I1() { tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; }
// running = 0 as int-literal; same
void C::I2() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = 0; time = 0; }
// no byte store
void C::I3() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; time = 0.0f; }
// three 1s
void C::I4() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = true; time = 0.0f; }
// load later
void C::I5() { a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; start = g_frameCount; tick = g_frameStep; }
// start from frameCount - 0 local
void C::I6() { int f = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; start = f; rate = 1; newRate = 1; running = false; time = 0.0f; }
// 1s first then 0s
void C::I7() { start = g_frameCount; tick = g_frameStep; rate = 1; newRate = 1; a = 0; b = 0; c = 0; d = 0; e = 0; running = false; time = 0.0f; }
typedef void (C::*PM)();
PIN_METHOD(C, I0, PM); PIN_METHOD(C, I1, PM); PIN_METHOD(C, I2, PM); PIN_METHOD(C, I3, PM);
PIN_METHOD(C, I4, PM); PIN_METHOD(C, I5, PM); PIN_METHOD(C, I6, PM); PIN_METHOD(C, I7, PM);
C g_c;
extern "C" __declspec(dllexport) void HarnessEntry() { g_c.I0(); g_c.I1(); g_c.I2(); g_c.I3(); g_c.I4(); g_c.I5(); g_c.I6(); g_c.I7(); }
