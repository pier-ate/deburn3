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
// PORT 0x00215530 NetConnClose
void NetConnClose() {}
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
// PORT 0x002109F0 XlUserStatus: no records
const char *XlUserStatus(XlUserRefT *, int) { return 0; }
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

// ---- agent 31: what XBOX LIVE on the main menu reaches with no network (the original in xemu: SELECT GAMERTAG with
// only CREATE NEW ACCOUNT). COnlineScreen3ABE34::Func_B44D0 0xB44D0 opens the lobby client (CLobbyClient::Func_1B9480
// 0x1B9480: a tagged start-up record, LobbyApiCreate, four handlers, five lists, a tracker) whatever the link did,
// then lists the signed-in users. Offline: a lobby that never connects; handles are zeroed blocks (callers read list
// counts at +0x14), every query answers "nothing". ----
struct LobbyApiRefT;
typedef void (*LobbyCallbackT)(LobbyApiRefT *lobby, int event, void *user);
static int s_lobbyBlock[0x100];           // the lobby handle
static int s_lobbyObjs[8][0x40];          // lists / tracker handles (zeroed: count +0x14 = 0)
static int s_lobbyNext;

static void *LobbyNewObj()
{
    int *p = s_lobbyObjs[s_lobbyNext++ & 7];
    for (int i = 0; i < 0x40; i++)
        p[i] = 0;
    return p;
}

// "TAG=value " appended to a record (the format matters only to a server; offline nothing reads it back)
static int TagAppend(char *buf, int size, const char *tag, const char *value)
{
    if (!buf || size <= 0)
        return -1;
    int n = 0;
    while (n < size && buf[n])
        n++;
    if (n >= size)
        return -1;
    const char *parts[3] = {tag ? tag : "", "=", value ? value : ""};
    for (int k = 0; k < 3; k++)
        for (const char *s = parts[k]; *s && n < size - 2; s++)
            buf[n++] = *s;
    buf[n++] = ' ';
    buf[n] = 0;
    return n;
}

