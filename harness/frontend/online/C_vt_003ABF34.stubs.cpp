// Stand-ins for callees of src/frontend/online/C_vt_003ABF34.cpp.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_f34Clob)();
static volatile int g_f34Sink[16];
static void *volatile g_f34Esc2[8];

#include "core/vec4.h"
static CVec2 *volatile g_f34Aligned;
// 0x9FC20 ShowRows: this=ESI (kept), calls out; it holds an 8-aligned local (CVec2), so LTCG keeps
// its callers' stacks aligned (the dead `push ecx` slot; wave3-frontend-2 rule 4).
void COnlineScreen3ABF34::ShowRows()
{
    CVec2 v(1.0f, 2.0f);
    g_f34Aligned = &v;
    g_f34Clob();
    g_f34Sink[0] = m_state;
    g_f34Sink[1] = m_top;
}
// 0xA01F0 Func_A01F0: this=EAX, calls out.
void COnlineScreen3ABF34::Func_A01F0()
{
    CVec2 v(1.0f, 2.0f);
    g_f34Aligned = &v;
    char *data = (char *)this;
    data[0] = 0;
    data[1] = 0;
    g_f34Clob();
}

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
// 0xC1ED0 C_vt_003AB540::Func_C1ED0: this and tag on the stack, text=EDX, ret 8.
void C_vt_003AB540::Func_C1ED0(const unsigned short *text, const char *tag)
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

// 0x1BC710 CLobbyClient::GetGameInfo: this=ECX, out on the stack, ret 4; fills the record.
void CLobbyClient::GetGameInfo(SLobbyGameInfo *out)
{
    CONV_STACK(out);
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
// 0x1575A0 CIdList::IsEnabled: the real body.
bool CIdList::IsEnabled(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return enabled[i] != 0;
    }
    return true;
}
CIdList g_trackList;
CgsID g_tourEvent, g_tourTrack;
int   g_fe_463B00, g_fe_4D4B34;
bool  g_fe_463C65;

// Widget methods (this=ECX unless noted; each calls out so the scratch registers are clobbered).
struct F34Pinned { void Touch(); };
void F34Pinned::Touch() { g_f34Sink[6] = (int)this; g_f34Clob(); }
// Pinned (address taken): the widget methods below are thiscall with this=ECX, like the game's.
typedef void (F34Pinned::*PFN_F34Touch)();
PFN_F34Touch volatile g_f34PinTouch = &F34Pinned::Touch;
// 0xCED80 C_vt_003AB5A8::Func_CED80: this, a and b on the stack, flag=AL, ret 0xC.
void C_vt_003AB5A8::Func_CED80(unsigned char flag, int a, int b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_f34Sink[7] = flag;
    g_f34Clob();
    g_f34Sink[8] = a + b;
}
// 0xF1DB0 C_vt_003AB558::Func_F1DB0 and 0xE2CE0 C_vt_003AB5D8::Release: this=ECX.
void C_vt_003AB558::Release() { ((F34Pinned *)this)->Touch(); g_f34Sink[9] = 1; }
void C_vt_003AB5D8::Release() { ((F34Pinned *)this)->Touch(); g_f34Sink[10] = 1; }
void C_vt_003AB5D8::Slot0(int arg) {}
// 0xED140 C_vt_003AB4A8::Func_ED140.
void C_vt_003AB4A8::Func_ED140() { ((F34Pinned *)this)->Touch(); g_f34Sink[11] = 1; }

// 0xA3460 RebuildList: this=EAX, calls out.
void COnlineScreen3ABF34::RebuildList()
{
    char *data = (char *)this;
    data[2] = 0;
    g_f34Clob();
    g_f34Sink[12] = 1;
}
// 0x9FE30 Func_9FE30: this=EAX, calls out.
void COnlineScreen3ABF34::Func_9FE30()
{
    char *data = (char *)this;
    data[3] = 0;
    g_f34Clob();
    g_f34Sink[13] = 1;
}

#include "gamemodes/modec.h"
CPlayerKey g_localPlayerKey;
void *volatile g_f34KeyEsc = &g_localPlayerKey;

#include "audio/sfxplayer.h"
#include "frontend/online/onlinefe.h"
// 0x141400 CSfxPlayer::Func_141400: this=EAX, calls out.
void CSfxPlayer::Func_141400() { g_f34Sink[14] = (int)this; g_f34Clob(); }
bool g_fe_55494A;
void *volatile g_f34Esc55494A = &g_fe_55494A;
