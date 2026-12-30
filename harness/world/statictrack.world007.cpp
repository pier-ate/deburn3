// The real static-world relocation (CStaticWorld::Relocate 0x19B4E0, this=EDI, and its callees
// CMeshGroupList/CMeshBatch::Relocate), so the linker gives PrepareStaticTrack's call the game's registers.
#include "common/pin.h"
#include "world/staticworld.h"
#include "../../src/world/staticworld.cpp"

// 0x1C8E20 stand-in (this=ECX, owned by another TU; pinned to thiscall): clobbers EAX/ECX/EDX through a call.
static void (*volatile g_fixupFp)();
volatile int g_fixupSink;
void CPackedTexture::Fixup()
{
    g_fixupSink = *(int *)this;
    g_fixupFp();
}
typedef void (CPackedTexture::*PFN_CPackedTexture_Fixup)();
PIN_METHOD(CPackedTexture, Fixup, PFN_CPackedTexture_Fixup);
