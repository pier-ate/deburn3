// The pause menu (CB3PausePage), in two forms: the online one with seven fixed rows, among them the voice mode and
// "appear offline", and the offline one, whose rows depend on the event.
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
inline float UnplacedConstants234(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/racers.h"
#include "core/conv.h"
#include "core/rdataconst.h"                            // g_k3B16C0
#include <math.h>
#include "audio/soundmgr.h"
#include "frontend/online/lobbypage.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"
#include "net/netvoice.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"                 // g_feFade.m_strings.m_next
#include "score/scoremessage.h"                         // FormatInt
#include "game/eventrequest.h"                          // g_race.crashSetup2P
#include "core/vec2.h"

// The screen's fields. m_local is wrong: it is set for the online form of the menu. m_action says what each row of the
// other form does, m_61 that its last row retires from the event.
struct CActivateView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[7];             // +0x08
    int         m_state;                // +0x40
    int         m_action[7];            // +0x44
    bool        m_local;                // +0x60
    bool        m_61;                   // +0x61
    bool        m_left;                 // +0x62
    char        m_pad63;
    int         m_voiceMode;            // +0x64
    bool        m_headset;              // +0x68
};

typedef bool (__fastcall *PFN_ActivateSessionBool)(void *);     // a virtual without arguments
static __forceinline bool ActivateSessionBool(void *obj, int offset)
{
    return (*(PFN_ActivateSessionBool *)(*(char **)obj + offset))(obj);
}

// Restarts the full-screen fader in `style` on its two layers. All of it must stay as it is, the equal arms too.
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();                     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_w0000.m_layer;
    int hi = layer + 2;
    float off = g_k3B16C0;                  // -1.0f, no fade running
    w->m_64 = g_feFade.m_19fd;
    w->m_active = true;
    w->m_0B = false;
    int l2 = layer;
    int lo = l2 + 1;
    BLOCK_BORDER(FeFaderBegin_85F70);       // ONLY-MATCHING: keeps the load of m_layers behind the stores above
    w->m_style = style;
    // ONLY-MATCHING: equal arms, here and for hiOffset; they only decide registers
    if (lo > hi && lo > layer)
        w->m_fade = off;
    else
        w->m_fade = off;
    w->m_fadeTime = off;
    w->m_68 = false;
    int hiOffset = lo ? hi * (int)sizeof(g_feFade.m_texDict.m_layers[0]) : hi * (int)sizeof(g_feFade.m_texDict.m_layers[0]);
    ((CFeHeapLayer *)((char *)g_feFade.m_texDict.m_layers + hiOffset))->mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    return layer;
}

// The game-mode object at g_session+0x1B8 as Activate sees it (slots 38 and 53).
class IActivateMode
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37();
    virtual bool Slot38();                      // +0x98
    virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42();
    virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46();
    virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50();
    virtual void V51(); virtual void V52();
    virtual bool Slot53();                      // +0xD4
};
static inline IActivateMode *ActivateMode() { return *(IActivateMode **)((char *)g_session + 0x1B8); }

#pragma inline_depth(0)             // ONLY-MATCHING: Max (0x11510) must stay a call here
static __forceinline int ActivateMax(int a, int b)
{
    return Max(a, b);
}
#pragma inline_depth()

// The session mode's slot 38 flag; false without a session or a mode.
static __forceinline bool ActivateModeFlag38()
{
    bool flag = false;
    if (g_session && ActivateMode())
        flag = ActivateMode()->Slot38();
    return flag;
}

