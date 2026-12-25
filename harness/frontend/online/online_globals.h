// Screen-state globals for the online screens (copy of fe_standins.h FE_DEFINE_SCREEN_GLOBALS with
// the escape list selectable: ONL_ESCAPE_SFX / ONL_ESCAPE_A68).
#ifndef HARNESS_ONLINE_GLOBALS_H
#define HARNESS_ONLINE_GLOBALS_H
// Globals owned by other TUs. g_screenMgr is aliased to raw storage (no constructor/vtables).
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
CFeFade    g_feFade;
void      *g_feCurrentScreen;
float      g_feScreenTimer;
int        g_feScreenPhase;
bool       g_feFlag_55927D;
bool       g_feFlag_55927F;
CB3Game   g_game;
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_special@@3VCLink@@A=_g_specialStorage")
int        g_fe_557A68;
int        g_fe_557A6C;
float      g_fe_557838;
#include "core/inobject.h"
#define g_sfx IN_OBJECT(g_soundMgr, 0x6250, CSfxPlayer *)  // 0x00411560
// In the game these globals sit inside objects whose addresses escape, so LTCG may not reorder
// accesses to them (wave1-world-modes-fe.md rule 6).
#ifdef ONL_ESCAPE_SFX
void *volatile g_feEscape1[] = { &g_sfx };
#endif
#ifdef ONL_ESCAPE_A68
void *volatile g_feEscape2[] = { &g_fe_557A6C, &g_fe_557A68 };
#endif
#endif
