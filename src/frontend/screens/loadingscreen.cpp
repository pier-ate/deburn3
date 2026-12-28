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

void __stdcall RenderLoadingFrame(float done);        // 0x0002F650 (radialblur.cpp)
void ShowLoadPicture();                                  // 0x00077BC0

extern const float krBackgroundMenuExtentY;         // 0x0056FDE8 (background.cpp's copy of the screen height)

// ONLY-MATCHING: 16-aligns Activate's stack. Must stay a helper, and the rectangle below must be float pairs, not CVec2:
// otherwise Prepare (0xCB5F0) takes its parameters in other registers.
static __forceinline void FeAlign16Frame()
{
    CONV_ALIGN16_OBJ();
}

// Shows the full-screen fader in its loading style; `backdrop` keeps the picture behind it.
static __forceinline void ShowLoadBackdrop(CB3BackgroundComponent *w, bool backdrop)
{
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    int texId = g_feFade.m_texDict.m_textureId;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = 6;
    w->m_loadingShown = backdrop;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[upperLayer].mode = 0x10;
    g_feFade.m_texDict.m_layers[lowerLayer].mode = 8;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(texId, layer);
    w->m_picture = spr;
    float size[2] = { g_feBackgroundWidth, krBackgroundMenuExtentY };
    float pivot[2] = { 0.0f, 0.0f };
    float anchor[2] = { 0.0f, 0.0f };
    spr->SetupRect((CVec2 *)anchor, (CVec2 *)pivot, (CVec2 *)size, &g_feFade.m_black);
}

// FUNCTION: 0x000778d0 ?Activate@CB3LoadingScreenPage@@QAE_NXZ
// Becomes the current screen and sets up the loading overlay for what is loaded
// (g_eventState): the start of the game only makes the menus begin with the logo films; the way back to the menus shows
// the background with a backdrop; for an event the next picture is read as well.
// The locals `current` and `mode` must stay.
bool CB3LoadingScreenPage::Activate()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    void *current = g_feFade.m_screen;
    if (current == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    int mode = g_eventState;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    FeAlign16Frame();
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    switch (mode) {
    case EVENTSTATE_BOOT:
        g_initialMenuState = kMenuStateLogoVideos;
        break;
    case EVENTSTATE_MENUS:
    case EVENTSTATE_ENDED:
        g_feFade.m_loading = true;
        ShowLoadBackdrop(w, true);
        g_widgetMgr.m_loadingBar.Prepare(0);
        break;
    case EVENTSTATE_STARTED:
        g_feFade.m_carSlotsWait = true;
        ShowLoadBackdrop(w, g_feFade.m_loading);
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
    if (g_feFade.m_carSlotsWait) {
        if (g_carSlots.UpdateLoadPicture()) {
            g_feFade.m_carSlotsWait = false;
            ShowLoadPicture();
        }
    }
    if (g_eventState == EVENTSTATE_BOOT) {
        int count = g_frontEnd.m_loadState;
        float done = (float)count * 0.142857149f;       // the menus are the last fifth of the bar
        done = done * kFifth;
        done = done + kPoint8;
        if (done > 1.0f)
            done = 1.0f;
        RenderLoadingFrame(done);
    }
    if (g_widgetMgr.m_controllerRemoved.m_active)
        g_widgetMgr.m_controllerRemoved.Reset();
}

// 0xEDDC0: sets the widget's detail text from (kind, textId).
bool __stdcall ShowHintPanel(CB3TipComponent *w, int kind, int textId);

// Hint text ids by the number after "CARS" (from 0) / after the other prefixes (from 1) in the picture's name.
// 0x0038FC00 kTextIdsA, 0x0038FC1C kTextIdsCars
static const int kTextIdsA[7] = { 0x8CE,0x8CF, 0x8CD, 0x8D0, 0x8D1, 0x8D3, 0x8D2 };
static const int kTextIdsCars[13] = { 0x8D4, 0x94C, 0x958, 0x95B, 0x937, 0x93A, 0x946, 0x940, 0x92E,
                                      0x931, 0x943, 0x925, 0x928 };

// FUNCTION: 0x00077bc0
// Starts the loading overlay: shows the fader with the loaded picture and its hint text; the picture's name
// begins with GNRL (general), CARS or another kind and a number. m_textureId must be read before the layers,
// these from g_widgetMgr.m_background and not through `w`, and m_picture set before `pos`.
void ShowLoadPicture()
{
    int kind = TIP_PLAYED;
    // The picture as the background.
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    w->m_active = false;
    w->Close();
    int root = g_feFade.m_texDict.m_textureId;
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    w->m_loadingShown = g_feFade.m_loading;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = 5;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[upperLayer].mode = 0x10;
    g_feFade.m_texDict.m_layers[lowerLayer].mode = 8;
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(root, layer);
    CVec4 tint;                         // ONLY-MATCHING: unused, 16-aligns the stack
    tint = g_feFade.m_white;
    CVec2 size(g_feBackgroundWidth, 384.0f);
    CVec2 pivot(0.0f, 0.0f);
    w->m_picture = (CFeSpriteDef *)spr;
    CVec2 pos(0.0f, 64.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_white, (CTexture *)g_carSlots.m_image,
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
            hintId = kTextIdsA[atoi(name + 4) - 1];
            kind = TIP_TITLE_ONLY;
        }
    }
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[textId]);
    ShowHintPanel(&g_widgetMgr.m_tip, kind, hintId);
}
