// Stand-ins for physics_003: the RW Xbox state caches, the real ResetAlphaBlend (render/shadow.cpp)
// and the render module's immediate-mode helpers (0x43920, 0x43BF0, 0x43DF0, 0x43EF0).
#include "../render/rw.standins.cpp"
#include "../../src/render/shadow.cpp"
#include "physics/physicsdebug.h"
#include "common/conv.h"

unsigned char g_shadowFlag;             // 0x004A1D29
unsigned char g_debugTextured;          // 0x004A1D2A
static void (*volatile g_p3Fp)();
static void *volatile g_p3Sink;

// 0x43920: no arguments; saves EBX/ESI/EDI, clobbers EAX/ECX/EDX.
void BeginDebugDraw()
{
    g_p3Fp();
}

// 0x43BF0: texture in EAX.
void SetDebugTexture(void *texture)
{
    g_p3Sink = texture;
    g_p3Fp();
}

// 0x43DF0 / 0x43EF0: matrix in EAX, vertices and count on the stack (caller-pop).
void DrawDebugLines(const CMatrix *m, CDebugVertex *v, int n)
{
    CONV_STACK(v); CONV_STACK(n);
    g_p3Sink = (void *)m;
    g_p3Fp();
    g_p3Sink = v;
    g_p3Sink = (void *)n;
}

void DrawDebugTriStrip(const CMatrix *m, CDebugVertex *v, int n)
{
    CONV_STACK(v); CONV_STACK(n);
    g_p3Sink = (void *)m;
    g_p3Fp();
    g_p3Sink = v;
    g_p3Sink = (void *)(n + 1);
}

// 0x128D40 (physics_002): this=ECX, part=EAX, out on the stack, ret 4.
static volatile int g_p3Int;
struct CP3Touch { void Touch(); };
void CP3Touch::Touch() { g_p3Sink = this; g_p3Fp(); }
typedef void (CP3Touch::*PFN_CP3Touch)();
PFN_CP3Touch volatile g_pinP3Touch = &CP3Touch::Touch;

void CPhysicsDebug::GetBox(int part, CDebugBox *out)
{
    CONV_STACK(out);
    g_p3Int = part;
    ((CP3Touch *)this)->Touch();
    out->min.x = (float)g_p3Int;
    g_p3Fp();
    out->max.x = (float)g_p3Int;
}

// Callees that src/render/shadow.cpp gained in wave 4 (3dbdaab); without them this TU failed to link
// (silently 0/0 until progress.py reported build errors). Same shapes as harness/render/shadow.drv.cpp.
unsigned char g_texturedFlag;           // 0x004A1D2A
int           g_blendMode;              // 0x004A1D30
void         *g_rwBoundTexture;         // 0x0075DB70
float         g_shadowMatrix[16];       // 0x004D66F0
float         g_shadowConst[4];         // 0x004D6730
static void (*volatile g_p3fp)();
static volatile int g_p3sink;
static void __fastcall P3ConstSink(int a, const void *b) { g_p3sink = a + (int)b; }
PIN_FUNC(P3ConstSink);
void SetVSConstant4(int reg, const void *data)
{
    P3ConstSink(reg, data);
    g_p3fp();
}
extern "C" void RwMatrixMul(void *out, const void *a, const void *b)
{
    g_p3sink = (int)out + (int)a + (int)b;
    g_p3fp();
}
PIN_FUNC(RwMatrixMul);
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_p3sink = mode + b + a + size;
    g_p3fp();
}
PIN_FUNC(RwXbDrawWithState);
