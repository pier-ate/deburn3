// Harness driver for src/frontend/online/terms.cpp.
#include "core/inobject.h"
#include "frontend/online/terms.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_CCC90
#define ONL_POLL
#define ONL_WIDGETS
#define ONL_LOBBY
#define ONL_BUDDY
#define ONL_ERRORTEXT
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_REL_AB5D0
#define ONL_REL_AB5D8
#include "online_standins.h"
#include "render/graphicsmgr.h"

bool __stdcall OnlineTermsShow(CB3OnlineLoginToLobbyPageStorage *screen, const char *name, const char *tag, bool flag);

// 0x1C68C0 CFeSpritePool::Free: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body, holding an
// aligned local so that its callers keep the stack aligned.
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
    g_onlAlignedPtr = &v;
}
void *volatile g_onlEscapeEntry[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34) };
// The online library: cdecl, outside LTCG; pointers escape.
void *(*g_onlineAlloc)(int size, int flags);
static void *volatile g_crtEsc[8];
void (*g_onlineFree)(void *mem);
extern "C" void ProtoHttpDestroy(ProtoHttpRefT *http) { g_crtEsc[0] = http; g_onlClob(); }
PIN_FUNC(ProtoHttpDestroy);
// FreeBuffers has no direct callers (its address is taken): standard thiscall.
typedef void (CB3OnlineLoginToLobbyPage::*PFN_FreeBuffers)();
PFN_FreeBuffers volatile g_keepFreeBuffers = &CB3OnlineLoginToLobbyPage::FreeBuffers;
void CB3OnlineLoginToLobbyPage::Release() {}
CB3OnlineLoginToLobbyPage g_screenTos;

// Prompt callees hold an aligned local: their callers keep the stack aligned (the dead push ecx slot);
// that needs two aligned caller functions and an aligned HarnessEntry (wave3-frontend-2 rule 4).
void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screenTos.PollNewsQuestion();           // this in ESI
    g_screenTos.AskNews(); // this in EAX
}
void AlignedCaller2()
{
    ONL_ALIGNED_FRAME();
    g_screenTos.AskShareInfo();
    g_screenTos.AskNews();
}
// esc45: a second Init (0xE2880) call site with another pivot, so LTCG cannot fold ShowTermsText's
// constant this / &s_scrollPivot into the stand-in (that dropped an argument and moved height to the stack).
extern const float krBoxPixelWidth;      // 0x0056ECCC (defined by the source)
static CVec2 g_tcPivot2;
__declspec(noinline) void InitSecondSite()
{
    ((CB3ScrollBarComponent *)g_onlEsc3[2])->Init((const CVec2 *)g_onlEsc3[1], &g_tcPivot2, (const CFeListPos *)g_onlEsc3[0], krBoxPixelWidth);
}
// esc188: OnlineTermsShow 0xA52F0 is called from its own helper with a dead double (CONV_ALIGN_NEED), not
// under ONL_ALIGNED_FRAME's CVec2: a CVec2 anywhere above it re-homes SetHelp's help=EBX onto the stack (esc57)
// and the game's split zero web in EBX (`xor ebx,ebx` per entry arm) is lost (124 -> 89). The rest keeps the
// aligned frame (without it 0xA5EE0/0xA5500 lose their MATCH), so HarnessEntry itself is plain.
__declspec(noinline) void TermsShowCaller()
{
    CONV_ALIGN_NEED();
    OnlineTermsShow(&g_screenMgr.m_onlineLoginToLobby, "a", "b", false);        // 0x6E116
}
__declspec(noinline) void AlignedEntry()
{
    ONL_ALIGNED_FRAME();
    g_screenTos.HandleLobbyStatus();
    // PollDownload: reached through vs->Update() only (esc45: a direct call from this aligned entry padded
    // ShowTermsText 0xA59A0 and moved its this to the stack).
    g_screenTos.PollShareInfoQuestion();
    StartTosDownload();
    AlignedCaller1();
    AlignedCaller2();
    g_screenTos.PollDone();
    CScreen *vs = &g_screenTos;
    vs->Update();                        // virtual: no direct callers
    InitSecondSite();
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    AlignedEntry();
    TermsShowCaller();
}
CFeTextBoxParams g_feTextBoxParams;
extern const float krPageScrollHeightInPixels;      // 0x0056ED58 (defined by the source)
extern const CVec2 kScrollStart;                    // 0x0056ECD8 (defined by the source)
extern CVec2 g_termsPanelPivot;
// krBoxPixelWidth (the box height ShowTextPanel gets by value) is not escaped (match_m21/m24).
void *volatile g_onlTosEscape2[] = { &g_feTextBoxParams, (void *)&krPageScrollHeightInPixels, (void *)&kScrollStart,&g_termsPanelPivot, &g_frontEndShared.m_spritePool.m_rootNode, &g_graphicsManager.m_font };
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

