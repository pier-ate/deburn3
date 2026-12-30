// Shared front-end harness stand-ins (wave 2, W2C). Include from ONE file per harness case.
// Each stand-in is shaped to the original's convention (docs/research/ltcg-conventions.md).
#ifndef HARNESS_FE_STANDINS_H
#define HARNESS_FE_STANDINS_H

#include "core/inobject.h"
#include "common/conv.h"
#include "common/pin.h"
#include "frontend/fefade.h"

// Opaque calls (clobber EAX/ECX/EDX like a real call, preserve callee-saved registers).
static void (*volatile g_feClob1)();
static void (*volatile g_feClob2)();
static volatile int g_feSink[16];

#ifdef FE_STANDIN_MENUACCEPT
// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; calls out (GetPads), returns AL.
bool CInput::MenuAccept(char player)
{
    if (player < 0)
        g_feSink[2] = 1;
    g_feClob1();
    acceptPad = padOfPlayer[0];
    return pads[1].index != 0;
}
#endif

#ifdef FE_STANDIN_FADE
// 0x63670 CFrontEndShared::Reset (this=EAX); calls out, so it clobbers the scratch registers.
void CFrontEndShared::Reset() { char *data = (char *)this; data[0] = 0; data[1] = 0; g_feClob1(); }
#endif

#ifdef FE_STANDIN_PLAY
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18
// (this unused).
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_feSink[0] = (int)bank;
    g_feClob2();
    g_feSink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
#endif


#ifdef FE_DEFINE_SCREEN_GLOBALS
#ifdef HARNESS_SECOND                   // (q5x) defined in a second driver file of one link: declarations only
extern "C" char g_screenMgrStorage[0xDD70];
extern "C" char g_specialStorage[0x1C0];
extern float g_feFadeDuration;
#define FE_HAS_FEFADE
#define g_sfx IN_OBJECT(g_soundMgr, 0x6250, CSfxPlayer *)  // 0x00411560
#else
// Globals owned by other TUs. g_screenMgr is aliased to raw storage (no constructor/vtables).
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
#define FE_HAS_FEFADE                   // p8x: for online/online_standins.h
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
CB3Game   g_game;
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_splitScreenStage@@3VCStageBase@@A=_g_specialStorage")
float      g_feFadeDuration;
#define g_sfx IN_OBJECT(g_soundMgr, 0x6250, CSfxPlayer *)  // 0x00411560
// In the game these globals sit inside objects whose addresses escape, so LTCG may not reorder
// accesses to them (docs/RULES.md "Aliasing and escape").
void *volatile g_feEscape[] = { &g_sfx, &g_frontEndShared.m_pad, &g_frontEndShared.m_result };
#endif
#endif

#endif
