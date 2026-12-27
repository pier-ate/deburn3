// Harness driver for src/world/staticworld.cpp.
#include "common/pin.h"
#include "world/staticworld.h"

// 0x1C8E20 stand-in (this=ECX, owned by another TU; pinned to thiscall): clobbers EAX/ECX/EDX
// through a call.
static void (*volatile g_fp)();
volatile int g_objSink;
void CPackedTexture::Fixup()
{
    g_objSink = *(int *)this;
    g_fp();
}
typedef void (CPackedTexture::*PFN_CPackedTexture_Fixup)();
PIN_METHOD(CPackedTexture, Fixup, PFN_CPackedTexture_Fixup);

// Extra callers of 0x19B440 (the game has three: 0x19B4BA, 0x19CC7E, 0x19D7A3).
struct CHarnessMesh { char pad[0x50]; CMeshBatch batch; };
extern "C" __declspec(dllexport) void HarnessBatch(CHarnessMesh **meshes, int k)
{
    meshes[k]->batch.Relocate();        // 0x19CC7E: mov edi,[esi+eax*4+0x154]; lea ecx,[edi+0x50]
}

extern "C" __declspec(dllexport) void HarnessEntry(CStaticWorld **worlds)
{
    worlds[1]->Relocate();              // 0x19B06E: mov edi,[ebp+4]; call
}
