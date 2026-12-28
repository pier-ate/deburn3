// The screen that plays a film (CB3PlayVideoPage, g_screenMgr+0x37F8, 0x55CB88): the logos and the title film at the start, and
// the training films. The names here call it a "notice" or "message", but both kinds are films:
//  - with text 0xF90 (no text) the film fills the screen;
//  - with any other text ("RACE TRAINING", "CRASH TRAINING") the film is 352 lines high, with the text as heading.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants235(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "frontend/fescreen.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/femisc.h"
#include "app/feloader.h"
#include "audio/musicplayer.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "core/textbank.h"

#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240: the film, an index into the names in app/feloadtask.cpp)
#define g_acceptPad IN_OBJECT(g_game, 0x7ba4, signed char *)  // 0x004AED44 (g_game+0x7BA4)
extern const float krBackgroundMenuExtentY;     // 0x0056FDE8 (background.cpp's copy of the screen height)

// Update must call StartButtonPressed through this helper: called directly, it takes its parameters in other registers.
static __forceinline bool NoticeAccept()
{
    return g_game.input.MenuAccept(0) || g_game.input.StartButtonPressed(true, 0);
}

// The screen's fields.
struct SNoticeScreen
{
    void *vptr;
    int   step;                         // +0x04 Update's state: 0 load/stream, 1 set up, 2 wait for a button, 3/4 close
    float value;                        // +0x08 the time after which the picture fades (the film's length)
    bool  needButton;                   // +0x0C a button may end the film
    bool  streaming;                    // +0x0D the movie stream is ready (g_frontEnd.StreamReady)
    bool  loaded;                       // +0x0E the movie is loaded (g_frontEnd.LoadMovie)
    bool  message;                      // +0x0F a training film: it has a heading
};

// Restarts the full-screen fader (g_widgetMgr.m_background) in `style` on its two layers. The same block
// opens every movie/notice screen (0x782F0, 0x787C0, 0x64BD0, 0x86F70). The layers must be read from
// g_widgetMgr.m_background, not through `w`.
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_background.m_layer;
    int l1 = g_widgetMgr.m_background.m_layer + 1;
    int l2 = g_widgetMgr.m_background.m_layer + 2;
    w->m_loadingShown = g_feFade.m_loading;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[l2].mode = 16;
    g_feFade.m_texDict.m_layers[l1].mode = 8;
    return layer;
}

// FUNCTION: 0x00086f70 ?Show@CB3PlayVideoPage@@
// Becomes the current screen and chooses film number `style`; Update loads and plays it. textId: the heading, 0xF90 for a
// film over the whole screen; `arg`: a button may end the film; `value`: its length in seconds. Returns true. The
// backdrop's rectangle must be float pairs, not CVec2, and its texture must be read before FeFaderBegin.
bool CB3PlayVideoPage::Show(int textId, int style, bool arg, float value)
{
    SNoticeScreen *s = (SNoticeScreen *)this;
    SetCurrentScreen(this);
    if (g_movieState != 0x18 && g_movieState != 1) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
    }
    g_movieNumber = style;
    s->step = 0;
    s->needButton = arg;
    s->streaming = false;
    s->loaded = false;
    bool message = textId != 0xF90;
    s->message = message;
    s->value = value;
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    if (message) {
        g_widgetMgr.m_heading.SetText(5, g_textBank->strings[textId]);
        g_widgetMgr.m_promptBar.Refresh();
        FeFaderBegin(w, 4);
        w->Start(0);
        w->LayPattern();
        if (s->needButton)
            g_widgetMgr.m_prompts.Prepare(0x10, 3);
    } else {
        int tex = g_feFade.m_texDict.m_textureId;
        int layer = FeFaderBegin(w, 3);
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, layer);
        w->m_picture = spr;
        float size[2] = { g_feBackgroundWidth, krBackgroundMenuExtentY };
        float pivot[2] = { 0.0f, 0.0f };
        float anchor[2] = { 0.0f, 0.0f };
        spr->SetupRect((CVec2 *)anchor, (CVec2 *)pivot, (CVec2 *)size, &g_feFade.m_black);
        g_widgetMgr.m_loadingBar.Prepare(0);
    }
    return true;
}

// Update must call StreamReady (0x151D0) through this helper: called directly, CMovieFrame::Create (0x1C9200) below it
// takes its parameters in other registers.
static __forceinline bool VideoStreamReady()
{
    return g_frontEnd.StreamReady();
}

static __forceinline void NoticeAcceptCue()
{
    g_sfx.PlaySelect();
}

// FUNCTION: 0x000871d0 ?Update@CB3PlayVideoPage@@UAEXXZ
// Per-frame step while the screen is current (phase 5): 0 stops the front-end music and waits for the movie
// to load and its stream to start; 1 shows it (a training film between two bars, 352 lines high) or, for a film
// over the whole screen, opens the plain fade; 2 waits for the film's end (flag 0x4D4239), or for a button if Show allowed
// it; 3/4 close the screen and the film and report the result (3 = finished, 4 = skipped). The equal stores in both result
// arms at the end, and their order, must stay.
void CB3PlayVideoPage::Update()
{
    SNoticeScreen *s = (SNoticeScreen *)this;
    if (g_feFade.m_phase != 5)
        return;
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    switch (s->step) {
    case 0:
        g_musicPlayer.SetModeReread(0);
        if (!s->loaded)
            s->loaded = g_frontEnd.LoadMovie();
        else if (!s->streaming)
            s->streaming = VideoStreamReady();
        if (s->streaming && s->loaded)
            s->step = 1;
        return;
    case 1:
        w->m_active = false;
        w->Close();
        if (s->message) {
            int textureId = g_feFade.m_texDict.m_textureId;
            int layer = FeFaderBegin(w, 10);
            w->m_movieStarted = true;
            w->m_movieLoaded = true;
            w->m_fade = 0.0f;
            CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(textureId, layer);
            w->m_picture = spr;
            CVec2 size(g_feBackgroundWidth, 352.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            FeCameraSetup(spr, &anchor, &g_feFade.m_white, &pivot, &size, &g_feCamera);
            w->FadeTo(-1.0f);
            w->LayPattern();
            w->m_fadeTime = s->value;
        } else {
            g_widgetMgr.m_loadingBar.Release();
            w->Open(2);
        }
        s->step = 2;
        return;
    case 2:
        if (g_movieFinished) {
            s->step = 3;
            return;
        }
        if (NoticeAccept() && s->needButton) {
            int st = g_movieNumber;
            if (st != 0 && st != 1 && st != 2 && st != 3 && st != 4 && st != 5 && st != 6 && st != 7 && st != 8 && st != 9)
                NoticeAcceptCue();
            s->step = 4;
        }
        return;
    case 3:
    case 4:
        w->m_active = false;
        w->Close();
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
        w->Open(3);
        if (s->step == 3) {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = 3;
            g_feFade.m_timer = 0.0f;     // must be set before m_progress
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 2;
            g_feFade.m_pad = g_acceptPad;
        } else {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = 3;
            g_feFade.m_timer = 0.0f;
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 0;
            g_feFade.m_pad = g_acceptPad;
        }
        return;
    }
}
