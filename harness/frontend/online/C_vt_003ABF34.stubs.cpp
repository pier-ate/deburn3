// Stand-ins for callees of src/frontend/online/C_vt_003ABF34.cpp.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_f34Clob)();
static volatile int g_f34Sink[16];
static void *volatile g_f34Esc2[8];

#include "core/vec4.h"
static CVec2 *volatile g_f34Aligned;
// (0x9FC20 ShowRows is now the real body in src.)
// 0x1B8650 CNetSession::FindPlayerSlot: this=ECX, id=EDI; the real body (a leaf).
int CNetSession::FindPlayerSlot(int id)
{
    if (id == m_localPlayerId) {
        for (int i = 0; i < m_numPlayers; i++)
            if (m_players[i] == 0)
                return i;
        return -1;
    }
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return i;
    return -1;
}

// A pinned __fastcall: passing a value as the second argument homes it in EDX at entry.
void __fastcall F34Fast(int a, const void *b) { g_f34Esc2[2] = (void *)b; g_f34Sink[3] = a; g_f34Clob(); }
PIN_FUNC(F34Fast);
// 0xC1ED0 CB3ChatDisplayComponent::Func_C1ED0: this and tag on the stack, text=EDX, ret 8.
void CB3ChatDisplayComponent::Func_C1ED0(const unsigned short *text, const char *tag)
{
    CONV_STACK_THIS();
    CONV_STACK(tag);
    F34Fast(0, text);
    g_f34Esc2[1] = (void *)tag;
}

// 0x216460 (EA lobby library, cdecl, outside LTCG).
extern "C" LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag)
{
    g_f34Esc2[3] = lobby;
    g_f34Sink[4] = tag;
    g_f34Clob();
    return (LobbyInfoT *)g_f34Esc2[4];
}
PIN_FUNC(LobbyApiGetInfo);
// 0x1BB530 CLobbyClient::GetPlayerPing: this=EDI (kept), name and out on the stack, ret 8; calls out.
bool CLobbyClient::GetPlayerPing(const char *name, int *out)
{
    CONV_STACK(name);
    CONV_STACK(out);
    char *p = (char *)this;
    g_f34Clob();
    for (int i = 0; i < 4; i++) {
        g_f34Clob();
        g_f34Sink[5] += p[i];
    }
    g_f34Esc2[5] = (void *)name;
    *out = p[5];
    return p[6] != 0;
}

// 0x1BC710 CLobbyClient::GetGameInfo: this=ECX, out on the stack, ret 4 (pinned through its address); fills the record.
// k1o: no CONV_STACK(out): it makes the caller's record escape, which the game's body does not (0xA3D80).
void CLobbyClient::GetGameInfo(SLobbyGameInfo *out)
{
    char *p = (char *)this;
    out->m_name = p + 4;
    out->m_owner = p + 0x368;
    out->m_trackLo = p[8];
    out->m_trackHi = p[9];
    out->m_eventLo = p[10];
    out->m_eventHi = p[11];
    out->m_mode = p[12];
    out->m_ranked = p[13];
    out->m_1f = p[14];
    g_f34Clob();
}
typedef void (CLobbyClient::*PFN_F34Info)(SLobbyGameInfo *);
PFN_F34Info volatile g_f34PinInfo = &CLobbyClient::GetGameInfo;
// 0x1575A0 CIdList::IsEnabled: the real body.
bool CIdList::IsEnabled(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return enabled[i] != 0;
    }
    return true;
}
CgsID g_tourEvent, g_tourTrack;
int   g_fe_463B00, g_fe_4D4B34;
extern bool g_fe_463C65;

// Widget methods (this=ECX unless noted; each calls out so the scratch registers are clobbered).
struct F34Pinned { void Touch(); };
void F34Pinned::Touch() { g_f34Sink[6] = (int)this; g_f34Clob(); }
// Pinned (address taken): the widget methods below are thiscall with this=ECX, like the game's.
typedef void (F34Pinned::*PFN_F34Touch)();
PFN_F34Touch volatile g_f34PinTouch = &F34Pinned::Touch;
// 0xCED80 CB3OnScreenKeyboardComponent::Func_CED80: this, a and b on the stack, flag=AL, ret 0xC.
void CB3OnScreenKeyboardComponent::Func_CED80B(unsigned char flag, bool a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_f34Sink[7] = flag;
    g_f34Clob();
    g_f34Sink[8] = a + b;
}
// 0xF1DB0 CB3VSelectComponent::Func_F1DB0 and 0xE2CE0 C_vt_003AB5D8::Release: this=ECX.
void CB3VSelectComponent::Release() { ((F34Pinned *)this)->Touch(); g_f34Sink[9] = 1; }
void C_vt_003AB5D8::Release() { ((F34Pinned *)this)->Touch(); g_f34Sink[10] = 1; }
void C_vt_003AB5D8::Slot0(int arg) {}
// 0xED140 CB3TableComponent::Func_ED140.
void CB3TableComponent::Func_ED140() { ((F34Pinned *)this)->Touch(); g_f34Sink[11] = 1; }

// (0xA3460 RebuildList is now the real body in src.)

#include "gamemodes/modec.h"
CPlayerKey g_localPlayerKey;
void *volatile g_f34KeyEsc = &g_localPlayerKey;

#include "audio/sfxplayer.h"
#include "frontend/online/onlinefe.h"
// 0x141400 CSfxPlayer::Func_141400: this=EAX, calls out.
void CSfxPlayer::Func_141400() { g_f34Sink[14] = (int)this; g_f34Clob(); }
void *volatile g_f34Esc55494A = &g_widgetMgr.m_w4A10.m_active;
