// Prompt screen C_vt_003ABFEC (config/tu_split.csv tu 201, 0x780D0-0x787C0).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "net/netsession_min.h"
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_onlinePlayers
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next
#include "frontend/screenmgr.h"
#include "frontend/flowscreens.h"
#include "frontend/feheap.h"
#include "frontend/femisc.h"
#include "app/feloader.h"
#include "core/conv.h"
#include "cg1/wstring.h"
#include "score/scoremessage.h"

// The file's own constants, in the game's order (row 206 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const float krHeadlineMoviePlayTime = 254.0f * krSecondsPerFrame; // 0x0056B0A8 8.47514
extern const float krEventMovieSeconds = 300.0f * krSecondsPerFrame;    // 0x0056B0E8 10.01
extern const float krClassTakedownMovieTimeInSeconds = 360.0f * krSecondsPerFrame; // 0x0056B0E0 12.012
extern const float krIntroMovieSeconds = 510.0f * krSecondsPerFrame;    // 0x0056B0F4 17.017

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants206(float r) { return r * krPopupWidth; }

// FUNCTION: 0x000780d0
// Waits for the button prompt (g_widgetMgr+0xE70) to be dismissed, then leaves the screen.
bool C_vt_003ABFEC::PollPrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
    return true;
}

// FUNCTION: 0x00078160 ?Func_78160@C_vt_003ABFEC@@QAE_NXZ
// Phase-5 menu of the entry list at +0x14 (position) / +0x16 (count): accept picks an enabled entry,
// up/down move the position.
bool C_vt_003ABFEC::Func_78160()
{
    char *self = (char *)this;
    if (g_game.input.MenuAccept(0)) {
        unsigned pos = *(unsigned short *)(self + 0x14);
        if (self[0x1C + pos * 8] != 0)
            return true;
        *(int *)(self + 4) = pos;
        bool *netFlag = (bool *)((char *)&g_netSession + 0x9A55);
        if (pos == 3 && !*netFlag) {
            *netFlag = true;
            *(int *)(self + 0x10) = 0;
            const unsigned short **strings = g_textBank->strings;
            const unsigned short *text = strings[0x3E20 / 4];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            // esc62: prompt 2 (0x3EBCA8/AC), as the SetPromptTexts id; [4] matched only the address-masking harness
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2,text, button1, button2, 15, false);
            return true;
        }
        int player = g_game.input.m_b38;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        g_feFade.m_pad = player;
        PlayFeStartSound();
        return true;
    }
    if (g_game.input.MenuUp(0)) {
        unsigned short pos = *(unsigned short *)(self + 0x14);
        if (pos != 0) {
            *(unsigned short *)(self + 0x14) = pos - 1;
            return true;
        }
    }
    if (g_game.input.MenuDown(0)) {
        unsigned short pos = *(unsigned short *)(self + 0x14);
        if (pos + 1 < *(unsigned short *)(self + 0x16))
            *(unsigned short *)(self + 0x14) = pos + 1;
    }
    return true;
}

// FUNCTION: 0x000782c0
// Per-frame update (slot 0): phase 0 polls the prompt, phase 1 runs 0x78160.
void C_vt_003ABFEC::Slot0()
{
    if (g_feFade.m_phase == 5) {
        switch (*(int *)&m_data[0xC]) {
        case 0:
            PollPrompt();
            return;
        case 1:
            Func_78160();
            return;
        }
    }
}

// Per-movie tables of the movie screen (rdata 0x38FE70-0x38FFC0, 0x39DDF0-0x39E978, 0x39FB50), indexed by the
// movie id; the mode `a` of Play picks the table (the flow steps FlowStepA 0x64BD0 pass 1..6 and 8..11).
// The tables of this module are defined here with the game's values: Play's inlined WStrLen(kPlayTextSep) folds its
// first test because the compiler sees that the string is not empty (0x7852C).
extern const int kPlayMovieB[5] = { 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };             // 0x0038FE70 mode 6
extern const int kPlayTextB[5] = { 0xCA5, 0xCA6, 0xCA7, 0xCA8, 0xCA9 };         // 0x0038FE84 mode 6: caption texts
extern const int kPlayArg3[10] = { 1, 1, 1, 2, 2, 2, 0, 1, 0, 0 };              // 0x0038FE98 mode 3: the setup argument
extern const int kPlayMovie3[10] =                                              // 0x0038FEC0 mode 3
    { 0x23, 0x23, 0x23, 0x25, 0x25, 0x25, 0x24, 0x23, 0x24, 0x24 };
extern const int kPlayMovie4[10] =                                              // 0x0038FEE8 mode 4
    { 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F };
