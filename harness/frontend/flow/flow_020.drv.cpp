// Harness driver for src/frontend/flow/flow_020.cpp.
#include "frontend/screenmgr.h"
#define FE_STANDIN_FADE
#include "../fe_standins.h"

extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CFeFade g_feFade;
void   *g_feCurrentScreen;
float   g_feScreenTimer;
int     g_feScreenPhase;
bool    g_feFlag_55927D;
bool    g_feFlag_55927F;

// Callers 0x85F70 / 0x87900: a screen method with this in EBX and the flag on its own stack.
struct CScreenCaller : CScreen
{
    void Slot0() {}
    void Slot1() {}
    char  m_04[0x5C];
    bool  m_60, m_61, m_62;
    void Activate(bool a, bool instant)
    {
        MakeCurrent(instant);
        m_60 = a;
        m_61 = 0;
        m_62 = 0;
        if (instant)
            g_feFlag_55927D = true;
    }
};
CScreenCaller g_screenA, g_screenB;

extern "C" __declspec(dllexport) void HarnessEntry(bool a, bool b)
{
    g_screenA.Activate(a, b);
    g_screenB.Activate(b, a);
}
