// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/carousel.cpp.
#include "frontend/carousel.h"
#include "core/rdataconst.h"
extern const float g_k3A7F34 = 10.0f;
#define FE_W3B_SET
#define FE_SETUPTEXT
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"
#include "common/align.h"
#include "frontend/scrollbar.h"
#include "core/textbank.h"

#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/gameoptions.h"
#include "frontend/carpictures.h"
#include "frontend/carview.h"
// 0x1571C0 / 0x1575A0: the real bodies.
bool CIdList::Contains(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}
bool CIdList::IsFlagged(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return flags[i] != 0;
    }
    return true;
}

const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
// 0x158A60 (camera/cartables).
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}
extern const int g_carTextIds[NUM_CARS] = { 0x611, 0x612 };   // sized as camera/cartables.h declares it
float g_fe_57005C; float g_fe_570014; 
float g_fe_57004C; 
extern CVec2 g_carouselSideArrowSize, g_carouselLeftArrowUv0, g_carouselRightArrowUv0, g_carouselRightArrowUv1, g_carouselLeftArrowUv1;
// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_feSink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/frontend/render/barsprite.cpp"

extern CVec2 g_carouselPivot, g_carouselUpArrowPosition, g_carouselDownArrowPosition, g_carouselArrowSize, g_carouselDownArrowUv1, g_carouselDownArrowUv0, g_carouselUpArrowUv1;
extern CVec2 g_carouselUpArrowUv0;
// esc690: _stricmp is in carousel.stricmp.nogl.cpp (was a naked /GL leaf here; neutral for this TU's scores).
extern "C" int __cdecl _stricmp(const char *a, const char *b);
#include "track/texdict.h"
CGtTexture *CTexDict::Find(const char *name)
{
    for (int i = 0; i < count; i++) {
        CGtTexture *t = entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FFCC, g_fe_570064, g_fe_56FFD8
void *volatile g_escapeB[] = { &g_textBank, &g_fe_570014, &g_fe_57005C, &g_fe_57004C, &g_frontEndShared.m_white, &g_feTextures, &g_carouselSideArrowSize, &g_carouselLeftArrowUv0, &g_carouselRightArrowUv0, &g_carouselRightArrowUv1, &g_carouselLeftArrowUv1, &g_carouselPivot, &g_carouselUpArrowPosition, &g_carouselDownArrowPosition, &g_carouselArrowSize, &g_carouselDownArrowUv1, &g_carouselDownArrowUv0, &g_carouselUpArrowUv1, &g_carouselUpArrowUv0 };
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
// h14w: FillCarouselEntries reads both; undefined they shared one address (/FORCE:UNRESOLVED) and the function could not match.
#include "game/savegame.h"
SProfileRecord *g_profile;                  // 0x44CFBC
#include "profile/calculateddata.h"
CB3ProfileCalculatedData g_calculatedData;   // 0x0044CFC8 (o5x: its address is taken in the game: a store through a pointer may change it)
void *volatile g_escape4E0[] = { &g_vehicleList, &g_calculatedData, &g_carousel, &g_widgetMgr.m_carView.m_visibleSlot, g_feShowCars };


CB3CarouselComponent g_w4E0;

CVec2 g_bddOut;
__declspec(noinline) void BD0D0Caller(CB3CarouselComponent *x)
{
    ALIGN_PROVIDER();
    x->ShowCarName();
}

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int dt)
{
    w->UpdateFrame(dt);
    CB3CarouselComponent *x = &g_w4E0;
    int r = 0;
    if (x->CanStepForward()) r += 1;
    if (x->CanStepBack()) r += 2;
    if (x->CanPageBack()) r += 4;
    if (x->CanPageForward()) r += 8;
    x->BeginStepForward();
    g_carousel.SetColour((char)dt);
    x->Init();
    x->UpdateArrowColours();
    // 0xBDD90 is reached through LayoutVisibleEntries (BeginPageForward below), its only caller in the game: a direct
    // call from here re-homed its index (EDX) on the stack (esc265, from ddc's driver).
    BD0D0Caller(x);
    x->FreeRowSprites();
    x->CB3CarouselComponent::Release();
    x->BeginStepBack();
    LayoutClassName(x);
    r += FeVehicleClassTextId(dt);
    CgsID id = ((CgsID)r << 32) | (unsigned)dt;
    if (FeVehicleAvailable(id)) r += 16;
    r += FeVehicleIndexInClass(id, dt != 0);
    x->PrepareCarSelect(dt, r, dt + 1, dt + 2, dt != 0, r != 0, dt * 3);   // 0x7192a: this=ESI
    x->BeginPageForward();              // 0x71E40: eax = 0x5560F0
    x->BeginPageBack();
    if (CarouselCarHasColours()) r += 32;
    g_carousel.NextColour();
    r += (int)g_carousel.SlotCar(dt);
    return r + x->IsUnlocked(dt);
}