// FUNCTION: 0x00085f70?Activate@CB3PausePage@@QAE_N_N0@Z
// Makes the screen current and builds its menu: the online form lists seven fixed captions, the other
// builds the action table (the third row only in a running series, the last caption by session state),
// captions the title (in the two-player crash game with the local player's number), lays the list out,
// opens the fader and, for the online form, rebuilds the voice row and reads the voice state.
bool CB3PausePage::Activate(bool a, bool instant)
{
    CActivateView *v = (CActivateView *)this;
    int count = 0;
    MakeCurrent(instant);
    v->m_local = a;
    v->m_61 = false;
    v->m_left = false;
    if (instant)
        g_feFade.m_19fe = true;
    else
        count = v->m_list.pos;
    CMenuItem *items = v->m_items;
    if (v->m_local) {
        items[0].text = g_textBank->strings[0x468 / 4];
        items[0].enabled = false;
        items[0].highlight = false;
        v->m_items[1].text = g_textBank->strings[0x46C / 4];
        v->m_items[1].enabled = false;
        v->m_items[1].highlight = false;
        v->m_items[2].text = g_textBank->strings[0x60C / 4];
        v->m_items[2].enabled = false;
        v->m_items[2].highlight = false;
        v->m_items[3].text = g_textBank->strings[0x2B8 / 4];
        v->m_items[3].enabled = false;
        v->m_items[3].highlight = false;
        v->m_items[4].text = g_textBank->strings[0xBCC / 4];
        v->m_items[4].enabled = false;
        v->m_items[4].highlight = false;
        v->m_items[5].text = g_textBank->strings[0x50 / 4];
        v->m_items[5].enabled = false;
        v->m_items[5].highlight = false;
        v->m_items[6].text = g_textBank->strings[g_buddyClient.m_state == BUDDYSTATE_6 ? 0xD5F : 0xD5E];
        v->m_items[6].enabled = false;
        v->m_items[6].highlight = false;
        v->m_list.pos = count;
        v->m_list.count = 7;
    } else {
        items[0].text = g_textBank->strings[0x468 / 4];
        items[0].enabled = false;
        items[0].highlight = false;
        v->m_action[0] = 0;
        int n = 1;
        if (!ActivateModeFlag38()) {
            items[n].text = g_textBank->strings[0x474 / 4];
            items[n].enabled = false;
            items[n].highlight = false;
            v->m_action[n] = n;
            n++;
            if (g_session && *(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series
                && g_game.series.stage > 0) {
                CMenuItem *item = &v->m_items[n];
                item->text = g_textBank->strings[0x2720 / 4];
                item->enabled = false;
                item->highlight = false;
                v->m_action[n] = n;
                n++;
            }
        }
        v->m_items[n].text = g_textBank->strings[0x60C / 4];
        v->m_items[n].enabled = false;
        v->m_items[n].highlight = false;
        v->m_action[n] = 3;
        n++;
        v->m_items[n].text = g_textBank->strings[0x2B8 / 4];
        v->m_items[n].enabled = false;
        v->m_items[n].highlight = false;
        v->m_action[n] = 4;
        n++;
        if (g_session && ActivateMode()->Slot53()) {
            v->m_61 = true;
            bool none = *(int *)((char *)&g_raceState + 0x1124) == 0;
            v->m_items[n].text = g_textBank->strings[0x470 / 4];
            v->m_items[n].enabled = !none;
        } else {
            if (g_session && *(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series)
                v->m_items[n].text = g_textBank->strings[0x480 / 4];
            else
                v->m_items[n].text = g_textBank->strings[0x47C / 4];
            v->m_items[n].enabled = false;
        }
        v->m_items[n].highlight = false;
        v->m_action[n] = 5;
        n++;
        v->m_list.pos = count;
        v->m_list.count = n;
    }
    const unsigned short *title = g_textBank->strings[0x464 / 4];
    if (!v->m_local && g_session && g_session == (CSnapSession *)&g_game.crashSetup2P) {
        unsigned short *buf = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        count = ActivateMax(0, g_game.feLocalPlayer);
        if (ActivateModeFlag38())
            count += *((unsigned char *)&g_game + 0x2E181) * 2;
        int number = count + 1;
        FormatInt(&number, buf, g_textBank->strings[0x2FF0 / 4]);
        title = buf;
    }
    g_widgetMgr.m_w0A98.SetText(5, title);
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->m_list, items, false, krScreenWidth, false);
    g_widgetMgr.m_w0D80.Prepare(0x184, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    FeFaderBegin(&g_widgetMgr.m_w0000, 7);
    v->m_state = 6;
    if (v->m_local) {
        Func_86D90(this);
        v->m_voiceMode = g_netComms.m_voiceModeWanted;
        v->m_headset = g_netComms.HasHeadset();
    }
    return true;
}

// The same fields again, for 0x863F0. m_state is the prompt that is open, 6 for none.
struct CExitMenuView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[7];             // +0x08
    int         m_state;                // +0x40
    int         m_action[7];            // +0x44
    bool        m_local;                // +0x60
    bool        m_61;                   // +0x61
    bool        m_left;                 // +0x62
    char        m_pad63;
    int         m_voiceMode;            // +0x64
    bool        m_headset;              // +0x68
};
// The pad record of the active online player (COnlinePlayerInput): the pad state pointer (+0x04), the
// up/down/accept words and the activity stamp.
struct SExitPad
{
    char  m_pad00[8];
    bool  m_b8;                         // +0x08
    char  m_pad09[0x15 - 0x09];
    bool  m_b15;                        // +0x15
    char  m_pad16[0x31 - 0x16];
    bool  m_b31;                        // +0x31
    char  m_pad32[0x74 - 0x32];
    float m_f74;                        // +0x74 stick value
};
struct SExitPlayer
{
    char     m_pad00[4];
    SExitPad *m_pad;                    // +0x04
    char     m_pad08[0x28 - 0x08];
    short    m_28;                      // +0x28 up
    char     m_pad2a[0x34 - 0x2a];
    short    m_34;                      // +0x34 down
    char     m_pad36[0x4c - 0x36];
    short    m_4C;                      // +0x4C accept
    char     m_pad4e[0x184 - 0x4e];
    float    m_184;                     // +0x184 last stick activity (g_audioTime)
};

// Opens the exit screen's prompt (slot 7) with `text` and the captions of its two buttons.
static __forceinline void ExitMenuPrompt(const unsigned short **strings, const unsigned short *text)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, false);
    g_sfx.Func_141440();
}
void Func_86D90(CB3PausePage *screen);
void Func_86E70(CB3PausePage *screen);

