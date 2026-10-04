// Lobby error prompt shown by the online ranking/stat screens (src/online/statkeys.cpp).
#ifndef ONLINE_STATKEYS_H
#define ONLINE_STATKEYS_H

// 0xB4A90 (code on the stack, ret 4): closes the prompt bar if it is up, then shows the lobby
// error text of `code` (CNetSession::ErrorTextId) with prompt style 2.
void __stdcall ShowLobbyError(int code);

#endif
