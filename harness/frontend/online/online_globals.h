// Screen-state globals for the online screens (copy of fe_standins.h FE_DEFINE_SCREEN_GLOBALS with
// the escape list selectable: ONL_ESCAPE_SFX / ONL_ESCAPE_A68).
#ifndef HARNESS_ONLINE_GLOBALS_H
#define HARNESS_ONLINE_GLOBALS_H
// Globals owned by other TUs. g_screenMgr is aliased to raw storage (no constructor/vtables).
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
CB3Game   g_game;
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_splitScreenStage@@3VCStageBase@@A=_g_specialStorage")
float      g_feFadeDuration;
#include "core/inobject.h"
#include "frontend/fefade.h"
#define g_sfx IN_OBJECT(g_soundMgr, 0x6250, CSfxPlayer *)  // 0x00411560
// In the game these globals sit inside objects whose addresses escape, so LTCG may not reorder
// accesses to them (docs/RULES.md "Aliasing and escape").
#ifdef ONL_ESCAPE_SFX
void *volatile g_feEscape1[] = { &g_sfx };
#endif
#ifdef ONL_ESCAPE_A68
void *volatile g_feEscape2[] = { &g_frontEndShared.m_pad, &g_frontEndShared.m_result };
#endif
#endif
