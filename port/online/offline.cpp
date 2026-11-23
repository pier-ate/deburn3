// PC port: the online layers offline (docs/research/pc-port.md "Workstreams" 6): the Xbox voice wrapper, XONLINE /
// XNET and the EA online SDK (Lobby / Buddy / Rank / Tag / XlUser) as stubs that report "not signed in, no
// network". Each stub names the XBE function it stands for.

// The voice wrapper's configuration (three words the game passes at start-up: a codec word, 0x12, 0x1A); the
// voice library itself is not ported.
extern int s_xvoiceCfgA;   // PORT 0x0041D298
extern int s_xvoiceCfgB;   // PORT 0x0041D28C
extern int s_xvoiceCfgC;   // PORT 0x0041D290

// ---- the EA online SDK's connection manager and Xbox Live user list (include/cg1/netconn.h), offline ----
struct XlUserRefT;
static int s_xlUser;   // the handle XlUserCreate gives out

extern "C" {
// PORT 0x002151D0 NetConnStartup
void NetConnStartup(const char *) {}
// PORT 0x00215530 NetConnDisconnect
void NetConnDisconnect() {}
// PORT 0x002155A0 NetConnStatus: 'conn' = '-off' (the '-' top byte means failed), everything else 0
int NetConnStatus(int selector, void *, int)
{
    return selector == 'conn' ? '-off' : 0;
}
// PORT 0x00215790 NetConnShutdown
void NetConnShutdown(int) {}
// PORT 0x002159B0 NetConnIdle
void NetConnIdle() {}
// PORT 0x00214C50 SocketInAddrGetText
const char *SocketInAddrGetText(unsigned) { return "0.0.0.0"; }
// PORT 0x00210940 XlUserCreate
XlUserRefT *XlUserCreate(const char *) { return (XlUserRefT *)&s_xlUser; }
// PORT 0x002109B0 XlUserDestroy
void XlUserDestroy(XlUserRefT *) {}
// PORT 0x002109F0 XlUserGetRecord: no records
const char *XlUserGetRecord(XlUserRefT *, int) { return 0; }
// PORT 0x00210C60 XlUserGetError: 3 = failed (CXNetLink::Connect reports the link as failed)
int XlUserGetError(XlUserRefT *, int) { return 3; }
// PORT 0x00210C80 XlUserSetState
void XlUserSetState(XlUserRefT *, int) {}
// PORT 0x00210CB0 XlUserGetState: 1 = finished (with the error above)
int XlUserGetState(XlUserRefT *) { return 1; }
// PORT 0x00210BB0 XlUserFn_210BB0
int XlUserFn_210BB0(XlUserRefT *, int) { return 0; }
// PORT 0x00210C40 XlUserFn_210C40
int XlUserFn_210C40(XlUserRefT *, int) { return 3; }
// PORT 0x00210A80 XlUserFn_210A80
int XlUserFn_210A80(XlUserRefT *, int, const char *) { return 0; }
// PORT 0x00210D80 XlUserGetLanguage: none
int XlUserGetLanguage(char *buf, int size)
{
    if (buf && size > 0)
        buf[0] = 0;
    return 0;
}
// PORT 0x002134B0 TagFieldFind
const char *TagFieldFind(const char *, const char *) { return 0; }
// PORT 0x00213DA0 TagFieldGetNumber
int TagFieldGetNumber(const char *, int def) { return def; }
// PORT 0x00214040 TagFieldGetString
int TagFieldGetString(const char *, char *buf, int size, const char *def)
{
    if (buf && size > 0) {
        int i = 0;
        for (; def && def[i] && i < size - 1; i++)
            buf[i] = def[i];
        buf[i] = 0;
    }
    return 0;
}
}

// PORT 0x002423E0 XVoiceFunc_2423E0
extern "C" void XVoiceFunc_2423E0(int a, int b, int c)
{
    s_xvoiceCfgA = a;
    s_xvoiceCfgB = b;
    s_xvoiceCfgC = c;
}
