// Harness driver for src/frontend/screens/screens_017.cpp.
#define SS_GLOBALS
#define SS_CDDD0
#define SS_D4700
#define SS_FADE
#define SS_R7B
#define SS_SETTEXT
#define SS_REFRESH
#define SS_PLAY
#include "screen_standins.h"
#include "frontend/screens_017.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF04.h"

// Globals and calls owned by other TUs.
SProfileRecord *g_profile;
unsigned short *g_feTextHeap;
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
struct SRecordHead { char data[0x162]; };
SRecordHead g_recordsShown;
void *volatile g_s017Escape[] = { &g_profile, &g_vehicleUnlocked, &g_recordsShown, &g_feTextHeap };

// 0x189C0 ResetSaveFlows: no arguments, calls out.
void ResetSaveFlows() { g_ssSink[0]++; g_ssClob(); }
// 0x1BE60 ApplyProfile: record=EAX (profile_001 stand-in shape).
static SProfileRecord *volatile g_s017Rec;
void ApplyProfile(SProfileRecord *record)
{
    g_s017Rec = record;
    g_ssClob();
}

// 0xD1440 C_vt_003AB538::Release (virtual slot 1, called directly: this=ECX).
void C_vt_003AB538::Release()
{
    g_ssSink[3] = (int)this;
    g_ssClob();
    m_active = false;
}
void C_vt_003AB538::Slot0(int arg) {}
void C_vt_003AB5D0::Slot0(int arg) {}
// 0xD5AD0 C_vt_003AB5D0::Release (virtual slot 1, called directly: this=ECX).
void C_vt_003AB5D0::Release()
{
    g_ssSink[4] = (int)this;
    g_ssClob();
    m_active = false;
}
// 0xD0890 C_vt_003AB538::Func_D0890: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
void C_vt_003AB538::Func_D0890(bool flag, int a, const unsigned short *text, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    int p = g_ssSink[8];                // two longer-lived locals take ESI and EDI, leaving EBX
    int q = g_ssSink[9];
    m_active = true;
    m_0B = false;
    g_ssSink[1] = 1 << flag;
    g_ssClob();
    g_ssSink[2] = a + (int)text + b + c + p + q;
    g_ssClob();
    g_ssSink[10] = p * q + (int)this;
    g_ssSink[11] = p + q;
    g_ssSink[12] = p - q;
}

void C_vt_003ABEF4::Slot0() { g_ssClob(); }
C_vt_003ABEF4 g_s1810keep;
C_vt_003AB538 g_w538keep;
C_vt_003AB5D0 g_w5D0keep;
void C_vt_003AB5A8::Slot0(int arg) {}
void C_vt_003AB5A8::Release() {}

// 0xB9620 C_vt_003AB4F0::Open: this and mode on the stack, ret 8 (realigns).
bool C_vt_003AB4F0::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
// 0x18790 StartDelete: no arguments, calls out.
void StartDelete() { g_ssSink[26]++; g_ssClob(); }

static __declspec(noinline) bool DeleteStart()
{
    ALIGN_PROVIDER();
    return FeDeleteScreenStart(&g_screenMgr.m_s17D8);       // mov esi,0x55AB68
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screenMgr.m_s1810;
    s->Slot1();
    FeProfileNameEntered(&g_screenMgr.m_s1810);     // mov esi,0x55ABA0
    FeProfileNameConfirm(&g_screenMgr.m_s1810);     // mov eax,0x55ABA0
    DeleteStart();
}