// FUNCTION: 0x000863f0
// The menu's input while no prompt is open (state 6). On accept it runs the row's action (leave, change
// the voice mode or buddy presence, or open a prompt with the two button captions); otherwise up/down move
// the cursor, a changed headset state rebuilds the voice row, and the control behind m_f74 backs out.
void UpdatePauseMakeChoice(CB3PausePage *screen, COnlinePlayerInput *player)
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    SExitPlayer *pl = (SExitPlayer *)player;
    CExitMenuView *s = (CExitMenuView *)screen;
    const unsigned short **strings;
    if (pl->m_4C != 0) {
        int idx = s->m_list.pos;
        if (s->m_items[idx].enabled)
            return;
        if (s->m_local) {
            switch (idx) {
            case 0:
                g_feFade.m_result = 6;
                g_feFade.m_startFlag = true;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                return;
            case 4:
                s->m_state = 0;
                if (g_fe_5A3740 == g_netSession.m_localPlayerId) {
                    strings = g_textBank->strings;
                    ExitMenuPrompt(strings, strings[0x3504 / 4]);
                } else {
                    strings = g_textBank->strings;
                    ExitMenuPrompt(strings, strings[0x48C / 4]);
                }
                return;
            case 1:
                s->m_state = 1;
                strings = g_textBank->strings;
                ExitMenuPrompt(strings, strings[0x488 / 4]);
                return;
            case 2:
                s->m_left = true;
                g_feFade.m_result = 0x4C;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                return;
            case 5:
                g_netComms.CycleVoiceMode();
                return;
            case 6:
                Func_86E70(screen);
                return;
            case 3:
                s->m_left = true;
                g_feFade.m_result = 0x4D;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                return;
            default:
                return;
            }
        }
        switch (s->m_action[idx]) {
        case 0:
            g_feFade.m_result = 6;
            g_feFade.m_startFlag = true;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        case 1:
            s->m_state = 2;
            strings = g_textBank->strings;
            ExitMenuPrompt(strings, strings[0x484 / 4]);
            return;
        case 2:
            s->m_state = 3;
            strings = g_textBank->strings;
            ExitMenuPrompt(strings, strings[0x4F0 / 4]);
            return;
        case 3:
            s->m_left = true;
            g_feFade.m_result = 0x4C;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        case 4:
            s->m_left = true;
            g_feFade.m_result = 0x4D;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        case 5:
            if (s->m_61) {
                s->m_state = 4;
                strings = g_textBank->strings;
                ExitMenuPrompt(strings, strings[0x4C4 / 4]);
            } else {
                int msg = 0x12F;
                if (g_game.Is370())
                    msg = 0x130;
                s->m_state = 0;
                strings = g_textBank->strings;
                ExitMenuPrompt(strings, strings[msg]);
            }
            return;
        default:
            return;
        }
    }
    if (pl->m_28 != 0) {
        if (s->m_list.pos != 0) {
            s->m_list.pos--;
            return;
        }
    }
    if (pl->m_34 != 0) {
        if (s->m_list.pos + 1 < s->m_list.count) {
            s->m_list.pos++;
            return;
        }
    }
    if (s->m_local) {
        if (s->m_voiceMode == g_netComms.m_voiceModeWanted) {
            if (s->m_headset) {
                if (!g_netComms.HasHeadset())
                    goto rebuild;
                if (s->m_headset)
                    goto padCheck;
            }
            if (!g_netComms.HasHeadset())
                goto padCheck;
        }
    rebuild:
        Func_86D90(screen);
        s->m_voiceMode = g_netComms.m_voiceModeWanted;
        s->m_headset = !g_netComms.m_voip ? false : (bool)(((unsigned)VoipLocal(g_netComms.m_voip) >> 6) & 1);
    }
