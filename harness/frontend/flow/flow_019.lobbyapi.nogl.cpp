// Non-LTCG stand-ins of the EA lobby library calls of src/frontend/flow/flow_019.cpp (cdecl).
static void (*volatile g_lobbyClob)();
static const void *volatile g_lobbySink;
extern "C" void LobbyApiDestroySession(void *session) { g_lobbySink = session; g_lobbyClob(); }
extern "C" void LobbyApiLogout(void *lobby, int flags) { g_lobbySink = lobby; g_lobbySink = (void *)flags; g_lobbyClob(); }
