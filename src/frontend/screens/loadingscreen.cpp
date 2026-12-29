// The loading screen (CB3LoadingScreenPage): one of the pictures of Data\LoadScrn.bin with a hint that belongs to it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"

// The file's own constants, in the game's order: the tables further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants204(float r) { return r * krPopupWidth; }
#include "core/rdataconst.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/flow.h"
#include "game/eventrequest.h"
#include "game/b3game.h"
#include "core/conv.h"
#include "frontend/randomunlock.h"      // g_feRandom
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/scrollbar.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include "track/texdict.h"              // CTexture
#include <string.h>
#include <stdlib.h>

void __stdcall RenderLoadingFrame(float done);        // 0x0002F650 (render/viewsetup.cpp)
void ShowLoadPicture();                                  // 0x00077BC0, below

extern const float krBackgroundMenuExtentY;         // 0x0056FDE8 (background.cpp's copy of the screen height)

// ONLY-MATCHING: 16-aligns Activate's stack. Must stay a helper, and the rectangle below must be float pairs, not CVec2:
// otherwise Prepare (0xCB5F0) takes its parameters in other registers.
static __forceinline void FeAlign16Frame()
{
    CONV_ALIGN16_OBJ();
}

// Makes the background a black rectangle over the whole screen. `backdrop` goes into m_loadingShown, which has no effect in
// this style. (The layers' modes: 0x10 = textures repeat, 8 = no filter; CFeHeapLayer in frontend/fefade.h.)
static __forceinline void ShowLoadBackdrop(CB3BackgroundComponent *w, bool backdrop)
{
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = 6;                     // the same as STYLE_BLACK
    w->m_loadingShown = backdrop;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    w->m_picture = spr;
    float size[2] = { g_feBackgroundWidth, krBackgroundMenuExtentY };
    float pivot[2] = { 0.0f, 0.0f };
    float anchor[2] = { 0.0f, 0.0f };
    spr->SetupRect((CVec2 *)anchor, (CVec2 *)pivot, (CVec2 *)size, &g_frontEndShared.m_black);
}

// FUNCTION: 0x000778d0 ?Activate@CB3LoadingScreenPage@@QAE_NXZ
// Becomes the current screen and sets up what is seen, by what is loaded (g_eventState):
//  - the start of the game: nothing here, Update draws the bar; the menus will begin with the logo films;
//  - the menus, or the world for a replay: black with the loading bar;
//  - an event: the same, until Update has the next picture of Data\LoadScrn.bin and shows it.
// The locals `current` and `mode` must stay.
bool CB3LoadingScreenPage::Activate()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    void *current = g_frontEndShared.m_screen;
    if (current == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    int mode = g_eventState;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    FeAlign16Frame();
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    switch (mode) {
    case EVENTSTATE_BOOT:
        g_initialMenuState = kMenuStateLogoVideos;
        break;
    case EVENTSTATE_MENUS:
    case EVENTSTATE_ENDED:
        g_frontEndShared.m_loading = true;
        ShowLoadBackdrop(w, true);
        g_widgetMgr.m_loadingBar.Prepare(0);
        break;
    case EVENTSTATE_STARTED:
        g_frontEndShared.m_loadPictureWait = true;
        ShowLoadBackdrop(w, g_frontEndShared.m_loading);
        g_widgetMgr.m_loadingBar.Prepare(1);
        break;
    }
    return true;
}

// FUNCTION: 0x00077b20
// Per-frame update: shows the picture once it has been read, draws the progress while the game starts, and takes a
// "controller removed" message down.
void CB3LoadingScreenPage::Update()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    if (g_frontEndShared.m_loadPictureWait) {
        if (g_carSlots.UpdateLoadPicture()) {
            g_frontEndShared.m_loadPictureWait = false;
            ShowLoadPicture();
        }
    }
    if (g_eventState == EVENTSTATE_BOOT) {
        int count = g_frontEnd.m_loadState;
        // The menus are the last fifth of the bar, full from the seventh step on. Before them, in main(), the bar has crept up
        // to three quarters by itself.
        float done = (float)count * 0.142857149f;
        done = done * kFifth;
        done = done + kPoint8;
        if (done > 1.0f)
            done = 1.0f;
        RenderLoadingFrame(done);
    }
    if (g_widgetMgr.m_controllerRemoved.m_active)
        g_widgetMgr.m_controllerRemoved.Reset();
}

