// C02: CRaceClock::Init orders (0x1B5A80). game: mov eax,[frame]; movss; xor edx,edx; mov [ecx+14],eax; mov eax,1; ...
#include "common/pin.h"
int g_frameCount; float g_frameStep;
struct C {
    int a, b, c, d, e, start, rate; float tick, time; int newRate; bool running;
    void I0(); void I1(); void I2(); void I3(); void I4(); void I5();
};
void C::I0() { a = 0; start = g_frameCount; tick = g_frameStep; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; }
void C::I1() { start = g_frameCount; a = 0; tick = g_frameStep; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; }
void C::I2() { tick = g_frameStep; start = g_frameCount; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; time = 0.0f; }
void C::I3() { start = g_frameCount; tick = g_frameStep; a = b = c = d = e = 0; rate = newRate = 1; running = false; time = 0.0f; }
void C::I4() { start = g_frameCount; tick = g_frameStep; a = 0; b = 0; c = 0; d = 0; e = 0; newRate = 1; rate = 1; running = false; time = 0.0f; }
void C::I5() { start = g_frameCount; tick = g_frameStep; time = 0.0f; a = 0; b = 0; c = 0; d = 0; e = 0; rate = 1; newRate = 1; running = false; }
typedef void (C::*PM)();
PIN_METHOD(C, I0, PM); PIN_METHOD(C, I1, PM); PIN_METHOD(C, I2, PM); PIN_METHOD(C, I3, PM); PIN_METHOD(C, I4, PM); PIN_METHOD(C, I5, PM);
C g_c;
extern "C" __declspec(dllexport) void HarnessEntry() { g_c.I0(); g_c.I1(); g_c.I2(); g_c.I3(); g_c.I4(); g_c.I5(); }
