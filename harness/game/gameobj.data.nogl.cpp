// esc333: globals of 0x15F10 / 0x165F0 that were undefined under /FORCE:UNRESOLVED and so shared one address
// (tools/foldaudit.py FOLD/DATA/unres). Non-LTCG, address-only definitions (stand-in layouts for the objects).
bool g_reqPause, g_reqPauseHold, g_reqPauseOff, g_reqPauseOn, g_reqPauseState, g_reqShow;
int  g_debugVertexCount;
// esc482: 0x165F0's globals that were still unresolved (all at 0x10000000 under /FORCE:UNRESOLVED).
#include "core/inobject.h"
#define g_padPromptActive IN_OBJECT(g_widgetMgr, 0x5e2a, bool *)  // 0x00555D5A
class CViewCamera;
float g_unusedCountdown = -1.0f;
char *g_slotData;
class CLoadQueue { char pad[0x400]; };
struct CAITuning { char pad[0x400]; };
CAITuning g_aiTuning;
struct SGameProgress { char pad[0x1000]; };
SGameProgress g_progress;
struct CTextBank;
