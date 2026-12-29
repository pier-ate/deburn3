// 0x1BA310 CLobbyClient::RegisterAccount: this=ESI, account=EDI (both kept), calls out.
#include "frontend/online/nameentry.h"
#include "cg1/lobbyclient.h"
static void (*volatile g_facClob)();
static volatile int g_facSink[4];
void CLobbyClient::RegisterAccount(const SLobbyAccount *account)
{
    g_facClob();
    g_facSink[0] = account->m_contactMe;
    g_facClob();
    g_facSink[1] = account->m_shareInfo + m_loginState;
    g_facClob();
    g_facSink[2] = m_loginState + m_busy;
}
