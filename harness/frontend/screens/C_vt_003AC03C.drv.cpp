// Harness driver for src/frontend/screens/C_vt_003AC03C.cpp.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felobby.h"
#include "core/textbank.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/C_vt_003AB4E8.h"
#define HARNESS_STANDIN_BD180
#define HARNESS_STANDIN_BCBA0
#define HARNESS_STANDIN_BE250
#include "../../../src/frontend/widgets/C_vt_003AB4E0.cpp"
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34 (rdataconst.h; read by C_vt_003AB4E0.cpp)

extern float g_fe_56FFD8;  extern float g_fe_56FFCC;         // runtime-initialised slide distances read by CB3CarouselComponent (p192_fe)

extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static void (*volatile g_clob2)();
static volatile int g_sink[32];
static volatile float g_sinkF;

CFeFade g_feFade;
void *g_feCurrentScreen;
float g_feScreenTimer;
int g_feScreenPhase;
bool g_feFlag_55927D;
bool g_feFlag_55927F;
CTextBank *g_textBank;
CFeLobby g_feLobby;
CB3Game g_game;
CSfxPlayer g_sfx;
int g_fe_557A68;
float g_fe_557838;
void *volatile g_escape[] = { &g_feCurrentScreen, &g_feFlag_55927D, &g_feFlag_55927F, &g_feScreenTimer,
                              &g_feScreenPhase, &g_feLobby, &g_textBank,
                              &g_game, &g_sfx, &g_fe_557A68, &g_fe_557838 };

// 0x63670: this=EAX, calls out.
void CFeFade::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_clob(); }
// 0xB9620: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_clob();
    m_style = (char)mode;
    return true;
}
// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_sink[3] = style;
    g_sink[4] = (int)this;
    g_clob();
    g_sink[5] = (int)text;
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall SinkFast(int a, int b) { g_sink[8] = a + b; g_clob2(); }
PIN_FUNC(SinkFast);
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(ab);
    SinkFast(0, c);
    g_sink[9] = a + b + (int)this;
    return true;
}
// 0xD3AF0: this=EDI.
bool C_vt_003AB4A0::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_sink[g_sink[6]];
    g_clob();
    p[0] = (int)m_0c;
    g_clob();
    p[1] = (int)m_10;
    return true;
}
// 0xC9F50: this=ECX.
bool CB3HelpBarComponent::Func_C9F50()
{
    ALIGN_NEED();
    g_sink[10] <<= (int)this;
    g_clob();
    return true;
}
// 0xBD180: this=EBX, a=EAX, three stack args (ret 0xC).
bool CB3CarouselComponent::Func_BD180(int a, int sel, int mode, bool c)
{
    ALIGN_NEED();
    CONV_STACK(sel);
    CONV_STACK(mode);
    CONV_STACK(c);
    g_sink[11] = a;
    int x = g_sink[12] + 1;
    int y = g_sink[12] + 2;
    g_clob();
    g_sink[13] = x + sel;
    g_sink[14] = y + mode + c;
    g_clob();
    g_sink[15] = x + y;
    g_sink[16] = (int)this;
    g_sink[17] = (int)this + x;
    return true;
}
extern float g_fe_570064;
CVec2 g_fe_406900, g_fe_406908, g_fe_406910, g_fe_406918, g_fe_406920, g_fe_406928, g_fe_406930;  extern CVec2 g_fe_4A3210;
// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); calls out.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    g_sink[20] = layer + parent;
    g_clob();
    return (CFeSpriteDef *)g_sink[21];
}
void *volatile g_escapeBD180[] = { &g_feTexDict.m_textureId, &g_feTexDict.m_layers, &g_fe_570064, &g_fe_406900, &g_fe_406908, &g_fe_406910, &g_fe_406918, &g_fe_406920, &g_fe_406928, &g_fe_406930, &g_fe_4A3210 };
// 0xD6320: this=EAX, a/index/c on the stack, mode=EBX (ret 0xC).
bool C_vt_003AB570::Func_D6320(int a, int index, int c, int mode)
{
    ALIGN_NEED();
    CONV_STACK(a);
    CONV_STACK(index);
    CONV_STACK(c);
    g_sink[18] = (int)this;
    int x = g_sink[19] + 1;
    int y = g_sink[19] + 2;
    g_clob();
    g_sink[20] = x + a;
    g_sink[21] = y + index + c;
    g_clob();
    g_sink[22] = x + y + mode;
    g_sink[23] = mode + x;
    g_sink[24] = mode + y;
    return true;
}
// 0xD6160: index=EAX, mode=ECX; returns the text.
const unsigned short *ModeTextOn(int index, int mode)
{
    ALIGN_NEED();
    g_sink[25] = index;
    g_sink[24] = mode;
    return (const unsigned short *)g_sink[26];
}
// 0xD61E0: index=EAX, mode=ECX, widget on the stack (ret 4).
const unsigned short * __stdcall ModeTextOff(int index, int mode, C_vt_003AB570 *widget)
{
    ALIGN_NEED();
    CONV_STACK(widget);
    g_sink[27] = index;
    g_sink[26] = mode;
    g_sink[28] = (int)widget;
    return (const unsigned short *)g_sink[29];
}
// 0xCAD00: this=EDI, text/a/b on the stack, width in XMM0 (ret 0xC).
void CB3HelpBarComponent::SetText(const unsigned short *text, bool a, bool b, float width)
{
    ALIGN_NEED();
    CONV_STACK(text);
    CONV_STACK(a);
    CONV_STACK(b);
    char *p = (char *)this;
    g_sinkF = width;
    g_clob();
    for (int i = 0; i < 4; i++) {
        g_clob();
        g_sink[30] += p[i];
    }
    g_sink[31] = p[0x6d];
    g_sink[0] = (int)text + a + b;
}
void CB3HelpBarComponent::Slot0(int arg) { g_sink[1] = arg; }
void CB3HelpBarComponent::Release() { g_clob(); }

