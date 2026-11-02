// Stand-ins for the callees of COnlineScreen3ABF9C::Func_B0AC0 (0xB0AC0), p441_fe: the lobby rank
// requests, the buddy roster queries and the results-screen hook 0xB1A70 (this=EBX).
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "net/netsession_min.h"
#include "cg1/buddyclient.h"
#include "common/conv.h"

static void (*volatile g_bacClob)();
static volatile int g_bacSink[16];

// 0xB1A70 Func_B1A70 is now defined in src/frontend/online/C_vt_003ABF9C.cpp (callees: C_vt_003ABF9C.b1a70.cpp).
// 0x1BD150 CLobbyClient::RequestRankRange: this=ESI, five stack arguments, ret 0x14.
int CLobbyClient::RequestRankRange(int board, int column, int sort, int around, int count)
{
    CONV_STACK(board); CONV_STACK(column); CONV_STACK(sort); CONV_STACK(around); CONV_STACK(count);
    g_bacSink[2] = board + column + sort + around + count;
    g_bacClob();
    g_bacSink[3] = m_busy;
    return m_error;
}
// 0x1BD1D0 CLobbyClient::RequestRankTop: this=ESI, four stack arguments, ret 0x10.
int CLobbyClient::RequestRankTop(int board, int column, int sort, int count)
{
    CONV_STACK(board); CONV_STACK(column); CONV_STACK(sort); CONV_STACK(count);
    g_bacSink[4] = board + column + sort + count;
    g_bacClob();
    g_bacSink[5] = m_busy;
    return m_error;
}
// 0x1BD250 CLobbyClient::RequestRankUsers: this=ESI, numUsers=EDI, five stack arguments, ret 0x14.
int CLobbyClient::RequestRankUsers(int board, int column, int sort, int around, const void *users, int numUsers)
{
    CONV_STACK(board); CONV_STACK(column); CONV_STACK(sort); CONV_STACK(around); CONV_STACK(users);
    g_bacSink[6] = board + column + sort + around + (int)users;
    g_bacClob();
    g_bacSink[7] = numUsers;
    g_bacSink[8] = numUsers + m_busy;
    return m_error;
}
// 0x1BDC90 CBuddyClient::GetBuddyName: this=ECX, index=EAX, out on the stack, ret 4.
int CBuddyClient::GetBuddyName(int index, char *out)
{
    CONV_STACK(out);
    g_bacSink[9] = index;
    g_bacSink[12] = (int)this;
    out[0] = 0;
    return 0;
}
// 0x1BE360 CBuddyClient::IsPending: this=ECX, name=EAX, out=ESI (caller-pop).
int CBuddyClient::IsPending(const char *name, bool *out)
{
    // esc363: name before the call only + out before and after gives the game's ECX/EAX/ESI (SAME) but the
    // caller 0xB0AC0 got worse (137 -> 179: its own counter then left the stack slot the game keeps); the
    // game-shape body (m_118, out only after the call) put out on the stack (147). Kept the old form.
    g_bacSink[10] = (int)name << (int)this;
    g_bacClob();
    *out = name[0] != 0;
    g_bacSink[11] = (int)out;
    return 0;
}
