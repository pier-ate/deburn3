// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/screens_021.cpp.
#include "gamemodes/racestats.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
extern int g_language;               // 0x0045B9BC (audio/musicplayerdata.h pulls in <xtl.h>)
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_PLAY
#define SS_D4700
#define SS_E9DA0                        // 0xE9DA0 (Show 0x82350, p458_fe)
#define SS_CA090                        // 0xCA090 SetHelp
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#include "screen_standins.h"
#define P23_ICONSETUP                   // 0xCB470 C_vt_003AB5B0::Setup
#include "p23_standins.h"
#include "../flow/w4a_align.h"
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "frontend/C_vt_003ABEE4.h"
#include "game/savegame.h"
#include "frontend/flowscreens.h"
static CVec4 *volatile g_alignedPtr4;

int   g_language;
UTF16 g_thousandSep = ',';
UTF16 g_minusSign = '-';
extern int g_goalNameIds[];
bool  g_savedGoalMet[kNumGoals];

// 0x589E0: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[0] = *value + 1;
    g_ssClob();
    g_ssPtr = (float *)dst;
    g_ssPtr = (float *)fmt;
}

// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (cdecl).
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_ssSink[1] = (int)dst;
    g_ssSink[2] = value;
    g_ssSink[3] = minDigits + separator;
    g_ssClob();
    return (UTF16 *)g_ssSink[4];
}

// 0x1B2E60 WStrCat: dst=EAX, src=ECX; a leaf (the real body).
void WStrCat(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

// 0x81BB0 callees.
static __declspec(noinline) void Aligned16Leaf()
{
    CVec4 v;
    g_alignedPtr4 = &v;
}
int   g_profileScore, g_44D15C, g_44D160, g_44D168, g_profileCompletion, g_44D1BC, g_44D1C0;
int   g_44D14C, g_numCarsUnlocked, g_numGoalsDone, g_numGoalsDoneB, g_goalExtraCount;
float g_44D134, g_44D13C;
extern const int g_carTextIds[67] = { 0x611 };
struct SRegionCount { int byLevel[4]; int total; };
SRegionCount g_regionCounts[4];         // 0x44D16C
SProfileRecord *g_profile;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_numCarsUnlocked, g_numGoalsDoneB, g_44D160, g_numGoalsDone, g_profileScore, g_44D15C, g_44D1BC, g_goalExtraCount, g_profileCompletion, g_settingsCol0, g_44D1C0, g_44D14C, g_44D13C, g_44D168, g_44D134
// esc312: re-escaped g_profile (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_goalEsc2[] = { &g_profile };
// 0x7BDD0 FormatBankText: cdecl.
void FormatBankText(unsigned short *out, ...) { g_ssSink[24] = (int)out; g_ssClob(); }
PIN_FUNC(FormatBankText);
// 0x1BD10 ProfileCar / 0x1BA90 / 0x1BB80: no arguments, return EDX:EAX; 0x1BAB0 / 0x1BBA0: record=EAX.
CgsID ProfileCar() { g_ssClob(); return g_ssSink[25] | ((CgsID)g_ssSink[26] << 32); }
CgsID SelectedTrackA() { g_ssClob(); return g_ssSink[27] | ((CgsID)g_ssSink[28] << 32); }
CgsID SelectedTrackB() { g_ssClob(); return g_ssSink[29] | ((CgsID)g_ssSink[30] << 32); }
CgsID CarAOf(const SProfileRecord *r) { g_ssSink[31] = (int)r; g_ssClob(); return g_ssSink[25]; }
CgsID CarBOf(const SProfileRecord *r) { g_ssSink[31] = (int)r + 1; g_ssClob(); return g_ssSink[26]; }
// 0x158A60 FindCarIndex / 0x158640 FindTrackIndex: cdecl; 0x158680 GetTrackNameId: index=EAX.
int FindCarIndex(CgsID id) { g_ssSink[23] = (int)id + (int)(id >> 32); g_ssClob(); return g_ssSink[22]; }
int FindTrackIndex(CgsID id) { g_ssSink[22] = (int)id - (int)(id >> 32); g_ssClob(); return g_ssSink[23]; }
int GetTrackNameId(int index) { g_ssSink[22] = index; g_ssClob(); return g_ssSink[23]; }

// 0xC9240 SetText: this=ECX, style=EAX, text on the stack (ret 4); reaches an aligned frame.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_ssSink[3] = style;
    g_ssSink[4] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_ssClob();
    g_ssSink[5] = (int)text;
    return true;
}