padCheck:
    SExitPad *pad = pl->m_pad;
    float v = 0.0f;
    if (pad->m_b8) {
        v = pad->m_f74;
        if (!pad->m_b31 || pad->m_b15)
            v = 0.0f;
    }
    if (Abs(v) > 0.15f)
        pl->m_184 = g_audioTime;
    if (v > 0.0f) {
        g_feFade.m_result = 6;
        g_feFade.m_startFlag = true;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    }
}

// FUNCTION: 0x00086800
// The answer to prompt 1: "back" (5) returns to the menu (state 6), "accept" (4) leaves with result 9.
void CB3PausePage::UpdateRestartPrompt(int player)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case 5:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        g_feFade.m_result = 9;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086910
// The answer to prompt 0 (leave the event): as UpdateRestartPrompt, but "accept" leaves with result 0xB.
void CB3PausePage::UpdateLeavePrompt(int player)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case 5:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        g_feFade.m_result = 0xb;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086a20
// The answer to prompts 2 and 3 (start again): "accept" leaves with result 8 for prompt 2 in a series that has
// passed its first stage, else with 7.
void CB3PausePage::Func_86A20(int player)
{
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case 5:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        if (g_session && *(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series && g_game.series.stage > 0
            && *(int *)((char *)this + 0x40) == 2)
            g_feFade.m_result = 8;
        else
            g_feFade.m_result = 7;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086b50
// The answer to prompt 4 (retire): "accept" (4) retires the first racer and leaves with result 6,
// "back" (5) returns to the menu.
void CB3PausePage::UpdateRetirePrompt(int player)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    const int kResultAccept = 4;
    const int kResultBack = 5;
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case kResultBack:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case kResultAccept:
        g_raceState.racerPool[0].Retire(1);
        g_feFade.m_result = 6;
        g_feFade.m_startFlag = true;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086c60
// Per-frame update: once the screen is idle (phase 5) the pad's answer is dispatched on the screen state;
// without a local player (-1) the back cue plays and the screen leaves (phase 4).
void CB3PausePage::Slot0()
{
    const CActivateView *view = (const CActivateView *)this;
    if (g_feFade.m_phase != 5)
        return;
    int player;
    if (view->m_local) {
        player = 0;
    } else {
        player = g_game.feLocalPlayer;
        if (player < 0) {
            g_feFade.m_result = 6;
            g_feFade.m_startFlag = true;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            return;
        }
    }
    switch (view->m_state) {
    case 6:
        UpdatePauseMakeChoice(this, &g_onlinePlayers[(&g_onlineActivePlayer)[(char)player]]);
        break;
    case 1:
        UpdateRestartPrompt(player);
        break;
    case 0:
        UpdateLeavePrompt(player);
        break;
    case 2:
    case 3:
        Func_86A20(player);
        break;
    case 4:
        UpdateRetirePrompt(player);
        break;
    case 5:
        break;
    }
}

// FUNCTION: 0x00086d80
void CB3PausePage::Slot1()
{
    if (!m_62)
        g_feFade.m_19fe = false;
}

// The menu part of the screen: the list position (+0x04) and the row array (+0x08, stride 8).
struct CVoiceMenuView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[7];             // +0x08
};

// FUNCTION: 0x00086d90
// Rebuilds the sixth row of the menu with the next voice mode's caption (headset / speakers / off;
// headset is skipped without a headset) and lays the list out again, keeping the cursor.
// The last store of `pos` must go through view->m_list, not `list`.
void Func_86D90(CB3PausePage *screen)
{
    CVoiceMenuView *view = (CVoiceMenuView *)screen;
    int pos = view->m_list.pos;
    g_widgetMgr.m_w0AC4.Release();
    CFeListPos *list = &view->m_list;
    int mode = g_netComms.m_voiceMode + 1;
    if (mode >= 3)
        mode = VOICE_HEADSET;
    if (mode == VOICE_HEADSET && !g_netComms.HasHeadset())
        mode = VOICE_SPEAKERS;
    const unsigned short *text;
    switch (mode) {
    case VOICE_HEADSET:
        text = g_textBank->strings[0x2C0 / 4];
        break;
    case VOICE_SPEAKERS:
        text = g_textBank->strings[0x2BC / 4];
        break;
    case VOICE_OFF:
        text = g_textBank->strings[0x2C4 / 4];
        break;
    }
    view->m_items[5].text = text;
    view->m_items[5].enabled = false;
    view->m_items[5].highlight = false;
    list->pos = 0;
    list->count = 7;
    view->m_list.pos = pos;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, krScreenWidth, false);
}

