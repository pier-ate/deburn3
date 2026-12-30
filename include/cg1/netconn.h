// EA's online library (src/eaonline/, plain cdecl): the network connection manager (NetConn), the Xbox Live user list and
// the tagged-field readers, as called from the game's online code. Names follow DirtySock's public API where the
// selectors match ('conn', 'addr'); the user-list names are ours.
#ifndef CG1_NETCONN_H
#define CG1_NETCONN_H

// NetConnStatus() selectors.
enum
{
    NETCONN_CONN = 'conn',              // connection state; '-' in the top byte = failed
    NETCONN_ADDR = 'addr',              // local address, host order
};

struct XlUserRefT;

extern "C" {
void         NetConnStartup(const char *params);                      // 0x2151D0
void         NetConnClose();                                     // 0x215530
int          NetConnStatus(int selector, void *buf, int size);        // 0x2155A0
void         NetConnShutdown(int flags);                              // 0x215790
void         NetConnIdle();                                           // 0x2159B0
const char  *SocketInAddrGetText(unsigned addr);                      // 0x214C50

// The signed-in Xbox Live users, read as tagged records (NUMUSR, USRPTR, GAMERTAG).
XlUserRefT  *XlUserCreate(const char *messages);                      // 0x210940 its table of messages for failures (XlUserDefaultConfig), not a text
void         XlUserDestroy(XlUserRefT *ref);                          // 0x2109B0
const char  *XlUserStatus(XlUserRefT *ref, int state);             // 0x2109F0
int          XlUserGetError(XlUserRefT *ref, int state);              // 0x210C60 4 when `state` is not the current one
void         XlUserSetState(XlUserRefT *ref, int state);              // 0x210C80
int          XlUserGetState(XlUserRefT *ref);                         // 0x210CB0
int          XlUserGetMessage(XlUserRefT *ref, int state);             // 0x210BB0 address of the message for a failure, and drops the error
int          XlUserMessageIndex(XlUserRefT *ref, int value);             // 0x210C40 the number of such a message (`value`) in the table
int          XlUserAnswer(XlUserRefT *ref, int state, const char *record);   // 0x210A80 what was chosen: the account, or its pass code
int          XlUserGetAcceptedInvite(char *buf, int size);            // 0x210D80 1 = there is one, 0 = none, else an error; buf: the state text of the friend who invited

const char  *TagFieldFind(const char *record, const char *tag);       // 0x2134B0
int          TagFieldGetNumber(const char *field, int def);           // 0x213DA0
int          TagFieldGetString(const char *field, char *buf, int size, const char *def); // 0x214040
}

#endif