// 0x17810/0x17850/0x17890: this=EDX, player=AL, returns AL.
static void __fastcall MenuSink(int a, int b) { g_sink[20] = a + b; g_clob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_sink[16] = player; MenuSink(1, (int)this); return g_sink[17] != 0; }
bool CInput::MenuUp(char player) { g_sink[16] = player; MenuSink(2, (int)this); return g_sink[18] != 0; }
bool CInput::MenuDown(char player) { g_sink[16] = player; MenuSink(3, (int)this); return g_sink[19] != 0; }
// 0x141010: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    // esc674: no ALIGN_NEED here. Slot0 0x81140 is /EXPORTed below (as tools/ltcgfull.py exports every
    // address-taken function): LTCG then takes Slot0's entry as aligned, so Slot0 has no `and esp,-8` and its
    // callee Func_81320 0x81320 keeps the pad-only frame. History (esc375): with ALIGN_NEED here Func_81320
    // matched but Slot0 realigned (91); without it and without the export Slot0 matched and Func_81320 realigned.
    g_sink[0] = channel;
    g_clob2();
    g_sink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_clob(); }
// 0xBDFF0 BeginStepForward: real body in src/frontend/widgets/C_vt_003AB4E0.cpp (included above).
// 0xD65B0 (this=ECX).
struct CPinnedEcx { void Touch(); };
void CPinnedEcx::Touch() { g_sink[2] = (int)this; g_clob(); }
typedef void (CPinnedEcx::*PFN_Touch)();
PFN_Touch volatile g_pinTouch = &CPinnedEcx::Touch;
void C_vt_003AB570::Release() { ((CPinnedEcx *)this)->Touch(); }
C_vt_003AC03C g_screen;
CB3HelpBarComponent g_dummyHelp;

// HARNESS-ORDER: drv-first
// (esc674, tools/progress.py tu_files: this driver's object goes before the TU's. With the TU first, Func_81320
// realigns itself (20) although Slot0 is exported; with the driver first all five functions match.)
#pragma comment(linker, "/EXPORT:?Slot0@C_vt_003AC03C@@UAEXXZ")     // esc674: vtable-only in the game (see Play above)
static __declspec(noinline) void CallSlot0() { CScreen *vs = &g_screen; vs->Slot0(); }
extern "C" __declspec(dllexport) void HarnessEntry(int mode, int index)
{
    ALIGN_PROVIDER();
    g_screenMgr.m_s1090.Show(mode);     // 0x693BA: push mode; push 0x55A420
    CScreen *vs = &g_screen;
    vs->Slot0();                        // 0x81235 / 0x81282 call Func_81320 from Slot0

}

