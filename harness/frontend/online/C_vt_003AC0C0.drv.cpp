// Harness driver for src/frontend/online/C_vt_003AC0C0.cpp.
#include "frontend/online/screens_C_vt_003AC0C0.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_ALIGNED_CALLEE
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_CCC90
#define ONL_POLL
#define ONL_WIDGETS
#define ONL_LOBBY
#define ONL_BUDDY
#define ONL_ERRORTEXT
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

// 0x1C68C0 CFeTexDict::Free: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body, holding an
// aligned local so that its callers keep the stack aligned.
void CFeTexDict::Free(void *mem, int layer)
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
    g_onlAlignedPtr = &v;
}
CFeTexDict g_feTexDict;
short g_fe_554968;
bool  g_fe_55496A;
void *g_fe_554990, *g_fe_554994;
void *volatile g_onlEscapeEntry[] = { &g_fe_554968, &g_fe_55496A, &g_fe_554990, &g_fe_554994 };
void *g_fe_57C1C4;
ProtoHttpRefT *g_fe_57C1B8;
// The online library: cdecl, outside LTCG; pointers escape.
void *(*g_onlineAlloc)(int size, int flags);
static void *volatile g_crtEsc[8];
void (*g_onlineFree)(void *mem);
extern "C" void ProtoHttpDestroy(ProtoHttpRefT *http) { g_crtEsc[0] = http; g_onlClob(); }
PIN_FUNC(ProtoHttpDestroy);
// FreeBuffers has no direct callers (its address is taken): standard thiscall.
typedef void (COnlineScreen3AC0C0::*PFN_FreeBuffers)();
PFN_FreeBuffers volatile g_keepFreeBuffers = &COnlineScreen3AC0C0::FreeBuffers;
void COnlineScreen3AC0C0::Slot0() {}
void COnlineScreen3AC0C0::Slot1() {}
COnlineScreen3AC0C0 g_screenTos;

// Prompt callees hold an aligned local: their callers keep the stack aligned (the dead push ecx slot);
// that needs two aligned caller functions and an aligned HarnessEntry (wave3-frontend-2 rule 4).
void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screenTos.PollAccept();           // this in ESI
    g_screenTos.ShowLoadFailedPrompt(); // this in EAX
}
void AlignedCaller2()
{
    ONL_ALIGNED_FRAME();
    g_screenTos.ShowDeclinePrompt();
    g_screenTos.ShowLoadFailedPrompt();
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    ONL_ALIGNED_FRAME();
    g_screenTos.HandleLobbyStatus();
    g_screenTos.PollDownload();
    g_screenTos.PollTermsPrompt();
    StartTosDownload();
    AlignedCaller1();
    AlignedCaller2();
    g_screenTos.PollDone();
}
CFeTextBoxParams g_feTextBoxParams;
float g_fe_56ED58, g_fe_56ECCC;
CVec2 g_fe_56ECD8, g_fe_4A3000;
int g_feTextureId;
void *volatile g_onlTosEscape2[] = { &g_feTextBoxParams, &g_fe_56ED58, &g_fe_56ECCC, &g_fe_56ECD8, &g_fe_4A3000, &g_feTextureId, &g_font };
extern const char g_lobbyRequestData[];
const char g_lobbyRequestData[] = "";
CFont *g_font;
