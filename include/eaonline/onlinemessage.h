// EA online SDK: the text of the dialogs for sign-in and lobby errors. Two tables, given to XlUserCreate and LobbySessionCreate.
#ifndef EAONLINE_ONLINEMESSAGE_H
#define EAONLINE_ONLINEMESSAGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OnlineMessageT       // 16 bytes
{
    int iChoices;               // 1 or 2 answers (2: "Cannot Connect", "Update Required", "New Message", "Account Error")
    const char *pTitle;
    const char *pText;
    const char *pHint;          // the second sentence, "" = none
} OnlineMessageT;

// By the reason XlUserGetMessage finds: the NetConn status '-svc' '-upd' '-bsy' '-act' '-msg' '-inv' '-pin' '-dup';
// [8] for every other failure ('-lst', '-gat', ..) and when the accounts cannot be read.
extern const OnlineMessageT XlUserDefaultConfig[9];     // 0x36EEE8
// The lobby's own errors; the session keeps the pointer (LobbySessionT +0x08), nothing in the game reads it back.
extern const OnlineMessageT LobbySessionMessages[14];   // 0x36F228

#ifdef __cplusplus
}
#endif

#endif
