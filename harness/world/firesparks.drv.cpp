// Harness driver for src/world/firesparks.cpp.
extern const float g_k3A5600 = 0.8f;        // 0x003A5600 (rdataconst.h)
#include "core/vec4.h"
#include "core/vec2.h"
#include "core/conv.h"

extern const float kParticleGravity;
const float kParticleGravity = -9.8f;           // 0x00387464
struct CB3EffectsManager { char pad[0x65000]; };        // as big as the game's (sizeof 0x64590): the unlisted function-local statics placed after it are not "g_effectsManager+off"
CB3EffectsManager g_effectsManager;                                 // 0x005A9A00
void *volatile g_escape002[] = { &g_effectsManager };
static volatile int g_sparkSink[8];
static void (*volatile g_fp)();

struct SSparkParticle;
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt);

// 0x181A80: kind=EAX, eleven arguments on the stack, ret 0x2C.
void __stdcall SpawnSparksAlongLine(int kind, CB3EffectsManager *fx, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, bool a, bool b)
{
    CONV_STACK(fx); CONV_STACK(newPos); CONV_STACK(oldPos); CONV_STACK(vel); CONV_STACK(length);
    CONV_STACK(fade); CONV_STACK(uv); CONV_STACK(width); CONV_STACK(flag); CONV_STACK(a); CONV_STACK(b);
    g_sparkSink[0] = kind;
    g_fp();
    g_sparkSink[1] = (int)fx + (int)newPos + (int)oldPos + (int)vel + (int)uv + (int)flag + a + b;
    g_sparkSink[2] = (int)(length + fade + width);
}

extern "C" __declspec(dllexport) void HarnessEntry(SSparkParticle *sparks, float dt)
{
    // 0x17F375: push [esi+0x6457C]; push 0x60E200; call
    UpdateSparks(sparks, dt);
}
