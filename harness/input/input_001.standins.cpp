// Stand-in callees for src/input/input_001.cpp.
#include "input/options.h"
#include "common/conv.h"
#include "common/pin.h"

typedef unsigned long DWORD;
static void (*volatile g_opaque)();
static volatile DWORD g_xsink;

// XAPI (outside LTCG): standard stdcall, address taken.
extern "C" DWORD __stdcall XGetVideoStandard() { g_opaque(); return g_xsink; }
extern "C" DWORD __stdcall XGetVideoFlags() { g_opaque(); return g_xsink + 1; }
PIN_FUNC(XGetVideoStandard);
PIN_FUNC(XGetVideoFlags);

// 0x1B5C60 and 0x173D0: no arguments, call other code.
static volatile int g_langSink;
int GetGameLanguage() { g_opaque(); return g_langSink; }
void UpdateNumberSeparators() { g_opaque(); g_langSink++; }

// 0x135740 CSoundMgr::SetSfxVolume: this=ESI, volume on the stack, ret 4.
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/ALTERNATENAME:?g_soundMgr@@3VCSoundMgr@@A=?g_soundMgrStorage@@3PADA")
static float volatile g_musicVol;
static CSoundMgr *volatile g_mgrSink;
void CSoundMgr::SetSfxVolume(float volume)
{
    CSoundMgr *mgr = this;
    CONV_STACK(volume);
    g_opaque();
    g_musicVol = volume;
    g_mgrSink = mgr;
    *(float *)((char *)mgr + 0x4794) = volume;
}
