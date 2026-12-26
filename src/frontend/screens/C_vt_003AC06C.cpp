// The notice / intro-movie screen C_vt_003AC06C (g_screenMgr+0x37F8, 0x55CB88). Two TUs of
// config/tu_split.csv share this file for now: screens_025 (0x86F70-0x871D0, Show) and C_vt_003AC06C
// (0x871D0-0x87600, Slot0). Shown by the menu-flow states C_vt_003AC1E0 (0x67880) and others with text 0xF90
// (the intro movies) or a message text id.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 235 of config/xcu/header_profiles.csv).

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

#define g_fe_4D4248 IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240: the notice style of the last Show)
#define g_fe_4AED44 IN_OBJECT(g_game, 0x7ba4, signed char *)  // 0x004AED44 (g_game+0x7BA4)
extern const float krBackgroundMenuExtentY;     // 0x0056FDE8 (C_vt_003AB4F0.cpp's copy of the screen height)

// esc504: the accept test as a forwarding inline (esc500 case 2): written in Slot0, whose CVec2 locals make it an
// aligned holder, the ButtonAPressed call would re-home 0x179D0's edge (game EBX) to the stack.
static __forceinline bool NoticeAccept()
{
    return g_game.input.MenuAccept(0) || g_game.input.ButtonAPressed(true, 0);
}

// The screen's fields past the vptr (this in ECX).
struct SNoticeScreen
{
    void *vptr;
    int   step;                         // +0x04 Slot0's state: 0 load/stream, 1 set up, 2 wait for a button, 3/4 close
    float value;                        // +0x08 the fade time Show was given
    bool  needButton;                   // +0x0C
    bool  streaming;                    // +0x0D the movie stream is ready (g_frontEnd.StreamReady)
    bool  loaded;                       // +0x0E the movie is loaded (g_frontEnd.LoadMovie)
    bool  message;                      // +0x0F a message text (not the movie text 0xF90)
};

// Restarts the full-screen fader (g_widgetMgr.m_w0000) in `style` on its two heap layers. The same block
// opens every movie/notice screen (0x782F0, 0x787C0, 0x64BD0, 0x86F70), and each of them realigns
// `and esp,-16` with no 16-byte local of its own: the original's helper held a 16-byte object the optimiser
// deleted. Kept in a helper that calls nothing, it realigns the caller without moving the callees'
// EBX parameters to the stack (R11 / esc43; CB5F0's this stays in EBX as in the game).
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    int layer = g_widgetMgr.m_w0000.m_layer;
    int l1 = g_widgetMgr.m_w0000.m_layer + 1;
    int l2 = g_widgetMgr.m_w0000.m_layer + 2;
    w->m_64 = g_feFade.m_19fd;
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

// FUNCTION: 0x00086f70 ?Show@C_vt_003AC06C@@
// esc113: matched once FeFaderBegin reads the fader's m_layer through the global separately for the layer,
// layer+1 and layer+2, in that order (esc112's rule), and Show reads g_feFade.m_texDict.m_textureId before the fader
// block (the game loads it into EDI ahead of the fader stores). Through `w->m_layer` the block stays different.
// this=ECX, textId=EAX, style/arg/value on the stack, ret 0xC.
// Becomes the current screen. Text 0xF90 opens the full-screen backdrop for the intro movies; any other text
// is shown as a message in the caption widget. Returns true. The backdrop's rectangle is three plain float
// pairs: CVec2 locals (forced 8-alignment) in this body would move CB5F0's this=EBX onto the stack (R11).
bool C_vt_003AC06C::Show(int textId, int style, bool arg, float value)
{
    SNoticeScreen *s = (SNoticeScreen *)this;
    SetCurrentScreen(this);
    if (g_fe_4D4244 != 0x18 && g_fe_4D4244 != 1) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
    }
    g_fe_4D4248 = style;
    s->step = 0;
    s->needButton = arg;
    s->streaming = false;
    s->loaded = false;
    bool message = textId != 0xF90;
    s->message = message;
    s->value = value;
    CB3BackgroundComponent *w = &g_widgetMgr.m_w0000;
    if (message) {
        g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[textId]);
        g_widgetMgr.m_w0A7C.Refresh();
        FeFaderBegin(w, 4);
        w->Start(0);
        w->Update();
        if (s->needButton)
            g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    } else {
        int tex = g_feFade.m_texDict.m_textureId;
        int layer = FeFaderBegin(w, 3);
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, layer);
        w->m_handle = (int)spr;
        float size[2] = { g_fe_56FD58, krBackgroundMenuExtentY };
        float pivot[2] = { 0.0f, 0.0f };
        float anchor[2] = { 0.0f, 0.0f };
        spr->SetupRect((CVec2 *)anchor, (CVec2 *)pivot, (CVec2 *)size, &g_feFade.m_black);
        g_widgetMgr.m_w0F08.Func_CB5F0(0);
    }
    return true;
}