// FUNCTION: 0x00086e70
// Toggles the buddy client between online and offline presence, captions the seventh row accordingly and
// lays the list out again, keeping the cursor. The last store of `pos` must go through view->m_list.
void Func_86E70(CB3PausePage *screen)
{
    CVoiceMenuView *view = (CVoiceMenuView *) screen;
    CFeListPos *list = &view->m_list;
    int pos = list->pos;
    g_widgetMgr.m_w0AC4.Release();
    int text;
    if (BUDDYSTATE_6 == g_buddyClient.m_state) {
        g_buddyClient.m_state = BUDDYSTATE_ONLINE;
        BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
        BuddyApiPresence(g_buddyClient.m_ref, 1, g_buddyClient.m_presence, &g_buddyClient, 0);
        text = 0xD5E;
    } else {
        g_buddyClient.m_state = BUDDYSTATE_6;
        BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
        BuddyApiPresence(g_buddyClient.m_ref, 0, g_buddyClient.m_presence, &g_buddyClient, 0);
        text = 0xD5F;
    }
    view->m_items[6].text = g_textBank->strings[text];
    view->m_items[6].enabled = false;
    view->m_items[6].highlight = false;
    list->pos = 0;
    list->count = 7;
    view->m_list.pos = pos;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, krScreenWidth, false);
}
