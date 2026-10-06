// Harness driver for src/frontend/online/C_vt_003ABECC.cpp.
#include "frontend/online/screens_C_vt_003ABECC.h"
#define FE_DEFINE_SCREEN_GLOBALS
#define FE_STANDIN_MENUACCEPT
#define FE_STANDIN_PLAY
#include "../fe_standins.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "../../../src/cg1/valuedb/valuedb_001.cpp"
#include "../../../src/assets/assets_007.cpp"
CIdList g_trackList;                    // 0x004D3000
CRandom g_feRandom;                     // 0x004D1FD8
bool    g_trackOpen[36];                // 0x0044D0CC
const CgsID g_trackVariants[kNumTrackVariants] = { 3, 4 };
void *volatile g_escapeECC[] = { &g_trackList, &g_feRandom, g_trackOpen };
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);
CgsID g_pickOutB;
const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES] = { 1 };
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
const int g_categoryTextIds[10] = { 0x3bf, 0x3be, 1, 2 };
int g_language;
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
// 0x17810/0x17850/0x17890/0x178D0/0x17910: this=EDX, player=AL, returns AL.
static void __fastcall MenuSink(int a, int b) { g_feSink[8] = a + b; g_feClob2(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_feSink[9] = player; MenuSink(6, (int)this); return g_feSink[10] != 0; }
bool CInput::MenuUp(char player) { g_feSink[9] = player; MenuSink(2, (int)this); return g_feSink[11] != 0; }
bool CInput::MenuDown(char player) { g_feSink[9] = player; MenuSink(3, (int)this); return g_feSink[12] != 0; }
bool CInput::MenuLeft(char player) { g_feSink[9] = player; MenuSink(0, (int)this); return g_feSink[13] != 0; }
bool CInput::MenuRight(char player) { g_feSink[9] = player; MenuSink(1, (int)this); return g_feSink[14] != 0; }
// 0x99B90, 0x99E20, 0x9A0D0, 0x9A3A0, 0x9A8D0: this=EAX, call out.
#include "core/vec4.h"
static CVec2 *volatile g_eccAl;
#define ECC_FRAME() CVec2 ecc_v(1.0f, 2.0f); g_eccAl = &ecc_v
static void (*volatile g_eccClob)();
static volatile int g_eccSink[8];
static volatile int g_eccSh;
void COnlineScreen3ABECC::Func_99E20() { ECC_FRAME(); g_eccSink[1] = m_mode; g_eccClob(); g_eccSink[2] = 1; }
void COnlineScreen3ABECC::Func_9A0D0() { ECC_FRAME(); g_eccSink[3] = m_mode; g_eccClob(); g_eccSink[4] = 2; }
void COnlineScreen3ABECC::Func_9A3A0() { ECC_FRAME(); g_eccSink[5] = m_mode; g_eccClob(); g_eccSink[6] = 3; }
void COnlineScreen3ABECC::Func_9A8D0() { ECC_FRAME(); g_eccSink[7] = m_mode; g_eccClob(); g_eccSink[0] = 4; }
void COnlineScreen3ABECC::Slot1() {}
COnlineScreen3ABECC g_screenECC;

void AlignedCaller(int n)
{
    ECC_FRAME();
    g_screenECC.Func_99B90();
    g_screenECC.m_mode = n;
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    ECC_FRAME();
    AlignedCaller(1);
    g_screenECC.m_mode = 5;
    g_screenECC.BuildOptionList();
    CScreen *s = &g_screenECC;
    s->Slot0();
    g_pickOutB = PickRandomTrackB();
    g_pickOutB = PickRandomTrackInRegion(g_screenECC.m_mode);
}
