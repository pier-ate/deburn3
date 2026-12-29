// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/eventsetup.cpp.
#include "frontend/widgetmgr.h"
#include "core/rdataconst.h"
extern const float g_k398CC0 = 240.0f;
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "common/conv.h"
#include "common/xmmparam.h"
#include "common/pin.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "assets/events.h"
#include "frontend/fecommon.h"

static void (*volatile g_clob)();
static volatile int g_sk[16];
static volatile float g_skf[4];
static CVec2 *volatile g_al;
#define g_ssSink g_sk
#define g_ssClob g_clob
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_al = &al_v

static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
float g_feFadeDuration;  
CB3Game     g_game;
// esc567 (tools/escprune.py): &g_frontEndShared.m_phase no longer escaped: 0x8C920 579 -> 571, no MATCH lost
// (&g_textBank must stay: 0x8D330, 0x8D490, 0x8D590 lose their MATCH without it).
void *volatile g_escapeBF1C[] = { &g_textBank, (void *)krItemTextCentreX, g_widgetMgrStorage, &g_game, &g_sfx, &g_frontEndShared.m_result, &g_frontEndShared.m_pad };

// 0x8D020 (this on the stack, ret 4).
// 0x17790 MenuAccept: this=ESI, player=AL; 0x17810 MenuBack / 0x17850 MenuUp / 0x17890 MenuDown /
// 0x178D0 MenuLeft / 0x17910 MenuRight: this=EDX.
bool CInput::MenuAccept(char player)
{
    g_ssSink[10] = player;
    g_ssClob();
    acceptPad = (char)g_ssSink[11];
    g_ssSink[13] = (int)this + (int)pads[1].index;
    return g_ssSink[12] != 0;
}
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
bool CInput::MenuLeft(char player) { g_ssSink[16] = player; MenuSink(0, (int)this); return g_ssSink[21] != 0; }
bool CInput::MenuRight(char player) { g_ssSink[16] = player; MenuSink(1, (int)this); return g_ssSink[22] != 0; }
// 0x1582D0 GetEventTrack: two stack dwords (CgsID), cdecl, EDX:EAX.
CgsID GetEventTrack(CgsID event)
{
    CONV_STACK(event);
    g_ssSink[23] = (int)event;
    g_ssClob();
    return (CgsID)(unsigned)g_ssSink[24] | ((CgsID)(unsigned)g_ssSink[25] << 32);
}
// 0x141010 Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_sk[0] = (int)bank;
    g_clob();
    g_sk[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x141400 (this=EAX).
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
// Stand-ins for the callees of 0x8D020 (p383_fron).
#include "assets/idlist.h"
#include "../../../src/cg1/valuedb/cgsid.cpp"
#include "../../../src/assets/vehiclelist.cpp"
#include "frontend/randomunlock.h"
extern const int g_trackTextIds[36]; const int g_trackTextIds[36] = { 0x524, 0x525 };
void *volatile g_escape8D020[] = { &g_game.trackList };
const CgsID g_trackVariantsB[2] = { 3, 4 };
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < 2; i++) {
        if (g_trackVariantsB[i] == id)
            return i;
    }
    return -1;
}
// 0x9AC40 / 0x9ADB0 (CB3OnlineGameOptionsPageStorage, matched): returned in EDX:EAX.
static volatile CgsID g_pickSink;
CgsID PickRandomTrackB() { g_pickSink = g_sk[8]; g_clob(); return g_pickSink; }
CgsID __stdcall PickRandomTrackInRegion(int region) { CONV_STACK(region); g_pickSink = region; g_clob(); return g_pickSink; }
// 0x17BB0 CInput::GetPads: the real body (input/menuinput).
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (padAssigned[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (padAssigned[p])
            out[padOfPlayer[p]] = 0;
    }
}
// 0xF0D30: this=ESI, on=AL, item=EDI (both kept across calls).
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    char *p = (char *)this;
    g_sk[9] = on;
    g_clob();
    g_sk[10] = p[1] + p[2];
    g_clob();
    g_sk[11] = p[3] + item;
    g_clob();
    g_sk[12] = p[4] + item;
}
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    CONV_STACK(body);
    ALIGNED_FRAME();
    g_sk[3] = (int)header;
    g_sk[11] = header->numRows;
    g_skf[0] = centreX;
    XmmBusy1();
    g_skf[1] = centreX;
    g_sk[4] = (int)body + (int)this;
    g_clob();
    g_sk[5] = (int)this;
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    ALIGNED_FRAME();
    g_skf[2] = scale;
    XmmBusy5();
    g_skf[3] = scale;
    g_sk[6] = item + on;
    g_clob();
}

void CB3SingleEventGameOptionsPage::Release() {}
CB3SingleEventGameOptionsPage g_screen;

static __declspec(noinline) void CallerA(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowCrashMenu(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerD(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowBurningLapMenu(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerE(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowRaceMenu(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerB(CScreen *s) { ALIGNED_FRAME(); s->Update(); g_sk[14] = g_sk[15]; }
static __declspec(noinline) void CallerC(CScreen *s) { ALIGNED_FRAME(); s->Update(); g_sk[13] = g_sk[14]; }

extern "C" __declspec(dllexport) void HarnessEntry(unsigned short count)
{
    ALIGNED_FRAME();
    CScreen *s = &g_screen;
    CallerB(s);
    CallerC(s);
    s->Release();
    CallerA(count);
    CallerD(count);
    CallerE(count);
    g_screen.ShowCrashMenu(count);
    g_screen.Start(count);              // 0x8C920 (p560): this=ESI, mode=EAX
}
// ---- the driver of screens_031.cpp until q2x (tools/filemerge.py) ----

struct CScreenStub
{
    char  m_pad[0x1E8];
    CgsID m_id;                         // +0x1E8
};
CgsID g_picks[8];
int   g_numPicks;
