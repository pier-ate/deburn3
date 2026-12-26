// Attract/intro movie screen C_vt_003ABEFC (config/tu_split.csv tu 202, 0x787C0-0x78D50,
// .CRT$XCU segment 194: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "audio/musicplayer.h"

// esc66 (esc44 wrapper): called straight from Slot0's aligned body, CB3FrontEnd::StreamReady 0x151D0's callee
// CMovieFrame::Create 0x1C9200 (via 0x1C92C0) lost EBX in the final link (tools/ebxhunt.py).
static __forceinline bool MovieStreamReady()
{
    return g_frontEnd.StreamReady();
}

// esc593 (esc577's sublink fix): called straight from Slot0's aligned body, CSfxPlayer::Func_141440 carried the
// aligned context down to FindSound 0x1C9E50, which lost its EBX id in the whole program (keep-ddmin culprit on
// the C_vt_003AD188 path, esc591).
static __forceinline void MovieSkipSound()
{
    g_sfx.Func_141440();
}

// esc680: the accept test as a forwarding inline (esc500 case 2, as NoticeAccept in C_vt_003AC06C.cpp, esc504).
// Written in Slot0, an aligned holder, the ButtonAPressed call re-homes 0x179D0's edge (game EBX) to the stack in the
// whole program (`ebxhunt hunt --ltcgfull 0x179d0:ebx`: this object alone), which also broke its callers 0x25050
// and 0x26D30 (`push 1` for the game's `mov bl,1`). esc502 measured this helper at 93 -> 103 in this harness.
static __forceinline bool MovieAccept()
{
    return g_game.input.MenuAccept(0) || g_game.input.ButtonAPressed(true, 0);
}

// The fader set-up's deleted 16-byte object (the `and esp,-16` frame of Slot0; the sibling notice screen
// 0x871D0 gets it from its FeFaderBegin helper). Call-free, so the callees keep their register parameters (esc311).
static __forceinline void MovieFaderFrame()
{
    CONV_ALIGN16_OBJ();
}