// esc66 (esc44 wrapper): called straight from Slot0's aligned body, CB3FrontEnd::StreamReady 0x151D0's callee
// CMovieFrame::Create 0x1C9200 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline bool SaveStreamReady()
{
    return g_frontEnd.StreamReady();
}

static __forceinline void NoticeAcceptCue()
{
    g_sfx.Func_141440();
}

// FUNCTION: 0x000871d0 ?Slot0@C_vt_003AC06C@@UAEXXZ (f43d 43 -> MATCH: the inlined music-mode change is CMusicPlayer::SetModeReread (musicplayer.h: `old` set after `restarted`, the no-change test reads the member again; one load, copied to ESI: the game's `mov esi,eax` .. `lea eax,[esi-1]`). History: MVP draft from the disassembly; this=ECX; esc504: NoticeAccept wrapper, ButtonAPressed conv SAME, 57 -> 43; left: the inlined SetMode(0) copies the old mode (game `mov esi,eax` ... `lea eax,[esi-1]`, ours `dec eax`; 0x787C0 has the same, the matched SetMode(0) users 0x14860/0x14D80/0x67880/0x6C280/0x8D790 use `dec eax`), the rest are jump offsets from those 4 bytes)
// f43f (whole-program link 8 -> MATCH, harness MATCH kept): the close arm's four leave stores (flag, phase, 557A60,
// timer) are written inside EACH result arm, not once in front of the `step == 3` test: the game emits them between
// `cmp [ebx+4],esi` and its `jne` (hoisted out of both arms; f42l's rule), the link keeps a store in front of the
// test in front of the compare. In the arms the flag is written first: VC emits the hoisted pair as phase, flag (with
// phase first in the source the byte store comes out first, 6, in the harness and the link alike).
// f9d: the out-of-line SetMode 0x154110 compares with `cmp eax,[esi+0x5F8]` (m_mode re-read although `old` is in
// ECX), but `if (m_mode == mode)` in the header's inline is worse here (a second load of the mode into ECX and `cmp ecx,edi`, still `dec eax`): reverted.
// esc209: CFeCamera::Setup re-declared (out, anchor, colour, pivot, size), stand-in added in the driver (it was
// unresolved, so all-stack): 311 -> 305.
// Per-frame step while the screen is current (phase 5): 0 stops the front-end music and waits for the movie
// to load and its stream to start; 1 opens the backdrop (message: a 64..352 box) or, for the movie, the plain
// fade; 2 waits for a button when Show asked for one (or for the movie's end flag 0x4D4239); 3/4 close the
// screen and the movie and report the result (3 = finished, 4 = skipped).
void C_vt_003AC06C::Slot0()
{
    SNoticeScreen *s = (SNoticeScreen *)this;
    if (g_feFade.m_phase != 5)
        return;
    CB3BackgroundComponent *w = &g_widgetMgr.m_w0000;
    switch (s->step) {
    case 0:
        g_musicPlayer.SetModeReread(0);
        if (!s->loaded)
            s->loaded = g_frontEnd.LoadMovie();
        else if (!s->streaming)
            s->streaming = SaveStreamReady();
        if (s->streaming && s->loaded)
            s->step = 1;
        return;
    case 1:
        w->m_active = false;
        w->Close();
        if (s->message) {
            int textureId = g_feFade.m_texDict.m_textureId;
            int layer = FeFaderBegin(w, 10);
            w->m_67 = true;
            w->m_66 = true;
            w->m_fade = 0.0f;
            CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(textureId, layer);
            w->m_handle = (int)spr;
            CVec2 size(g_fe_56FD58, 352.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            FeCameraSetup(spr, &anchor, &g_feFade.m_white, &pivot, &size, &g_feCamera);
            w->FadeTo(-1.0f);
            w->Update();
            w->m_fadeTime = s->value;
        } else {
            g_widgetMgr.m_w0F08.Release();
            w->Open(2);
        }
        s->step = 2;
        return;
    case 2:
        if (g_fe_4D4239) {
            s->step = 3;
            return;
        }
        if (NoticeAccept() && s->needButton) {
            int st = g_fe_4D4248;
            if (st != 0 && st != 1 && st != 2 && st != 3 && st != 4 && st != 5 && st != 6 && st != 7 && st != 8 && st != 9)
                NoticeAcceptCue();
            s->step = 4;
        }
        return;
    case 3:
    case 4:
        w->m_active = false;
        w->Close();
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
        w->Open(3);
        if (s->step == 3) {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = 3;
            g_feFade.m_timer = 0.0f;     // g1: timer first; VC reverses the hoisted pair (the game stores 557A60 first)
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 2;
            g_feFade.m_pad = g_fe_4AED44;
        } else {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = 3;
            g_feFade.m_timer = 0.0f;
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 0;
            g_feFade.m_pad = g_fe_4AED44;
        }
        return;
    }
}
