// Harness driver for src/frontend/screens/drivermenu.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_PLAY
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/drivermenu.h"
#include "frontend/felist.h"
#include "frontend/online/lobbypage.h"
#include "core/textbank.h"
#include "common/conv.h"
#include "common/pin.h"
#include "cg1/unicode.h"
#include "game/savegame.h"
#include "frontend/helpbar.h"
#include <stdio.h>
#include "render/graphicsmgr.h"

// Activate's callees: 0xB9620 Open holds an aligned frame (ALIGN_NEED).
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
SProfileRecord *g_profile;
#include "profile/calculateddata.h"
SProfileUnlocks g_profileCopyB;
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
// esc329: re-escaped g_frontEndShared.m_loading (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_profile, g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_ee4Escape2[] = { &g_profileCopyB, &g_singleHelp,
                                  &g_textBank, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_profile, &g_frontEndShared.m_screen, &g_frontEndShared.m_loading };
// 0x1BE60 ApplyProfile: record=EAX.
static SProfileRecord *volatile g_ee4Rec;
void ApplyProfile(SProfileRecord *record) { g_ee4Rec = record; g_ssClob(); }
static void (*volatile g_clob7BDD0)();
static volatile int g_sink7BDD0[4];
// 0x243215 sprintf (CRT; cdecl, outside LTCG).
static void *volatile g_crtEsc[8];
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_crtEsc[0] = buf;
    g_crtEsc[1] = (void *)fmt;
    g_clob7BDD0();
    buf[0] = 0;
    return g_sink7BDD0[2];
}
PIN_FUNC(sprintf);
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall Utf8Sink(int a, const char *b) { g_sink7BDD0[3] = (int)b + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_crtEsc[2] = dst;
    Utf8Sink(0, src);
    g_clob7BDD0();
    g_sink7BDD0[0] = size;
}

// 0xCBDC0 CFeListPos::Next (this=EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
// p174_fe: the screen's UpdateFrame (0x7C060) and its icon refresh (0x7CB90).
#include "core/vec4init.h"
extern CVec2 g_driverPictureUV0, g_driverPictureUV1, g_driverPictureSize, g_driverPicturePivot, g_driverPicturePos;  extern CVec4F g_driverPictureColour;
void *volatile g_ee4Escape[] = { &g_pads, &g_padOfPlayer1, &g_widgetMgr, &g_frontEndShared.m_phase,
                                 &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_driverPictureColour, &g_driverPicturePos, &g_driverPicturePivot,
                                 &g_driverPictureSize, &g_driverPictureUV0, &g_driverPictureUV1 };
// 0xCB560 (virtual slot 1, called directly) and 0xED140: this=ECX.
void CB3ImageRowComponent::Release() { ((CSsPinned *)this)->Touch(); }
void CB3ImageRowComponent::UpdateFrame(int arg) { g_ssSink[1] = arg; }
void CB3TableComponent::DoRelease() { ((CSsPinned *)this)->Touch(); g_ssSink[6] = 1; }
// 0xCB470: this and seven stack args, count=EAX, colours=EDX (ret 0x1C).
bool CB3ImageRowComponent::Setup(const float *colours, int count, const int *ids, const float *a, const float *b,
                          const float *c, const float *d, const float *e)
{
    CONV_STACK_THIS();
    CONV_STACK(ids);
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    CONV_STACK(e);
    g_ssSink[7] = count;
    SsSinkFast(0, (int)colours);
    g_ssSink[9] = (int)ids + (int)a + (int)b + (int)c + (int)d + (int)e + (int)this;
    return true;
}
// 0x7C210 is now real source (src/frontend/screens/drivermenu.cpp); its callees and data follow.
extern CVec4F g_driverStatsHiddenColour;
CVec2 g_driverStatsSize, g_driverStatsIconSize;
CVec2 g_driverStatsIconUV0[5], g_driverStatsIconUV1[5];
#define g_driverIconsTexture IN_OBJECT(g_carSlots, 0x61c, CTexture **)  // 0x00464634
UTF16 g_minusSign = '-';
UTF16 g_thousandSep = ',';
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
// esc336: escaped again (esc305 had removed them as DIRECT-RW; 0x7C210 went 535 -> 571 without them).
void *volatile g_ee4Escape3[] = { &g_frontEndShared.m_white, &g_driverStatsHiddenColour, &g_driverStatsSize, &g_driverStatsIconSize,
                                  g_driverStatsIconUV0, g_driverStatsIconUV1, &g_driverIconsTexture, &g_graphicsManager.m_font };
static volatile int g_ee4Sink2[4];
// 0x1D010 AllGoalsDoneFor: key=ECX, a leaf (the real body: it clobbers only EAX/EDX).
const int g_goalGroupTable[20] = { 0, 1, 2, 3, 0, 1, 2, 3, 0, 1, 2, 3, 0, 1, 2, 3, 0, 1, 2, 3 };
bool AllGoalsDoneFor(int key)
{
    int count = 0;
    for (int i = 0; i < 20; i++) {
        if (g_goalGroupTable[i] == key && g_calculatedData.m_targetMet[i])
            count++;
    }
    if (count >= 5)
        return true;
    return false;
}
// 0x63F50 FormatMoney: out=EAX, value=EDX.
static void __fastcall Ee4Fast(int a, int b) { g_ee4Sink2[2] = a + b; g_clob7BDD0(); }
PIN_FUNC(Ee4Fast);
void FormatMoney(UTF16 *out, int value)
{
    g_ee4Sink2[3] = (int)out;
    Ee4Fast(0, value);
}
// Row callbacks (their addresses only are stored).
struct CFeStyledCell;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_ee4Sink2[0] = 1; }
void FeGetCellTextSize(CVec2 *, int, CFeStyledCell *) { g_ee4Sink2[0] = 2; }
void DrawFeIcon(CVec2 *, const CVec2 *, int, int, CFeIconRow *) { g_ee4Sink2[0] = 3; }
void FeGetIconSize(CVec2 *, int, CFeIconData *) { g_ee4Sink2[0] = 4; }
// 0xECB60 (this and five on the stack, a=EAX, size=ECX, ret 0x18).
bool CB3TableComponent::PrepareRowBackgrounds(const CVec2 *c, const CVec2 *b, int a, const CVec2 *d, bool flag, const void *e, CFeSpriteDef **f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    ALIGN_NEED();
    g_ssSink[8] = a;
    g_ssClob();
    g_ssSink[10] = (int)b;
    g_ssSink[11] = (int)b + 1;
    g_ssSink[9] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
void CB3MyBurnoutPage::Release() {}
CB3MyBurnoutPage g_ee4Screen;
__declspec(noinline) static void CallActivate(CB3MyBurnoutPage *s)
{
    s->ShowPanel(s->m_selection);    // 0x7C045 in Activate: esi=[this+4], push this
}

extern "C" __declspec(dllexport) void HarnessEntry(unsigned short *buf, int value, int id)
{
    CScreen *scr = &g_ee4Screen;
    scr->Update();
    CallActivate(&g_ee4Screen);
    // esc404: the game's Activate realigns (and esp,-8, provider): reach it through an untrusted call so it is not AE.
    ALIGN_UNTRUSTED_CALL(g_ee4Screen.Activate());
    FormatCountOf(buf, value, id);
    FormatTextArgs((const int *)g_sink7BDD0[0], buf, (const unsigned short *)g_sink7BDD0[1], (const int *)g_sink7BDD0[2]);
}