bool __stdcall ShowHintPanel(CB3TipComponent *w, int kind, int textId);     // 0x000EDDC0 (widgets/tip.cpp), kind = TIP_

// The hints by the number in the picture's name (texts of the game's text bank).
// 0x0038FC00: a track, numbers from 1.
static const int kTrackHintTexts[7] =
{
    0x8CE,                              // KINGS OF THE ROAD?
    0x8CF,                              // MOUNTAIN PARKWAY?
    0x8CD,                              // LAKESIDE GETAWAY?
    0x8D0,                              // FROZEN PEAK?
    0x8D1,                              // COASTAL DREAM?
    0x8D3,                              // CONTINENTAL RUN?
    0x8D2                               // ALPINE EXPRESSWAY?
};
// 0x0038FC1C: a car ("CARS"), numbers from 0; a hint of three texts, the name and two lines.
static const int kTextIdsCars[13] =
{
    0x8D4,                              // TROPICAL DRIVE?, a track; it is not known whether there is a picture CARS00
    0x94C,                              // 4WD HEAVY DUTY?
    0x958,                              // LONGNOSE CAB?
    0x95B,                              // CITY BUS?
    0x937,                              // MUSCLE PROTOTYPE?
    0x93A,                              // COUPE PROTOTYPE?
    0x946,                              // 4WD RACER?
    0x940,                              // SUPER PROTOTYPE?
    0x92E,                              // CUSTOM COUPE ULTIMATE?
    0x931,                              // EURO CIRCUIT RACER?
    0x943,                              // CLASSIC HOTROD?
    0x925,                              // FIRETRUCK?
    0x928                               // WORLD CIRCUIT RACER?
};

// FUNCTION: 0x00077bc0
// Puts the picture that was read in the place of the black, with a heading ("HAVE YOU DRIVEN ..") and the hint that belongs to
// it. The picture's name is a kind of four letters and a number: GNRL (general), CARS, or anything else for a track.
// m_rootNode must be read before the layers, these from g_widgetMgr.m_background and not through `w`, and m_picture set
// before `pos`.
void ShowLoadPicture()
{
    int kind = TIP_PLAYED;
    // The picture as the background.
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    w->m_active = false;
    w->Close();
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    w->m_loadingShown = g_frontEndShared.m_loading;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = CB3BackgroundComponent::STYLE_STILL_PICTURE;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    CFeSprite *spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    CVec4 tint;                         // ONLY-MATCHING: unused, 16-aligns the stack
    tint = g_frontEndShared.m_white;
    CVec2 size(g_feBackgroundWidth, 384.0f);
    CVec2 pivot(0.0f, 0.0f);
    w->m_picture = (CFeSpriteDef *)spr;
    CVec2 pos(0.0f, 64.0f);
    spr->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white, (CTexture *)g_carSlots.m_image,
                  &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);
    w->FadeTo(-1.0f);
    w->FadePatternTo(-1.0f);
    // The hint that belongs to it: about a car, a track ("KINGS OF THE ROAD?"), or any one.
    const char *name = ((CTexture *)g_carSlots.m_image)->name;
    int textId, hintId;
    if (strncmp(name, "GNRL", 4) == 0) {
        if (g_feRandom.Int() & 1) {
            hintId = textId = TEXT_HAVE_YOU_TRIED;
            kind = TIP_TRIED;
        } else {
            hintId = textId = TEXT_HAVE_YOU_PLAYED;
        }
    } else {
        if (strncmp(name, "CARS", 4) == 0) {
            textId = TEXT_HAVE_YOU_DRIVEN;
            hintId = kTextIdsCars[atoi(name + 4)];
            kind = TIP_TEXT;
        } else {
            textId = TEXT_HAVE_YOU_DRIVEN;
            hintId = kTrackHintTexts[atoi(name + 4) - 1];
            kind = TIP_TITLE_ONLY;
        }
    }
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[textId]);
    ShowHintPanel(&g_widgetMgr.m_tip, kind, hintId);
}