extern const int kPlayMovie2[20] =                                              // 0x0038FF10 mode 2
    { 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
      0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43 };
extern const int kPlayMovie1[4] = { 0x44, 0x45, 0x46, 0x47 };                   // 0x0038FF60 mode 1
extern const int kPlayMovie5[10] =                                              // 0x0038FF70 mode 5
    { 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51 };
extern const int kPlayMovieA[3] = { 0x20, 0x21, 0x22 };                         // 0x0038FF98 mode 8
extern const int kPlayTextA[3] = { 0xF90, 0xF90, 0xD3E };                       // 0x0038FFA4 mode 8: title texts
extern const int kPlayHelpA[3] = { 0xC38, 0xC39, 0xF90 };                       // 0x0038FFB0 mode 8: help texts
// 0x0038FFBC mode 5: a run of spaces between the two texts
extern const UTF16 kPlayTextSep[] = { ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0 };
extern const int kPlayText1[];           // 0x0039FB50 mode 1: title text
extern const int g_messageTextIds[];          // 0x0039E978 mode 2: title text
extern const int g_modeTextIdsOn0[];    // 0x0039DDF0
extern const int g_modeTextIdsOn1[];    // 0x0039E8F8
extern const int kPlayText5b[];         // 0x0039DE18 mode 5: the second text
extern const unsigned g_milestoneNeed[10];  // 0x0039DE4C
#define g_fe_4D4248 IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240: the notice style of the last Show)

// Restarts the full-screen fader (g_widgetMgr.m_w0000) in `style`; the same block as C_vt_003AC06C.cpp's
// FeFaderBegin (it realigns the caller's frame `and esp,-16` through a 16-byte object the optimiser deletes).
// esc328: written through a reference local with the layers read as two g_widgetMgr.m_w0000 member reads (the
// esc326 rule, the 0x8B210/0x74C60 form).
static __forceinline void FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = *w;
    int outer = g_widgetMgr.m_w0000.m_layer + 1;
    int inner = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = style;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[inner].mode = 16;
    g_feFade.m_texDict.m_layers[outer].mode = 8;
}

