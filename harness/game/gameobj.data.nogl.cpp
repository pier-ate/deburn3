// esc333: globals of 0x15F10 / 0x165F0 that were undefined under /FORCE:UNRESOLVED and so shared one address
// (tools/foldaudit.py FOLD/DATA/unres). Non-LTCG, address-only definitions (stand-in layouts for the objects).
bool g_reqPause, g_reqPauseHold, g_reqPauseOff, g_reqPauseOn, g_reqPauseState, g_reqShow;
char g_activePadTable[0x10];
char g_onlinePlayersTable[0x188 * 4];
char g_app2609;
int  g_420C60;
int  g_4A719C;
int  g_4D6B2C;
int  g_feView4D6B30;
int  g_localOwnerId;
class CLoadQueue { char pad[0x400]; };
CLoadQueue g_loadQueue;
struct CAITuning { char pad[0x400]; };
CAITuning g_aiTuning;
struct SGameProgress { char pad[0x1000]; };
SGameProgress g_progress;
struct CTextBank;
CTextBank *g_textBank;
