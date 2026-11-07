// esc333: globals of 0x15F10 / 0x165F0 that were undefined under /FORCE:UNRESOLVED and so shared one address
// (tools/foldaudit.py FOLD/DATA/unres). Non-LTCG, address-only definitions (stand-in layouts for the objects).
bool g_reqPause, g_reqPauseHold, g_reqPauseOff, g_reqPauseOn, g_reqPauseState, g_reqShow;
char g_activePadTable[0x10];
char g_onlinePlayersTable[0x188 * 4];
char g_app2609;
int  g_420C60;
int  g_4A719C;
int  g_netClock32;
bool g_feClearedFlag;   // esc482: a byte (0x16CA4 mov byte ptr [0x4d6b30], 0)
// esc482: 0x165F0's globals that were still unresolved (all at 0x10000000 under /FORCE:UNRESOLVED).
bool g_fe_5A3749, g_feFlag555D5A, g_app25F4;
void *g_feCurrentScreen, *g_feSprites557A50, *g_currentView2;
class CViewCamera;
CViewCamera *g_currentView;
int g_gm4D64D8;
float g_3EAD58;
char *g_slotData;
__declspec(align(16)) char g_feTexDictStorage[0x100];
#pragma comment(linker, "/ALTERNATENAME:?g_feTexDict@@3UCFeTexDict@@A=?g_feTexDictStorage@@3PADA")
int  g_localOwnerId;
class CLoadQueue { char pad[0x400]; };
CLoadQueue g_loadQueue;
struct CAITuning { char pad[0x400]; };
CAITuning g_aiTuning;
struct SGameProgress { char pad[0x1000]; };
SGameProgress g_progress;
struct CTextBank;
CTextBank *g_textBank;
