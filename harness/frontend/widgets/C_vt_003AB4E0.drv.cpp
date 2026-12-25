// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB4E0.cpp.
#include "frontend/C_vt_003AB4E0.h"
#include "core/rdataconst.h"
extern const float g_k3A7F34 = 10.0f;
#define FE_W3B_SET
#define FE_SETUPTEXT
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"
#include "common/align.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/textbank.h"

#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4E8.h"
// 0x1571C0 / 0x1575A0: the real bodies.
bool CIdList::Contains(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}
bool CIdList::IsEnabled(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return enabled[i] != 0;
    }
    return true;
}

CIdList g_vehicleList;                  // 0x004D2000
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];   // 0x0044CFC8
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
// 0x158A60 (camera_005).
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}
extern const int g_carTextIds[NUM_CARS] = { 0x611, 0x612 };   // sized as camera/cartables.h declares it
extern float g_fe_57005C;  extern float g_fe_570014;  extern float g_fe_56FFD8;  extern float g_fe_56FFCC;
extern float g_fe_57004C;  extern float g_fe_56FFC4;
CVec2 g_fe_406938(12.0f, 24.0f), g_fe_406940(0.3125f, 0.0f), g_fe_406948(0.5f, 0.0f);
CVec2 g_fe_406950(0.3125f, 0.65625f), g_fe_406958(0.5f, 0.65625f);
// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
extern float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_feSink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"
extern float g_fe_570064;
CVec2 g_fe_406900(0.5f, 0.5f), g_fe_406908(96.0f, 0.0f), g_fe_406910(96.0f, 0.0f), g_fe_406918(24.0f, 24.0f);
CVec2 g_fe_406920(0.3125f, 0.0f), g_fe_406928(0.0f, 0.0f), g_fe_406930(0.3125f, 0.65625f);  extern CVec2 g_fe_4A3210;
char g_feCameraTarget[16];
CTexDict *g_feTextures;
// esc690: _stricmp is in C_vt_003AB4E0.stricmp.nogl.cpp (was a naked /GL leaf here; neutral for this TU's scores).
extern "C" int __cdecl _stricmp(const char *a, const char *b);
#include "track/texdict.h"
CTexture *CTexDict::Find(const char *name)
{
    for (int i = 0; i < count; i++) {
        CTexture *t = entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
CVec4 g_feTextColour, g_feTextColour2;
CTextBank *g_textBank;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FFCC, g_fe_570064, g_fe_56FFD8
void *volatile g_escapeB[] = { &g_textBank, &g_fe_570014, &g_fe_57005C, &g_fe_57004C, &g_feCameraTarget, &g_feTextures, &g_fe_406938, &g_fe_406940, &g_fe_406948, &g_fe_406950, &g_fe_406958, &g_fe_406900, &g_fe_406908, &g_fe_406910, &g_fe_406918, &g_fe_406920, &g_fe_406928, &g_fe_406930, &g_fe_4A3210 };
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const unsigned short *text, unsigned char flags, float maxWidth)
{
    ALIGN_NEED();
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(colour); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_feSink[14] = (int)text;
    g_feSink[15] = (int)pivot;
    g_feClob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}
CFeLobby g_feLobby;                     // 0x005560F0
CFeShowCar g_feShowCars[5];             // 0x0073F190
// h14w: Func_BE250 reads both; undefined they shared one address (/FORCE:UNRESOLVED) and the function could not match.
#include "game/savegame.h"
SProfileRecord *g_profile;                  // 0x44CFBC
unsigned char g_fe_44D0FA[10];              // 0x44D0FA
void *volatile g_escape4E0[] = { &g_vehicleList, g_vehicleUnlocked, &g_feLobby, &g_widgetMgr.m_w60C0.m_slotB, g_feShowCars };

int g_feScreenPhase;

CB3CarouselComponent g_w4E0;

CVec2 g_bddOut;
__declspec(noinline) void BD0D0Caller(CB3CarouselComponent *x)
{
    ALIGN_PROVIDER();
    x->Func_BD0D0();
}

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    CB3CarouselComponent *x = &g_w4E0;
    int r = 0;
    if (x->CanStepForward()) r += 1;
    if (x->CanStepBack()) r += 2;
    if (x->CanPageBack()) r += 4;
    if (x->CanPageForward()) r += 8;
    x->BeginStepForward();
    g_feLobby.SetVariant((char)dt);
    x->Init();
    x->Func_BD730();
    // 0xBDD90 is reached through Func_BCBA0 (BeginPageForward below), its only caller in the game: a direct
    // call from here re-homed its index (EDX) on the stack (esc265, from ddc's driver).
    BD0D0Caller(x);
    x->Func_BD9C0();
    x->CB3CarouselComponent::Release();
    x->BeginStepBack();
    Func_BCF50(x);
    r += FeLobbyPageTextId(dt);
    CgsID id = ((CgsID)r << 32) | (unsigned)dt;
    if (FeVehicleAvailable(id)) r += 16;
    r += FeVehicleIndexInClass(id, dt != 0);
    x->Func_BD5E0(dt, r, dt + 1, dt + 2, dt != 0, r != 0, dt * 3);   // 0x7192a: this=ESI
    x->BeginPageForward();              // 0x71E40: eax = 0x5560F0
    x->BeginPageBack();
    if (FeLobbyCursorHasVariants()) r += 32;
    g_feLobby.NextVariant();
    r += (int)g_feLobby.SlotCar(dt);
    return r + x->EntryFlag(dt);
}
