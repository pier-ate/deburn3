// Stand-ins for src/frontend/online/terms.cpp's new functions (p37_fe); conventions from
// convprobe on the original.
#include "frontend/online/terms.h"
#include "frontend/barsprites.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include <math.h>

static void (*volatile g_tcLib)(int);
static void *volatile g_tcEsc[8];
static volatile int g_tcSink[16];
static volatile float g_tcF, g_tcF2;
struct CTcPinned { void Touch(); };
void CTcPinned::Touch() { g_tcSink[15] = (int)this; g_tcLib(1); }
typedef void (CTcPinned::*PFN_TcTouch)();
PFN_TcTouch volatile g_tcPinTouch = &CTcPinned::Touch;

extern "C" {
ProtoHttpRefT *ProtoHttpCreate(int size) { g_tcLib(size); return (ProtoHttpRefT *)g_tcEsc[0]; }
int ProtoHttpRequest(ProtoHttpRefT *h, const char *url, int mode) { g_tcEsc[1] = (void *)url; g_tcEsc[2] = h; g_tcLib(mode); return 0; }
}
PIN_FUNC(ProtoHttpCreate);
PIN_FUNC(ProtoHttpRequest);

// The body of src/cg1/online/lobbyclient.cpp, which the game expands into 0xA5AA0.
extern __forceinline void CLobbyClient::AcceptTerms()
{
    int id = LobbySessionGetState(m_session);
    g_lobbyRecord[0] = 0;
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "TOS", 1);
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbyLoginCallback, this);
    m_busy = true;
    m_requestDone = false;
}

// 0x1BA6A0 CLobbyClient::GetTosUrl: this=ESI (kept), buf and size on the stack, ret 8; calls out.
void CLobbyClient::GetTosUrl(char *buf, int size)
{
    CONV_STACK(buf);
    CONV_STACK(size);
    char *p = (char *)this;
    g_tcLib(1);
    g_tcSink[0] = p[8];
    g_tcSink[1] = p[9];
    g_tcEsc[3] = buf;
    g_tcSink[2] = size;
}

// 0x1BA780 CLobbyClient::GetBuddyServer: this=EAX, host/size/port on the stack, ret 0xC; calls out.
void CLobbyClient::GetBuddyServer(char *host, int size, int *port)
{
    CONV_STACK(host);
    CONV_STACK(size);
    CONV_STACK(port);
    g_tcSink[3] = (int)this;
    g_tcLib(2);
    g_tcEsc[4] = host;
    g_tcSink[4] = size;
    *port = 80;
}

// 0x1BA620 CLobbyClient::SendSpam(agreed, accepted): this=ESI (kept), accepted=ECX, agreed=EDX; calls out.
static void __fastcall TcSpamSink(bool a, bool b) { g_tcSink[5] += a; g_tcSink[6] += b; }
PIN_FUNC(TcSpamSink);
void CLobbyClient::SendSpam(bool agreed, bool accepted)
{
    char *p = (char *)this;
    TcSpamSink(accepted, agreed);
    g_tcLib(3);
    g_tcSink[7] = p[8];
    g_tcSink[8] = p[9];
}

// 0x1BD6F0 CLobbyClient::ReceiveWebText: this=ESI (kept); calls out.
int CLobbyClient::ReceiveWebText()
{
    char *p = (char *)this;
    g_tcLib(4);
    g_tcSink[9] = p[8];
    g_tcSink[10] = p[9];
    return g_tcSink[11];
}

// 0x1BDBD0 CBuddyClient::Connect(account, persona, ...): persona=EAX, account=ECX, this=ESI (kept), addr/port on the stack, ret 8.
int CBuddyClient::Connect(const char *account, const char *persona, int addr, int port)
{
    CONV_STACK(addr);
    CONV_STACK(port);
    char *p = (char *)this;
    g_tcEsc[5] = (void *)persona;       // used first: EAX (esc45: declared second, set up first)
    g_tcEsc[6] = (void *)account;
    g_tcLib(5);
    g_tcSink[12] = p[8] + addr;
    g_tcSink[13] = p[9] + port;
    return 0;
}

// 0x104800 SkipBlockHeader: text=EAX, returns it; a leaf-ish call.
char *SkipBlockHeader(char *text)
{
    g_tcSink[14] = (int)text;
    g_tcLib(6);
    return (char *)g_tcEsc[5];
}

