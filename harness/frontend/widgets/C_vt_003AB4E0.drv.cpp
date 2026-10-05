// Harness driver for src/frontend/widgets/C_vt_003AB4E0.cpp.
#include "frontend/C_vt_003AB4E0.h"
#define FE_W3B_SET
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
extern const int g_carTextIds[2];
const int g_carTextIds[2] = { 0x611, 0x612 };
float g_fe_570014, g_fe_57005C, g_fe_56FFD8, g_fe_56FFCC;
CVec4 g_feTextColour, g_feTextColour2;
CTextBank *g_textBank;
void *volatile g_escapeB[] = { &g_textBank, &g_fe_570014, &g_fe_57005C, &g_fe_56FFD8, &g_fe_56FFCC };
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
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
signed char g_feLobbyCursor;            // 0x0055609E
CFeShowCar g_feShowCars[5];             // 0x0073F190
void *volatile g_escape4E0[] = { &g_vehicleList, g_vehicleUnlocked, &g_feLobby, &g_feLobbyCursor, g_feShowCars };

int g_feScreenPhase;

void C_vt_003AB4E0::Release() { g_feSink[6] = m_layer; }
C_vt_003AB4E0 g_w4E0;

CVec2 g_bddOut;
__declspec(noinline) void BD0D0Caller(C_vt_003AB4E0 *x)
{
    ALIGN_PROVIDER();
    x->Func_BD0D0();
}

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    C_vt_003AB4E0 *x = &g_w4E0;
    int r = 0;
    if (x->CanStepForward()) r += 1;
    if (x->CanStepBack()) r += 2;
    if (x->CanPageBack()) r += 4;
    if (x->CanPageForward()) r += 8;
    x->BeginStepForward();
    g_feLobby.SetVariant((char)dt);
    x->Init();
    x->Func_BD730();
    Func_BDD90(&g_bddOut, x, dt);
    r += (int)g_bddOut.x;
    BD0D0Caller(x);
    x->Func_BD9C0();
    x->BeginStepBack();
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
