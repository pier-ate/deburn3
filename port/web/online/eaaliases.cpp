// deburn3 web build: port/online/eagaps.cpp's `/alternatename` aliases (MSVC linker only) as forwarding functions.
// src/ names some addresses twice; wasm-ld has no aliases, and a WebAssembly function has one signature, so each
// alias is defined with the signature of its main caller (a caller that declares another one gets wasm-ld's
// trapping stub; all of them are online code, which the web build does not reach: docs/research/pc-port-web.md).
#include <windows.h>

struct CNetSession;
class CLobbyClient;

extern "C" {
unsigned int PortEaTick(void);    // port/online/eagaps.cpp (GetTickCount)
void LobbyApiGameDecode(void *pRoom, const char *pRecord);

// 0x243210 (KeTickCount) under two names (p4x: src/ has one name per function for the others now)
unsigned int NetTick(void) { return PortEaTick(); }
int CrtGetTickCount(void) { return (int)PortEaTick(); }
void LobbyApiSetPlayInfo(char *info, const char *record) { LobbyApiGameDecode(info, record); }          // 0x216810

// the kernel imports (eagaps.cpp's __imp_ pointers)
void __stdcall RtlEnterCriticalSection(void *cs) { EnterCriticalSection((CRITICAL_SECTION *)cs); }
void __stdcall RtlLeaveCriticalSection(void *cs) { LeaveCriticalSection((CRITICAL_SECTION *)cs); }
void __stdcall RtlInitializeCriticalSection(void *cs) { InitializeCriticalSection((CRITICAL_SECTION *)cs); }
long __stdcall KeWaitForSingleObject(void *, int, int, unsigned char, void *) { return 0; }
}

// 0xFD710 / 0xFD720 / 0x1BA500: the session's lobby callbacks are netsession.cpp's / the login callback
bool PlayerListChangedCallback(void *unused, CNetSession *session);
bool LeftGameCallback(int value, CNetSession *session);
void LobbyLoginCallback(int a, int b, int status, CLobbyClient *client);
void NetSessionLobbyCallbackA(void *session) { PlayerListChangedCallback(0, (CNetSession *)session); }
void NetSessionLobbyCallbackB(void *session) { LeftGameCallback((int)(size_t)session, 0); }
void LobbyStateCallback(int a, int b, int status, CLobbyClient *client) { LobbyLoginCallback(a, b, status, client); }