// FUNCTION: 0x000782f0 ?Play@CMovieScreen@@QAE_NHH_N@Z
// h4l: matched by `g_feFade.m_strings.m_next += len` in case 5 and the milestone in a local of its own.
// History before the match: w50f 166 -> 81: cases 1/2/4 set textId and style BEFORE the Func_CA200 call (the game's stores sit between the call's argument load and the call), cases 9/10 modify `movie` itself (`if (movie < 2) movie = 1 - movie; v = movie + 0x23`, no copy `m`: arg already holds the original), case 3 stores textId, style, arg in that order, case 8 sets m_0f before m_fade. Left: the game spills s2 (the kPlayText5b string) to [esp+0x28] with v at [esp+0x2c], frame sub 0x24 against ours 0x14, v/arg slot order; tried w50f: s2 declared before s1 (87 -> worse). w25d 181 -> 166: case 5's `need` is the SAME local as the cases' movie id
// `v` (the game's default arm reads [esp+0x2C], which is also the slot FormatInt(&v, ..) writes: one address-taken local, no `need`);
// the text-heap length is computed before g_feFade.m_strings.m_next is read (the game's `mov esi,[0x559278]` sits after both strlen loops);
// `int arg = movie` after the m_fade store (the game's `mov [esp+0x24],ebx` at 0x78392 is after `movss [esi+8],xmm0`). Left: the game
// spills s2 (kPlayText5b string, EAX when loaded: the base register is its result) to [esp+0x28] before the strlen loops while ours
// keeps it in EDX, so ours has 5 frame slots (sub 0x14) against the game's 6 (sub 0x24); ours loads the milestone value before the
// s2 add. Before w25d: esc522 307 -> 181 with no source change: the three conv-DIFF stand-ins in the driver now have the real bodies' register shapes (Func_154A0 passes its movie block to a noinline ESI-param helper, so this=EDI; Setup stores arg once (EDX); Refresh keeps layer+1 live next to this (EDI)): conv SAME for every callee. Left: frame 0x14 vs 0x24 (the game spills movie to [esp+0x24] after the switch and keeps two string pointers in [esp+0x28]/[esp+0x2c]), the per-case SetHelp argument stores before the CA200 call (ours after). esc328 345 -> 330: FeFaderBegin in the esc326 form (reference local, both layers read from g_widgetMgr.m_w0000, __forceinline); register homes: the game keeps movie in EBX, the constant 5 in EDI and `this` in ESI, with a 0x24 frame; ours has movie in EDI, 5 in EBX, this reloaded from [ebp+8] and a 0x14 frame (the game spills movie/text/style/flag to 0x1B..0x2C); same shape, tables and calls; tried: style=5 in cases 8/9 (constant now kept in a register), 2 builds)
// Starts movie `movie` of kind `a` (1..6, 8..11) on the movie screen (g_screenMgr.m_s37E4): makes it the
// current screen, stops the loader's movie, picks the title/help texts and fade time of the kind, restarts the
// full-screen fader and sets up the caption widgets. b = the button is not needed. movie=EAX, this/a/b on the
// stack (ret 0xC).
bool CMovieScreen::Play(int movie, int a, bool b)
{
    int  textId = 0x547;                // no title text
    int  style = 5;
    bool show = true;
    int  v;                             // esc635: unset for a outside the cases, as in the game (0x7863B)
    SetCurrentScreen(this);
    m_0f = false;
    if (g_fe_4D4244 != 0x18 && g_fe_4D4244 != 1) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
    }
    m_fade = krEventMovieSeconds;
    int arg = movie;                    // w25d: the game stores it here (0x78392), after the m_fade store
    switch (a) {
    case 6:
        textId = kPlayTextB[movie];
        v = kPlayMovieB[movie];
        m_fade = krIntroMovieSeconds;
        show = false;
        break;
    case 1:
        textId = 0x6D4;
        style = 9;
        g_widgetMgr.m_w0D08.Func_CA200(g_textBank->strings[kPlayText1[movie]]);
        v = kPlayMovie1[movie];
        break;
    case 2:
        textId = 0x6D9;
        style = 9;
        g_widgetMgr.m_w0D08.Func_CA200(g_textBank->strings[g_messageTextIds[movie]]);
        m_fade = krClassTakedownMovieTimeInSeconds;
        v = kPlayMovie2[movie];
        break;
    case 3:
        v = kPlayMovie3[movie];
        textId = 0x9A8;
        style = 6;
        arg = kPlayArg3[movie];
        m_fade = krHeadlineMoviePlayTime;
        break;
    case 4:
        textId = 0x6D8;
        style = 6;
        g_widgetMgr.m_w0D08.Func_CA200(g_textBank->strings[g_modeTextIdsOn1[movie]]);
        v = kPlayMovie4[movie];
        break;
    case 5: {
        const UTF16 *name = g_textBank->strings[g_modeTextIdsOn0[movie]];
        const UTF16 *format = g_textBank->strings[kPlayText5b[movie]];
        textId = 0x6D7;
        style = 7;
        int need = g_milestoneNeed[movie];
        int len = WStrLen(name) + WStrLen(kPlayTextSep) + 0x42;
        UTF16 *dst = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += len;            // not `= dst + len`: the game keeps `format` in its stack slot (81 -> 0)
        FormatInt(&need, dst, format);
        WStrCat(dst, kPlayTextSep);
        WStrCat(dst, name);
        g_widgetMgr.m_w0D08.SetHelpOne(dst, 0, krPopupTop);
        v = kPlayMovie5[movie];
        break;
    }
    case 11:
        textId = 0xCA3;
        style = 7;
        v = 0x24;
        break;
    case 10: {
        textId = 0xCA3;
        style = 7;
        if (movie < 2)
            movie = 1 - movie;
        v = movie + 0x23;
        break;
    }
    case 9: {
        textId = 0xCA4;
        style = 5;
        if (movie < 2)
            movie = 1 - movie;
        v = movie + 0x23;
        break;
    }
    case 8:
        textId = kPlayTextA[movie];
        style = 5;
        v = kPlayMovieA[movie];
        if (movie == 2) {
            m_0f = true;
            m_fade = -1.0f;
            show = false;
        } else if (!b) {
            g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[kPlayHelpA[movie]], 0, 80.0f);
        }
        break;
    }
    CB3BackgroundComponent *w = &g_widgetMgr.m_w0000;
    FeFaderBegin(w, 4);
    w->Start(0);
    w->Update();
    g_fe_4D4248 = v;
    if (b) {
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        m_0e = true;
    } else {
        g_widgetMgr.m_w0D80.Func_D4700(0, 3);
        m_0e = false;
        if (show)
            g_widgetMgr.m_w6868.Setup(a, arg);
    }
    if (m_0f)
        g_widgetMgr.m_w7580.Func_C3370(b);
    if (textId == 0x547 || textId == 0xF90)
        FeTitleSetStyle(&g_widgetMgr.m_w0A98, style);
    else
        g_widgetMgr.m_w0A98.SetText(style, g_textBank->strings[textId]);
    g_widgetMgr.m_w0A7C.Refresh();
    m_04 = 0;
    m_0c = false;
    m_0d = false;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
