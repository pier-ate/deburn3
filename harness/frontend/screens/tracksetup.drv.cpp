// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/tracksetup.cpp: the option-menu builder 0x8F580's
// call sites of the two initialisers.
#include "frontend/menuoption.h"
#include "core/rdataconst.h"
extern const float g_k398CC0 = 240.0f;      // (q37x: no longer defined in tracksetup.cpp)
#include "core/textbank.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "game/savegame.h"
#define SS_GLOBALS
#define SS_PLAY
#define SS_FADE
#define SS_OPEN
#define SS_REFRESH
#define SS_D4700
#include "frontend/flowviews.h"
#include "screen_standins.h"

// Real callees: CgsIDToString 0x1AECC0 (valuedb/cgsid), CIdList::IsFlagged/Find 0x1575A0/0x1575F0 (assets_007).
#include "../../../src/cg1/valuedb/cgsid.cpp"
#include "../../../src/assets/vehiclelist.cpp"
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };  // 0x00572104
const CgsID g_trackVariants[kNumTrackVariants] = { 3, 4 };
// The real FindTrackIndex (0x158640, camera/tracklookup): cdecl with the id on the stack.
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < kNumTrackVariants; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}
extern const int g_trackTextIds[36]; extern const int g_trackTextIds[];
// 0x1BCC0 SProfileRecord::IsTrackOpen: the real body (profile/profile).
bool SProfileRecord::IsTrackOpen(CgsID id)
{
    if (g_game.trackList.Find(id) < 0)
        return false;
    int t = FindTrackIndex(id);
    if (t == -1)
        return true;
    return g_calculatedData.m_trackOpen[t];
}
struct SProfileRecord *g_profile;       // 0x44CFBC
void *volatile g_escape0F8[] = { &g_profile, &g_textBank, &g_game.trackList, &g_feRandom, (void *)krItemTextCentreX };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_ssSink[3] = style;
    g_ssSink[4] = (int)this;
    g_ssClob();
    g_ssSink[5] = (int)text;
    return true;
}
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    ALIGN_NEED();
    CONV_STACK(body);
    g_ssSink[6] = (int)header;
    g_ssSink[11] = header->numRows;
    g_ssF[0] = centreX;
    XmmBusy1();
    g_ssF[1] = centreX;
    g_ssSink[7] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[8] = (int)this;
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    g_ssF[2] = scale;
    XmmBusy5();
    g_ssF[3] = scale;
    g_ssSink[9] = item + on;
    g_ssClob();
}

extern const int g_choices[12];
const int g_choices[12] = { 0x3FF, 0x400 };
COptionRange g_range;
COption g_items[8];

// Stand-ins for the callees of 0x79360 (p355_fron). 0x17790 CInput::MenuAccept: this=ESI (kept),
// player=AL; 0x17810.. MenuBack/Up/Down/Left/Right: this=EDX through a pinned __fastcall sink.
#include "frontend/online/lobbypage.h"
void *volatile g_escape79360[] = { g_pads };
static volatile int g_inSink[16];
bool CInput::MenuAccept(char player)
{
    g_inSink[0] = player;
    g_ssClob();
    acceptPad = (char)g_inSink[1];
    g_inSink[2] = (int)this + (int)pads[1].index;
    return g_inSink[3] != 0;
}
static void __fastcall MenuSink(int a, int b) { g_inSink[4] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_inSink[5] = player; MenuSink(6, (int)this); return g_inSink[6] != 0; }
bool CInput::MenuUp(char player) { g_inSink[5] = player; MenuSink(2, (int)this); return g_inSink[7] != 0; }
bool CInput::MenuDown(char player) { g_inSink[5] = player; MenuSink(3, (int)this); return g_inSink[8] != 0; }
bool CInput::MenuLeft(char player) { g_inSink[5] = player; MenuSink(0, (int)this); return g_inSink[9] != 0; }
bool CInput::MenuRight(char player) { g_inSink[5] = player; MenuSink(1, (int)this); return g_inSink[10] != 0; }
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
    g_ssSink[10] = on;
    g_ssClob();
    g_ssSink[12] = p[1] + p[2];
    g_ssClob();
    g_ssSink[13] = p[3] + item;
    g_ssClob();
    g_ssSink[14] = p[4] + item;
}
// 0x141400 (this=EAX).
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
// 0x1582D0 (CgsID on the stack, cdecl): outside this TU.
static volatile CgsID g_evTrackSink;
CgsID GetEventTrack(CgsID event) { g_evTrackSink = event; g_ssClob(); return g_evTrackSink; }
PIN_FUNC(GetEventTrack);

void CB3MultiplayerGameOptionsPage::Release() {}
CB3MultiplayerGameOptionsPage g_s0F8;
CgsID PickRandomTrackA();
CgsID __stdcall PickRandomTrackAInRegion(int region);

CgsID g_pickOut;
void *volatile g_escape78DD0[] = { (void *)g_crashEventIds };
// Front-end screen state every screen's Open writes (0x557A70 current screen, 0x55927F, 0x557A5C timer, 0x557A64
// phase): escaped so 0x78DD0 keeps its stores (esc251, as decompdecomp's driver).
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escapeFeCurrent[] = { &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_screen };
// 0x8D630 PickRandomCrashEvent: no arguments, u64 in EDX:EAX.
static volatile CgsID g_unlockSink;
CgsID PickRandomCrashEvent() { g_ssClob(); return g_unlockSink; }
// 0x78DD0 (caller 0x6C8B0): this=EBX, mode=EAX; a plain helper keeps HarnessEntry unaligned.
static __declspec(noinline) void CallSetup78DD0(int mode)
{
    g_screenMgr.m_multiplayerGameOptions.Prepare(mode);
}
extern "C" __declspec(dllexport) void HarnessEntry(unsigned short count)
{
    CallSetup78DD0(count);
    g_s0F8.ShowMenuThreeRows(count);
    g_s0F8.ShowMenuTwoRows(count);
    g_s0F8.ShowMenuOneRow(0);
    g_pickOut = PickRandomTrackA();
    g_pickOut = PickRandomTrackAInRegion(g_s0F8.m_state);
    g_s0F8.Update();
    g_items[0].InitChoice(0x3DB, g_choices, 12, 0, 0);
    g_items[1].InitRange(&g_range, 0x3DC, 0, 0);
    g_items[2].InitChoice(0x3DE, g_choices, 2, 0, 0);
    g_items[3].InitRange(&g_range, 0x3DD, 0, 0);
    // Flow states 0x69FF0 / 0x6C720: edx = the menu screen.
    g_screenMgr.m_genericVSelect.Reset();
    g_screenMgr.m_multiplayerModeSelect.Reset();
}
