// Stand-ins for the callees of CB3OnlineBuddiesMenuPage::Activate (0x921A0); conventions from convprobe on
// the original (copies of the shapes in terms.stubs.cpp and messagereply.state1.cpp).
#include "frontend/online/friendslist.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/screenmgr.h"
#include "net/netsession.h"
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/vec4.h"

static void (*volatile g_acClob)();
static volatile int g_acSink[16];
static void *volatile g_acEsc[8];
static CVec2 *volatile g_acAligned;

// g_netSession (0x572980) as raw storage: CLobbyClient is polymorphic.
extern "C" char g_acNetSessionStorage[0x30E00];
char g_acNetSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_acNetSessionStorage")
void *volatile g_acNetEsc = &g_acNetSessionStorage;
void *volatile g_acEscape[] = { &g_frontEndShared.m_strings.m_next };

// 0x63670 CFrontEndShared::Reset: this=EAX, calls out.
void CFrontEndShared::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_acClob(); }

// 0x1BA780 CLobbyClient::GetBuddyServer: this=EAX, host/size/port on the stack, ret 0xC; calls out.
void CLobbyClient::GetBuddyServer(char *host, int size, int *port)
{
    CONV_STACK(host);
    CONV_STACK(size);
    CONV_STACK(port);
    g_acSink[3] = (int)this;
    g_acClob();
    g_acEsc[4] = host;
    g_acSink[4] = size;
    *port = 80;
}

// 0x1BDBD0 CBuddyClient::Connect(account, persona, ...): persona=EAX, account=ECX, this=ESI (kept), addr/port on the stack, ret 8.
int CBuddyClient::Connect(const char *account, const char *persona, int addr, int port)
{
    CONV_STACK(addr);
    CONV_STACK(port);
    char *p = (char *)this;
    g_acEsc[5] = (void *)persona;
    g_acEsc[6] = (void *)account;
    g_acClob();
    g_acSink[12] = p[8] + addr;
    g_acSink[13] = p[9] + port;
    return 0;
}

// 0x1C68C0 CFeSpritePool::Free: mem=EAX, layer=ECX, this on the stack (ret 4); holds an aligned local.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &(*(CFeHeapLayer **)((char *)this + 0x2C))[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    list->heap->freeList = block;
    CVec2 v(1.0f, 2.0f);
    g_acAligned = &v;
}

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_acSink[3] = style;
    g_acSink[4] = (int)this;
    g_acClob();
    g_acSink[5] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_acClob();
    m_style = (char)mode;
    return true;
}
// 0xD3AF0: this=EDI.
bool CB3PromptBarComponent::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_acSink[g_acSink[6]];
    g_acClob();
    p[0] = (int)m_upperPanel;
    g_acClob();
    p[1] = (int)m_upperPanelCopy;
    return true;
}
// 0xCD7F0: this=ECX (kept), calls out.
struct CAcPinned { __declspec(noinline) void Touch() { g_acSink[11] = (int)this; g_acClob(); } };
typedef void (CAcPinned::*PFN_AcTouch)();
PIN_METHOD(CAcPinned, Touch, PFN_AcTouch);
bool CB3OnScreenKeyboardComponent::Prepare() { ALIGN_NEED(); ((CAcPinned *)this)->Touch(); g_acSink[10] = 1; return true; }
