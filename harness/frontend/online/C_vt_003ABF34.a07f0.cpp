// Stand-ins for the callees of 0xA07F0 UpdateNormalPageMode (p410_fron): the lobby's game-parameter accessors.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_a07Clob)();
static void *volatile g_a07Esc[4];
struct A07Pinned { void Touch(); };
void A07Pinned::Touch() { g_a07Clob(); }
typedef void (A07Pinned::*PFN_A07Touch)();
PFN_A07Touch volatile g_a07PinTouch = &A07Pinned::Touch;

// 0x1BC640 CLobbyClient::GetGameParams: this=ECX, out on the stack, ret 4; fills the record.
int CLobbyClient::GetGameParams(SLobbyGameParams *out)
{
    CONV_STACK(out);
    ((A07Pinned *)this)->Touch();
    out->m_userId = 1;
    out->m_08 = 0;
    g_a07Esc[0] = out;
    g_a07Esc[2] = this;
    return 0;
}
// 0x1BC3A0 CLobbyClient::SetGameParams: this=ECX, params on the stack, ret 4.
void CLobbyClient::SetGameParams(const SLobbyGameParams *params)
{
    CONV_STACK(params);
    ((A07Pinned *)this)->Touch();
    g_a07Esc[1] = (void *)params;
    g_a07Esc[3] = this;
}
// Pin the standard thiscall (this=ECX, ret 4) the game's callers use.
typedef int (CLobbyClient::*PFN_A07Get)(SLobbyGameParams *);
typedef void (CLobbyClient::*PFN_A07Set)(const SLobbyGameParams *);
PIN_METHOD(CLobbyClient, GetGameParams, PFN_A07Get);
PIN_METHOD(CLobbyClient, SetGameParams, PFN_A07Set);
