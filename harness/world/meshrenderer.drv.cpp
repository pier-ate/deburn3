// Harness driver for src/world/meshrenderer.cpp.
#include "core/inobject.h"
#include "common/conv.h"
#include "world/staticworld.h"

// 0x1AD050 stand-in: this on the stack, group=EBX (homed after two busier loop locals take
// ESI/EDI), ret 4; an aligned EBP frame like the original, and calls that clobber EAX/ECX/EDX.
static void (*volatile g_fp)(void *);
volatile int g_meshSink;
int g_meshN, g_meshM;
void CMeshRenderer::RenderGroup(CMeshGroup *group)
{
    CONV_STACK_THIS();
    __declspec(align(16)) float local[4];
    g_fp(local);
    for (int i = 0; i < g_meshN; i++) {
        for (int j = 0; j < g_meshM; j++) {
            g_fp(local);
            g_meshSink += i + j;
        }
    }
    g_fp(this);
    g_meshSink += group->pad00[0x10];
    g_fp(local);
    g_meshSink += group->pad00[0x14];
}

#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0

extern "C" __declspec(dllexport) void HarnessEntry(CMeshGroupList *lists, int k)
{
    // 0x1AE27C: lea edi,[eax+edx*8]; push 0x7397B0; call
    g_meshRenderer.RenderList(&lists[k]);
}