extern "C" {
// PORT 0x00213970 TagFieldSetString
int TagFieldSetString(char *buf, int size, const char *tag, const char *value) { return TagAppend(buf, size, tag, value); }
// PORT 0x00213630 TagFieldSetNumber
int TagFieldSetNumber(char *buf, int size, const char *tag, int value)
{
    char t[16];
    int i = 15;
    unsigned v = value < 0 ? 0u - (unsigned)value : (unsigned)value;
    t[i] = 0;
    do { t[--i] = (char)('0' + v % 10); v /= 10; } while (v && i > 1);
    if (value < 0)
        t[--i] = '-';
    return TagAppend(buf, size, tag, t + i);
}
static int TagHex(char *buf, int size, const char *tag, unsigned value)
{
    char t[12];
    int i = 11;
    t[i] = 0;
    do { t[--i] = "0123456789abcdef"[value & 15]; value >>= 4; } while (value && i > 1);
    return TagAppend(buf, size, tag, t + i);
}
// PORT 0x00213C50 TagFieldSetDate
int TagFieldSetDate(char *buf, int size, const char *tag, unsigned value) { return TagHex(buf, size, tag, value); }
// PORT 0x002136E0 TagFieldSetFlags
int TagFieldSetFlags(char *buf, int size, const char *tag, unsigned value) { return TagHex(buf, size, tag, value); }
// PORT 0x002157E0 LobbyGetMachineId
const char *LobbyGetMachineId() { return "0"; }
// PORT 0x00216E10 LobbyApiCreate
LobbyApiRefT *LobbyApiCreate(char *, int, int) { return (LobbyApiRefT *)s_lobbyBlock; }
// PORT 0x00216290 LobbyApiSetHandler
void *LobbyApiSetHandler(LobbyApiRefT *, int, LobbyCallbackT, void *) { return 0; }
// PORT 0x00216330 LobbyApiOpenList
void *LobbyApiOpenList(LobbyApiRefT *, int, int, int) { return LobbyNewObj(); }
// PORT 0x0021C270 LobbyListSetSort
void LobbyListSetSort(void *, int, int, int (*)(void *, void *, const char *, const char *)) {}
// PORT 0x0021C2F0 LobbyListSetMode
void LobbyListSetMode(void *, int) {}
// PORT 0x0021C2A0 LobbyListSetFilter
void LobbyListSetFilter(void *, int, int, int (*)(void *, void *, const int *)) {}
// PORT 0x0021C310 LobbyListUpdate
int LobbyListUpdate(void *) { return 0; }
// PORT 0x0021C230 LobbyListCount
int LobbyListCount(void *) { return 0; }
// PORT 0x0021C240 LobbyListGet: 0 when out of range (always)
void *LobbyListGet(void *, int) { return 0; }
// PORT 0x0021C2D0 LobbyListAdvance
int LobbyListAdvance(void *, int) { return 0; }
// PORT 0x0021C070 LobbyListClear
void LobbyListClear(void *) {}
// PORT 0x0021BBA0 LobbyTrackerCreate
void *LobbyTrackerCreate(LobbyApiRefT *, int) { return LobbyNewObj(); }
// PORT 0x0021BEA0 LobbyTrackerGetRows
int LobbyTrackerGetRows(void *) { return 0; }
// PORT 0x0021BD40 LobbyTrackerSetColumn: refused
int LobbyTrackerSetColumn(void *, int, const char *) { return -1; }
// PORT 0x0021BC20 LobbyTrackerReset
void LobbyTrackerReset(void *) {}
// PORT 0x0021BE40 LobbyTrackerGetCell: no entry
int LobbyTrackerGetCell(void *, int, int, char *buf, int size)
{
    if (buf && size > 0)
        buf[0] = 0;
    return 0;
}
// PORT 0x0021BC50 LobbyTrackerSetView
void LobbyTrackerSetView(void *, const char *) {}
// PORT 0x00217360 LobbyApiUpdate
void LobbyApiUpdate(LobbyApiRefT *) {}
// PORT 0x00216500 LobbyApiRequest: refused (no connection)
int LobbyApiRequest(LobbyApiRefT *, int, const char *, LobbyCallbackT, void *) { return -1; }
// PORT 0x00216460 LobbyApiGetInfo: nothing
struct LobbyInfoT;
LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *, int) { return 0; }
// PORT 0x002163B0 LobbyApiCloseList
void LobbyApiCloseList(LobbyApiRefT *, int, void *) {}
// PORT 0x002162F0 LobbyApiDelHandler
void LobbyApiDelHandler(LobbyApiRefT *, int) {}
// PORT 0x00216EF0 LobbyApiDestroy
void LobbyApiDestroy(LobbyApiRefT *) {}
// PORT 0x00216190 LobbyApiLogout
void LobbyApiLogout(LobbyApiRefT *, int) {}
// PORT 0x0021B0A0 LobbyApiDestroySession
void LobbyApiDestroySession(void *) {}
// PORT 0x0021BC30 LobbyTrackerFree
void LobbyTrackerFree(void *) {}
// PORT 0x0021C550 NetTime
unsigned NetTime() { return 0; }
// PORT 0x0021B560 LobbySessionCreate
void *LobbySessionCreate(LobbyApiRefT *, const char *) { return LobbyNewObj(); }
// PORT 0x0021B0D0 LobbySessionGetResult: not ok
int LobbySessionGetResult(void *, int) { return -1; }
// PORT 0x0021B7D0 LobbySessionTransition
void LobbySessionTransition(void *, int, int, void *) {}
// PORT 0x0021BE10 LobbyTrackerGetRowSize: failed
int LobbyTrackerGetRowSize(void *, int) { return -1; }
// PORT 0x0021B0F0 LobbySessionGetState
int LobbySessionGetState(void *) { return 0; }
// PORT 0x0021B100 LobbySessionGetInfo: no error record
void LobbySessionGetInfo(void *, int *out)
{
    if (out)
        for (int i = 0; i < 5; i++)
            out[i] = 0;
}
// PORT 0x0021B5D0 LobbySessionSend: refused
int LobbySessionSend(void *, int, const char *, void *, void *) { return -1; }
// LobbyRequestGetId (0x1B35F0, the ICF-folded getter of request+0x18)
int LobbyRequestGetId(void *request) { return request ? *(int *)((char *)request + 0x18) : 0; }
}

// PORT 0x00210CC0 SessionHelper_210CC0 (an XlUser call on the exit prompt's default arm)
void SessionHelper_210CC0(int, int) {}
// PORT 0x0031AAD1 XOnlineFn_31AAD1 (the exit prompt's log-off arm)
extern "C" int __stdcall XOnlineFn_31AAD1(int) { return 0; }
// XNetGetTitleXnAddr (XNET): XNET_GET_XNADDR_NONE, address zeroed (0x24 bytes)
extern "C" unsigned long __stdcall XNetGetTitleXnAddr(void *pxna)
{
    if (pxna)
        for (int i = 0; i < 0x24; i++)
            ((unsigned char *)pxna)[i] = 0;
    return 1;
}
// XNetUnregisterKey
extern "C" int __stdcall XNetUnregisterKey(const void *) { return 0; }

// PORT 0x002423E0 XVoiceFunc_2423E0
extern "C" void XVoiceFunc_2423E0(int a, int b, int c)
{
    s_xvoiceCfgA = a;
    s_xvoiceCfgB = b;
    s_xvoiceCfgC = c;
}