// FUNCTION: 0x000787c0 ?Slot0@C_vt_003ABEFC@@UAEXXZ (f43d 67 -> MATCH: (a) the inlined SetMode(3) is CMusicPlayer::SetModeReread
// (musicplayer.h; 67 -> 19); (b) the camera vectors are the sibling 0x871D0's three CVec2 locals declared size, pivot, anchor
// (the game's slots anchor +0x18, size +0x20, pivot +0x28 and its store order), not an align(16) CFeRect + offset; the
// `and esp,-16` frame comes from MovieFaderFrame's deleted 16-byte object. f43f (whole-program link 8 -> MATCH, harness
// MATCH kept): the four leave stores of the close arm sit inside EACH result arm with the flag first, as in the sibling
// 0x871D0 (the game's `cmp [ebx+4],edi` in front of the hoisted stores; f42l's rule). History: w25d 103 -> 67: (1) the driver's CB3BackgroundComponent::Close stand-in was `m_active = false;
// m_handle = 0`, which made the caller's `m_active = false` before it a dead store (and put the later zero stores through a
// `xor dl,dl` register); the real 0xBA990 reads +8 and writes +0x65..+0x67 only, so the stand-in is opaque (reads m_layer, calls
// g_efOp) and the game's immediate `mov byte [m_active], 0` before the call is back (103 -> 75); (2) the camera rect set up as
// `r.max.x = g_fe_56FD58; offset = {0,0}; r.min.x = 0; r.max.y = 352; r.min.y = 64` (the game's store order, 0x78A0E..) 75 -> 67;
// separate CVec2f locals instead of CFeRect lose the `and esp` frame (301). Left: the inlined SetMode(3) copies the old mode to ESI
// (`mov esi,eax` / `lea eax,[esi-1]`, musicplayer.h: merge item), the three camera locals' slots (game: r at +0x18, offset at +0x28;
// ours offset below r). Before w25d: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py); esc281: g_feFade.m_result = 0 before the m_b38 copy, 146 -> 140; esc502 tried: `MenuAccept(0) || ButtonAPressed(true, 0)` in a static __forceinline helper gives ButtonAPressed 0x179D0 the game's edge=EBX (conv SAME, and the game's `mov [esp+0x18],ebx` this spill appears) but 93 -> 103 (the case-1 fader stores then go through a `xor dl,dl` zero register); a plain `inline` helper was not expanded (111); not kept)
// esc209: CFeCamera::Setup re-declared (out, anchor, colour, pivot, size) and its stand-in given the real body
// (this=ESI, size=ECX, pivot=EDI): 167 -> 151.
// Older: frame and block structure match; register allocation differs (this in ESI not EBX, the SetMode "restarted" flag in BL not a stack slot), most likely because the stand-ins for the loader, widget and music callees do not get the game's conventions
// Per-frame update: 0 load the movie, 1 fade in, 2 play until skipped or done, 3/4 leave.
void C_vt_003ABEFC::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    switch (m_phase) {
    case 0:
        if (!m_keepMusic)
            g_musicPlayer.SetModeReread(3);
        if (!m_movieReady)
            m_movieReady = g_frontEnd.LoadMovie();
        else if (!m_streamReady)
            m_streamReady = MovieStreamReady();
        if (m_streamReady && m_movieReady)
            m_phase = 1;
        break;

    case 1: {
        fader.m_active = false;
        fader.Close();
        int texture = g_feFade.m_texDict.m_textureId;
        int layer = g_widgetMgr.m_w0000.m_layer;
        int lo = g_widgetMgr.m_w0000.m_layer + 1;
        int hi = g_widgetMgr.m_w0000.m_layer + 2;
        fader.m_64 = g_feFade.m_19fd;
        fader.m_fadeTime = -1.0f;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 10;
        fader.m_68 = false;
        g_feFade.m_texDict.m_layers[hi].mode = 0x10;
        g_feFade.m_texDict.m_layers[lo].mode = 8;
        fader.m_67 = true;
        fader.m_66 = true;
        fader.m_fade = 0.0f;
        fader.m_handle = (int)g_feFade.m_texDict.Alloc(texture, layer);
        MovieFaderFrame();
        CVec2 size(g_fe_56FD58, 352.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        FeCameraSetup((CFeSpriteDef *)fader.m_handle, &anchor, &g_feFade.m_white, &pivot, &size, &g_feCamera);
        fader.FadeTo(-1.0f);
        fader.Update();
        fader.m_fadeTime = m_fadeTime;
        m_phase = 2;
        break;
    }

    case 2:
        if (!g_fe_4D4239) {
            if (MovieAccept() && m_skippable) {
                MovieSkipSound();
                m_phase = 4;
                return;
            }
            if (!m_keepMusic)
                return;
            if (!g_widgetMgr.m_w7580.IsDone())
                return;
        }
        m_phase = 3;
        break;

    case 3:
    case 4: {
        fader.m_active = false;
        fader.Close();
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
        g_musicPlayer.SetMode(1);
        int lo = g_widgetMgr.m_w0000.m_layer + 1;
        int hi = g_widgetMgr.m_w0000.m_layer + 2;
        fader.m_64 = g_feFade.m_19fd;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 4;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_feFade.m_texDict.m_layers[hi].mode = 0x10;
        g_feFade.m_texDict.m_layers[lo].mode = 8;
        fader.Start(0);
        fader.Update();
        // f43f: the four leave stores inside each arm, the flag first (see the note above the function)
        if (m_phase == 3) {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = 3;
            g_feFade.m_timer = 0.0f;     // g1: timer first; VC reverses the hoisted pair (the game stores 557A60 first)
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 2;
            g_feFade.m_pad = g_game.input.m_b38;
        } else {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = 3;
            g_feFade.m_timer = 0.0f;
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 0;   // first (esc281: the game stores it between the m_b38 load and its store)
            g_feFade.m_pad = g_game.input.m_b38;
        }
        break;
    }
    }
}
