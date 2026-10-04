// EA online library (non-LTCG code at 0x210000-0x221000, plain cdecl): the network connection
// manager (NetConn), the Xbox Live user list and the tagged-field readers, as called from the
// game's online code in cg1. Names follow DirtySock's public API where the selectors match
// ('conn', 'addr'); the user-list names are placeholders (wave3-cg1.md).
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
void         NetConnDisconnect();                                     // 0x215530
int          NetConnStatus(int selector, void *buf, int size);        // 0x2155A0
void         NetConnShutdown(int flags);                              // 0x215790
void         NetConnIdle();                                           // 0x2159B0
const char  *SocketInAddrGetText(unsigned addr);                      // 0x214C50

// The signed-in Xbox Live users, read as tagged records (NUMUSR, USRPTR, GAMERTAG).
XlUserRefT  *XlUserCreate(const char *params);                        // 0x210940
void         XlUserDestroy(XlUserRefT *ref);                          // 0x2109B0
const char  *XlUserGetRecord(XlUserRefT *ref, int state);             // 0x2109F0
int          XlUserGetError(XlUserRefT *ref, int state);              // 0x210C60
void         XlUserSetState(XlUserRefT *ref, int state);              // 0x210C80
int          XlUserGetState(XlUserRefT *ref);                         // 0x210CB0
int          XlUserFn_210BB0(XlUserRefT *ref, int state);             // 0x210BB0 (placeholder name; p52_hot)
int          XlUserFn_210C40(XlUserRefT *ref, int value);             // 0x210C40 (placeholder name; p52_hot: returns the error kind)
int          XlUserFn_210A80(XlUserRefT *ref, int state, const char *record);   // 0x210A80 (placeholder name; p102: sets the user's record)
int          XlUserGetLanguage(char *buf, int size);                  // 0x210D80

const char  *TagFieldFind(const char *record, const char *tag);       // 0x2134B0
int          TagFieldGetNumber(const char *field, int def);           // 0x213DA0
int          TagFieldGetString(const char *field, char *buf, int size, const char *def); // 0x214040
}

#endif