// 0x1BCA20: code=ECX; touches only EAX/ECX/EDX.
static volatile int g_tcErrBase;
int LobbyTranslateError(int code) { return g_tcErrBase >> code; }

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall TcUtf8Sink(int a, const char *src) { g_tcSink[0] += *src + a; }
PIN_FUNC(TcUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_tcEsc[7] = dst;
    TcUtf8Sink(1, src);
    g_tcLib(7);
    g_tcSink[0] += size;
}

// 0xEDD80 CB3TextComponent::Release (called directly): this=ECX.
void CB3TextComponent::Release() { ((CTcPinned *)this)->Touch(); }
// 0xD0610 CB3PageTextComponent::PlaceCursor: this=EAX.
void CB3PageTextComponent::PlaceCursor() { g_tcSink[1] = (int)this; g_tcLib(8); }
// 0xCAD90 CB3HelpBarComponent::Release (virtual slot 1, called directly): this=ECX.
void CB3HelpBarComponent::Release() { ALIGN_NEED(); ((CTcPinned *)this)->Touch(); }
void CB3HelpBarComponent::UpdateFrame(int arg) { g_tcSink[2] = arg; }
void CB3TextComponent::UpdateFrame(int arg) { g_tcSink[2] = arg; }

#include "frontend/online/onlinescreens.h"
// 0xD0150 CB3PageTextComponent::Setup: this=EDI (kept), pos=EBX, size/text/mode on the stack, ret 0xC.
bool CB3PageTextComponent::Setup(const CVec2f *pos, const CVec2f *size, const unsigned short *text, int mode)
{
    CONV_STACK(size);
    CONV_STACK(text);
    CONV_STACK(mode);
    char *p = (char *)this;
    int k = g_tcSink[10];               // esc45: a later local takes ESI, this EDI, pos EBX
    g_tcLib(4);
    g_tcSink[3] = (int)pos->x + k;
    g_tcSink[11] = k;
    g_tcLib(5);
    g_tcSink[4] = (int)pos->y + k;
    g_tcSink[12] = k;
    g_tcSink[5] = p[8] + p[9] + p[10];
    g_tcEsc[3] = (void *)size;
    g_tcEsc[3] = (void *)text;
    g_tcSink[6] = mode;
    return true;
}

// 0xE2880 CB3ScrollBarComponent::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool CB3ScrollBarComponent::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_tcF = height + 1.0f;              // esc45: height used only before the call (XMM0)
    g_tcEsc[4] = (void *)list;
    g_tcEsc[5] = (void *)pivot;
    g_tcSink[10] = list->count;
    g_tcSink[11] = (int)pivot->x;
    g_tcLib(6);
    g_tcSink[9] = (int)anchor->x;
    return true;
}

// CRT ceil (0x243373, not LTCG): in terms.crt.nogl.cpp (esc45: a /GL stand-in holding a
// double is a W function to LTCG and put ShowTermsText 0xA59A0 into a padded, stack-this frame).

// 0x1C6850 CFeSpritePool::Alloc: the real body (copy of src/cg1/render2d/batch2d.cpp), a leaf that
// clobbers EDX/ECX but no XMM register (p378: the old tiny leaf kept EDX alive across the call).
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (list->used) {
            block->next = list->used;
            list->used->prev = block;
        } else {
            block->next = 0;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->nodeBytes = parent;
    return spr;
}

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFrontEndShared *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_tcF = height;
    XmmBusy6();
    g_tcF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    // esc121: `this` read only after the opaque call and every argument stored on its own, so `this`
    // arrives directly in ESI as in the game (the sum form gave this=EAX).
    char *p = (char *)this;
    g_tcLib(8);
    g_tcSink[10] = p[8];
    g_tcSink[14] = p[10];
    g_tcSink[11] = p[9];
    g_tcSink[0] = (int)pos;
    g_tcSink[2] = (int)pivot;
    g_tcSink[3] = (int)fade;
    g_tcSink[4] = (int)text;
    g_tcSink[5] = (int)params;
    g_tcSink[6] = a;
    g_tcSink[7] = b;
}

void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_tcSink[12] = (int)spr; }
#include "textpanel_stubs.h"
#include "../../../src/frontend/render/panelexsprite.cpp"
// esc121 (as sv36_05 in creategame.help.cpp): another of SetupPanelEx's game callers writes a CVec2 in
// its own body (R11), so the game's SetupPanelEx takes `this` on the stack (`push eax`); this exported
// caller reproduces that.
extern "C" __declspec(dllexport) void HarnessPanelAligned(CFeSpriteSetup *s, int n)
{
    CVec2 v((float)n, 2.0f);
    g_tcEsc[7] = &v;
    s->SetupPanelEx(&v, &v, &v, n, 0);
}
