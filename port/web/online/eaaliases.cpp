// deburn3 web build: port/online/eagaps.cpp's `/alternatename` aliases (MSVC linker only) as forwarding functions.
// src/ names some addresses twice; wasm-ld has no aliases, and a WebAssembly function has one signature, so each
// alias is defined with the signature of its main caller (a caller that declares another one gets wasm-ld's
// trapping stub; all of them are online code, which the web build does not reach: docs/research/pc-port-web.md).
#include <windows.h>

struct CNetSession;
class CLobbyClient;

extern "C" {
unsigned int PortEaTick(void);    // port/online/eagaps.cpp (GetTickCount)
void LobbyApiRoomDecode(void *pRoom, const char *pRecord);
int TagFieldSetMulti(char *pRecord, int iLength, const char *pFields);
int EaDnsGetResult(void *pList, void *pBuf, int *pLen, void *pInfo);
int EaDnsAddUser(void *pList, const unsigned char *pHex, const char *pName, int iNameLen);
int EaSecPayloadLen(const void *pSec, int iLen);
int BuddyHexParse(long long *pValue, unsigned int uLength, const unsigned char *pText);
unsigned int BuddyLocalIp(void);
int BuddyXboxControl(int iTag, int iA, int iB, int iC);

// 0x243210 (KeTickCount) under four names
unsigned int NetConnElapsed(void) { return PortEaTick(); }
int ProtoAriesTick(void *) { return (int)PortEaTick(); }
unsigned int EaRand(void) { return PortEaTick(); }
int EaFn1D2238(void) { return (int)PortEaTick(); }
void LobbyApiSetPlayInfo(char *info, const char *record) { LobbyApiRoomDecode(info, record); }          // 0x216810
int TagFieldMerge(char *r, int n, const char *f) { return TagFieldSetMulti(r, n, f); }                 // 0x213D40
int EaDnsPoll(void *h, char *name, int *len, void *res) { return EaDnsGetResult(h, name, len, res); }  // 0x2268C0
int EaDnsQuery(void *h, const char *name, char *text, int flag)                                        // 0x226860
{
    return EaDnsAddUser(h, (const unsigned char *)name, text, flag);
}
int EaSecFn226430(void *c, int n) { return EaSecPayloadLen(c, n); }                                     // 0x226430
void SocketFn_2206A0(void *dst, int size, int value)                                                    // 0x2206A0
{
    BuddyHexParse((long long *)dst, (unsigned)size, (const unsigned char *)(size_t)value);
}
int NetConnAddrStatus(void) { return (int)BuddyLocalIp(); }                                             // 0x221290
void NetConnControl(unsigned int sel, int v, void *buf, int size)                                       // 0x220F90
{
    BuddyXboxControl((int)sel, v, (int)(size_t)buf, size);
}

// the kernel imports (eagaps.cpp's __imp_ pointers)
void __stdcall RtlEnterCriticalSection(void *cs) { EnterCriticalSection((CRITICAL_SECTION *)cs); }
void __stdcall RtlLeaveCriticalSection(void *cs) { LeaveCriticalSection((CRITICAL_SECTION *)cs); }
void __stdcall RtlInitializeCriticalSection(void *cs) { InitializeCriticalSection((CRITICAL_SECTION *)cs); }
long __stdcall KeWaitForSingleObject(void *, int, int, unsigned char, void *) { return 0; }
}

// 0xFD710 / 0xFD720 / 0x1BA500: the session's lobby callbacks are netsession.cpp's / the login callback
bool Func_FD710(void *unused, CNetSession *session);
bool NotifyLobbyEvent(int value, CNetSession *session);
void LobbyLoginCallback(int a, int b, int status, CLobbyClient *client);
void NetSessionLobbyCallbackA(void *session) { Func_FD710(0, (CNetSession *)session); }
void NetSessionLobbyCallbackB(void *session) { NotifyLobbyEvent((int)(size_t)session, 0); }
void LobbyStateCallback(int a, int b, int status, CLobbyClient *client) { LobbyLoginCallback(a, b, status, client); }