#include "net/netvoice.h"
// p346: OnlineTermsShow (0xA52F0) and its callees.
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_onlTosEscape3[] = { &g_singleHelp, &g_frontEndShared.m_strings.m_next };
// 0xCA090 CB3HelpBarComponent::SetHelp: this=EAX, help=EBX (two longer-lived locals take ESI/EDI), width=XMM0, list and b on the stack.
float g_onlTosF[1];
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    CONV_STACK(list);
    CONV_STACK(b);
    g_onlTosF[0] = width;               // esc374: stored first, before the CVec2 (gamebrowser.activate.cpp's form): width in XMM0
    CVec2 v(1.0f, 2.0f);                // an EBP frame holding an aligned local
    g_onlAlignedPtr = &v;
    g_onlSink[23] = (int)this + m_layer;
    int x = g_onlSink[24] + 1;
    int y = g_onlSink[24] + 2;
    g_onlClob();
    g_onlSink[25] = x + (int)list + b;
    g_onlSink[26] = y + (int)help->text;
    g_onlClob();
    g_onlSink[27] = x + y + (int)help;
    return true;
}
// 0x1BA7E0 CLobbyClient::LogInToServer: this=ECX, three stack arguments, ret 0xC.
void CLobbyClient::LogInToServer(const char *name, const char *pass, int unused)
{
    CONV_STACK(name);
    CONV_STACK(pass);
    CONV_STACK(unused);
    // esc153: `this` first (it went to the stack, ret 0x10, with Touch() as its only use).
    g_onlSink[29] = (int)this;
    g_onlSink[28] = (int)name + (int)pass + unused;
    ((COnlPinned *)this)->Touch();
}
// 0x104440 CNetComms::VoiceInit: this=ESI (kept), calls out.
extern "C" char g_netCommsStorage[0x8300];
char g_netCommsStorage[0x8300];
#pragma comment(linker, "/alternatename:?g_netComms@@3VCNetComms@@A=_g_netCommsStorage")
bool CNetComms::VoiceInit()
{
    g_onlClob();
    g_onlSink[24] = m_voiceMode;
    g_onlSink[25] = m_voiceModeWanted;
    return true;
}

// p378: PollTermsText (0xA5AA0) callees.
#include "game/b3game.h"
#include "common/conv.h"
// 0xD03D0 CB3PageTextComponent::Release (slot 1, called directly): this=ECX, calls out.
void CB3PageTextComponent::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[20] = 1; }
// 0xD0560 ScrollUp: this=ECX, returns AL.  0xD0440 ScrollDown: this=EAX, returns AL.
bool CB3PageTextComponent::ScrollUp() { ONL_ALIGNED_FRAME(); ((COnlPinned *)this)->Touch(); return g_onlSink[21] != 0; }
#include "common/leafclob.h"
// esc151: reads two members first like the real body (this=EAX; the plain store gave ECX, standinaudit DIFF).
bool CB3PageTextComponent::ScrollDown()
{
    ONL_ALIGNED_FRAME();
    int a = ((int *)this)[12], b = ((int *)this)[13];
    g_onlSink[22] = a;
    g_onlSink[24] = b;
    LEAF_CLOBBER();     // esc186: a leaf in the game (was g_onlClob())
    return g_onlSink[23] != 0;
}
// 0xD06D0 CB3PageTextComponent::NumTextLines (the shared body): this=EAX.
int CB3PageTextComponent::NumTextLines() { return (int)ceil(m_text->size.y * (1.0f / 27.0f)); }
char *g_lobbyRecord;
// The lobby library (cdecl, outside LTCG).
static void *volatile g_tosEsc[4];
int LobbySessionGetState(void *session) { g_tosEsc[0] = session; g_onlClob(); return g_onlSink[24]; }
int TagFieldSetNumber(char *buf, int size, const char *tag, int value) { g_tosEsc[1] = buf; g_tosEsc[2] = (void *)tag; g_onlClob(); buf[size] = (char)value; return 0; }
int LobbySessionSend(void *session, int id, const char *record, LobbySessionCallbackT cb, void *user) { g_tosEsc[3] = (void *)record; g_tosEsc[0] = session; g_tosEsc[1] = user; g_onlClob(); return id + (int)cb; }
// esc151: the originals take every argument on the stack (cdecl; standinaudit DIFF): keep the declared convention.
PIN_FUNC(LobbySessionGetState);
PIN_FUNC(TagFieldSetNumber);
PIN_FUNC(LobbySessionSend);
void LobbyLoginCallback(int a, int b, int status, CLobbyClient *client) { g_onlSink[25] = a + b + status + (int)client; g_onlClob(); }
void *volatile g_pinLoginCb = (void *)&LobbyLoginCallback;
#include "rankings.input.cpp"
