// The message box for a failed lobby request (src/online/lobbyerrorbox.cpp), used by the screen that sends the results.
#ifndef ONLINE_LOBBYERRORBOX_H
#define ONLINE_LOBBYERRORBOX_H

// 0xB4A90 (code on the stack, ret 4): closes the message box if one is up, then shows the text of the error `code`
// (CNetSession::ErrorTextId) in one with "OK".
void __stdcall ShowLobbyError(int code);

#endif
