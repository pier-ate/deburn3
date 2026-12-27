// Stand-ins for the externals of CB3SatNavComponent::Release (0xD9860), which expands
// CB3FrontEnd::CloseMovie and CFeStreamBuffer::Release: the XMV library calls, the movie, the
// online allocator hooks.
#include <xtl.h>
#include "common/conv.h"
#include "common/pin.h"
#include "app/feloadtask.h"
#include "cg1/audioengine.h"

static void (*volatile g_relFp)();
static volatile int g_relSink;
static volatile int g_relSinkXmv;   // esc330: own sink: with g_relSink it had CXmvMovie::Close's body, folded (foldaudit)

// 0x2CC951 XMVDecoder_TerminateImmediately (non-LTCG library, __stdcall).
void __stdcall XMVDecoder_TerminateImmediately(XMVDecoder *dec) { g_relSinkXmv = (int)dec; g_relFp(); }
PIN_FUNC(XMVDecoder_TerminateImmediately);

// 0x1C1740 CGt2dFrame::FreeChildren: this=ECX.
#include "cg1/fenode.h"
void CGt2dFrame::FreeChildren()
{
    g_relSink = 1 << (int)this;
    g_relFp();
}

// 0x1C93D0 CXmvMovie::Update: this=ESI.
void CXmvMovie::Update()
{
    g_relFp();
    g_relSink = (int)this;
    g_relFp();
    g_relSink = m_state;
}
// 0x1C9480 CXmvMovie::Close: this on the stack, ret 4.
void CXmvMovie::Close()
{
    CONV_STACK_THIS();
    g_relSink = (int)this;
    g_relFp();
}

void (*g_onlineFree)(void *mem);                      // 0x7593D8
SOnlineMemHooks g_defaultMemHooks;                    // 0x4A1BC0
extern CFeStreamBuffer *g_memHookOwner;                      // 0x4A1ED8
static SOnlineMemHooks g_relHooks;
extern "C" SOnlineMemHooks *GetOnlineMemHooks() { return &g_relHooks; }
PIN_FUNC(GetOnlineMemHooks);
// g_defaultMemHooks not escaped (esc281): the game only reads it, never takes its address (16 reads of
// 0x4A1BC0..0x4A1BCF); escaped, the `*GetOnlineMemHooks() = g_defaultMemHooks` copy is serialised (0x18CBC0).
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_memHookOwner
void *volatile g_drvEscapeRelease[] = { &g_onlineFree };