// 0xD3AF0 Refresh: this=EDI; reaches an aligned frame.
bool C_vt_003AB4A0::Refresh()
{
    W4A_NEEDS_ALIGNED();
    volatile int *p = &g_ssSink[g_ssSink[6]];
    g_ssClob();
    p[0] = (int)m_0c;
    g_ssClob();
    p[1] = (int)m_10;
    return true;
}

int g_feArrowsEnabled;              // 0x4A1D70
// 0x17810 MenuBack / 0x17850 MenuUp / 0x17890 MenuDown: this=EDX (a pinned __fastcall sink).
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL (as in C_vt_003ABEBC.drv.cpp).
bool CInput::MenuAccept(char player)
{
    g_ssSink[10] = player;
    g_ssClob();
    m_b38 = (char)g_ssSink[11];
    g_ssSink[13] = (int)this + (int)pads[1].index;
    return g_ssSink[12] != 0;
}
// 0xEA950 / 0xEA9B0 C_vt_003AB520::SelectPrev / SelectNext (this=EAX), 0xEA640 Release is not called here.
void C_vt_003AB520::SelectPrev() { ALIGN_NEED(); g_ssSink[2] = ((char *)this)[0x64]; g_ssClob(); }
void C_vt_003AB520::SelectNext() { ALIGN_NEED(); g_ssSink[3] = ((char *)this)[0x65]; g_ssClob(); }
// 0xD65B0 C_vt_003AB570::Release (this=ECX).
void C_vt_003AB570::Release() { ((CSsPinned *)this)->Touch(); }
// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    ALIGN_NEED();
    g_ssSink[0] = a + b + c;
    g_ssClob();
    g_ssSink[1] = ((volatile int *)this)[1];
    g_ssSink[2] = ((volatile int *)this)[2];
}
// 0xED8A0 SetArrows: this=ECX, which on the stack, ret 4.
void CB3TableComponent::SetArrows(int which) { CONV_STACK(which); ((CSsPinned *)this)->Touch(); g_ssSink[21] = which; }

// 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18).
bool CB3TableComponent::Func_ECB60(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    g_ssSink[8] = a;
    g_ssClob();
    g_ssSink[10] = (int)b;
    g_ssSink[11] = (int)b + 1;
    g_ssSink[9] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
CVec4 g_feColourSelected;
extern float g_fe_56BD78;
CFont *g_fontSmall;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { ASM_OPAQUE(); g_ssSink[12] = 1; }
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell) { g_ssSink[13] = 1; }
void *volatile g_goalEsc[] = { &g_fontSmall };
// .rdata float constants Func_82010 loads by address
extern const float g_k3A35C4 = 24.0f;
extern const float g_k398CC0 = 240.0f;
extern const float g_k395BE0 = 128.0f;

char g_fe_559F8C[4];                // 0x559F8C (compared by address)
CFeHelpText g_fe_46889C;            // 0x46889C
void C_vt_003ABEB4::Slot1() {}
void C_vt_003AC004::Slot1() {}
C_vt_003ABEB4 g_goalScreen;
C_vt_003AC004 g_groupScreen;

// 0x6937C (C_vt_003AC138::ResultMenu): eax = &g_screenMgr.m_s1068; called from a plain helper (p458_fe).
// CExtrasSlide::Show 0x82350 (p559): the real draft body; its callees are left unresolved.
#include "frontend/flowscreens.h"
CExtrasSlide g_extrasSlide;
extern "C" __declspec(dllexport) bool HarnessEntryExtras() { return g_extrasSlide.Show(); }

extern "C" __declspec(dllexport) bool HarnessEntry(UTF16 *buf, int value, float metres)
{
    Aligned16Leaf();
    FormatCountText(buf, value);
    FormatDistanceText(buf, metres);
    g_goalScreen.Show();
    g_goalScreen.Slot0();
    g_groupScreen.Slot0();
    RefreshGoalTexts(&g_goalScreen);
    g_ssSink[0] = FormatGoalText((int)value, (int)metres, buf);
    return g_groupScreen.AllGoalsMet();
}