// Externals of the C_vt_003AB4E0.cpp functions p117_fe added (compiled in above); this TU never calls them.
#include "assets/idlist.h"
#include "camera/cartables.h"
static void (*volatile g_ac03cFp)();
static volatile int g_ac03cSink;
CIdList g_vehicleList;
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
int FindCarIndex(CgsID id) { g_ac03cFp(); return (int)id; }
bool CIdList::IsEnabled(CgsID id) { g_ac03cSink = (int)id + (int)this; g_ac03cFp(); return g_ac03cSink != 0; }
bool CIdList::Contains(CgsID id) { g_ac03cSink = (int)id - (int)this; g_ac03cFp(); return g_ac03cSink != 0; }

// p124_fe: CB3CarouselComponent::Init (compiled in above) links the widget registry.
int g_feNextLayer;
CFeWidget *g_feWidgets;

// p120_fe: externals of the lobby page/slot functions (never called by this TU).
CFeShowCar g_feShowCars[5];
void __stdcall Func_BE250(CB3CarouselComponent *w) { g_ac03cSink = (int)w; g_ac03cFp(); }
// Func_BCF50: now defined in the included C_vt_003AB4E0.cpp (p229_fe); its externals (never called by this TU):
extern float g_fe_57004C;  extern float g_fe_56FFC4;
CVec2 g_fe_406938, g_fe_406940, g_fe_406948, g_fe_406950, g_fe_406958;
char g_feCameraTarget[16];
CTexDict *g_feTextures;
#include "track/texdict.h"
CTexture *CTexDict::Find(const char *name) { g_ac03cSink = (int)name; g_ac03cFp(); return (CTexture *)g_ac03cSink; }
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_ac03cSink = (int)spr; g_ac03cFp(); }
#include "frontend/widgets/fe_setimage.h"
void __stdcall Func_BCBA0(CB3CarouselComponent *w) { g_ac03cSink = (int)w + 1; g_ac03cFp(); }
// CFeLobby::SetVariant (0xBE1B0): the real body, from src/frontend/widgets/C_vt_003AB4E0.cpp.
int GetVehicleClass(CgsID id) { g_ac03cSink = (int)id; g_ac03cFp(); return g_ac03cSink; }
int CIdList::CountOfClass(int cls) { g_ac03cSink = cls + (int)this; g_ac03cFp(); return g_ac03cSink; }
CgsID CIdList::GetNthOfClass(int cls, int n) { g_ac03cSink = cls * n; g_ac03cFp(); return g_ac03cSink; }

// p127_fe: externals of CB3CarouselComponent::Func_BD0D0 / Func_BD9C0 (compiled in above); never called by this TU.
#include "frontend/C_vt_003AB5D8.h"
extern const int g_carTextIds[NUM_CARS] = { 0x611, 0x612 };   // sized as camera/cartables.h declares it
extern float g_fe_57005C;  extern float g_fe_570014;
CVec4 g_feTextColour, g_feTextColour2;
CFeTexDict g_feTexDict;
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const unsigned short *text, unsigned char flags, float maxWidth)
{
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(colour); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_ac03cSink = (int)text + (int)pivot;
    g_ac03cFp();
    this->pos = *pos;
}
void *volatile g_ac03cEscape2[] = { &g_fe_570014, &g_fe_57005C, &g_feTexDict };
// Callees of 0xBDA90 CB3CarouselComponent::Release (p382), compiled in via C_vt_003AB4E0.cpp.
void CGt2dFrame::FreeChildren() { g_sink[20] = (int)this; g_clob(); }
void CFeTexDict::Free(int layer, void *mem) { g_sink[21] = (int)mem + layer; g_clob(); }
