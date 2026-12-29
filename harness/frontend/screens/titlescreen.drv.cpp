// Harness driver for src/frontend/screens/titlescreen.cpp.
#include "core/inobject.h"
#include "cg1/xnetlink.h"
#include "frontend/screenmgr.h"
#include "core/textbank.h"
#include "core/conv.h"
#define SS_GLOBALS
#define SS_PLAY
#define SS_PROMPTTEXTS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_REFRESH
#define SS_ALLOC
#include "screen_standins.h"

int XNetLinkTakePending(CXNetLink *link);
bool __stdcall PrepareTitleScreenPage(CB3TitleScreenPage *screen);
extern "C" char g_xnetLinkStorage[sizeof(CXNetLink)];
char g_xnetLinkStorage[sizeof(CXNetLink)];
#pragma comment(linker, "/alternatename:?g_xnetLink@@3VCXNetLink@@A=_g_xnetLinkStorage")
#define g_xnetLink IN_OBJECT(g_netSession, 0x92a8, CXNetLink *)  // 0x0057BC28

#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
int g_buttonTextIds[10];
CPromptButtons g_promptButtons[16];
void *volatile g_f14Esc[] = { &g_audioTime, &g_xnetLink };   // esc284: g_promptButtons unescaped (game W0 A0)
// esc342: the screen state sits in the front-end object 0x557880 whose address the game takes
// (escapeaudit ADDR-TAKEN); escaped per driver, not in screen_standins.h (trades between TUs).
void *volatile g_esc342Fe[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase };

// 0x181C0 CInput::IdleTime: this=EDX, player=AL, float in XMM0.
static void __fastcall IdleSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(IdleSink);
float CInput::IdleTime(char player) { g_ssSink[16] = player; IdleSink(0, (int)this); return g_ssF[0]; }
// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL.
bool CInput::MenuAccept(char player)
{
    g_ssSink[10] = player;
    g_ssClob();
    acceptPad = (char)g_ssSink[11];
    g_ssSink[13] = (int)this + (int)pads[1].index;
    return g_ssSink[12] != 0;
}
// 0x179D0 CInput::StartButtonPressed: player=AL, edge=BL, this=ESI.
bool CInput::StartButtonPressed(bool edge, char player)
{
    g_ssSink[14] = player;
    g_ssClob();
    g_ssSink[15] = (int)edge + *(int *)this;
    acceptPad = (char)edge;
    return g_ssSink[15] != 0;
}

#include "audio/musicplayer.h"
#include "frontend/fetitle.h"
#include "frontend/online/lobbypage.h"
#include "../flow/training.music.cpp"       // the music-player stand-ins (NeedsNewSong, IsSongAllowed, ChooseNextSong, ...)

static volatile float s_krBarTitleOutY[1]; extern const float krBarTitleOutY = s_krBarTitleOutY[0]; static volatile float s_krBarTitleSlidePixels[1]; extern const float krBarTitleSlidePixels = s_krBarTitleSlidePixels[0];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): krBarTitleOutY, krBarTitleSlidePixels
void *volatile g_f14Esc2[] = { g_pads };
// 0xC9F50: this=ECX, realigns.
bool CB3HelpBarComponent::Prepare() { SS_NEED(); g_ssSink[10] <<= (int)this; g_ssClob(); return true; }
// 0xEE710: this=EBX, realigns.
// esc188: comes out this=EDI here (game EBX); the two-locals EBX form re-homes it on the stack instead
// (0x8D790 199 -> 201: an 8-aligned object up the chain, esc57), so it is kept as it was.
bool CB3TitleScreenComponent::Prepare() { SS_NEED(); int n = g_ssSink[12]; int m = g_ssSink[11]; g_ssClob(); g_ssSink[13] = ((int *)this)[2] + n; g_ssClob(); g_ssSink[14] = ((int *)this)[3] + n + m; g_ssSink[16] = m; return true; }
// 0xC7F10: this=EAX, pivot=ECX, anchor=EDX (caller-pop), realigns.
void CFeTitleSprite::SetupFull(const CVec2 *anchor, const CVec2 *pivot)
{
    // esc421: the game's body is a leaf (heading.cpp); this form gives its this=EAX/pivot=ECX/anchor=EDX
    SS_NEED();
    CVec2 size(g_ssF[0], g_ssF[1]);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    pos = *anchor - *pivot * size;
    this->size = size;
    draw = 0;
}
CB3TitleScreenPage g_screen;
void CB3TitleScreenPage::Release() { g_ssClob(); }

extern "C" __declspec(dllexport) int HarnessEntry()
{
    CScreen *scr = &g_screen;
    scr->Update();
    PrepareTitleScreenPage(&g_screen);
    return XNetLinkTakePending(&g_xnetLink);
}
