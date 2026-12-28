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
#include "core/rdataconst.h"
#include <math.h>
#include "audio/soundmgr.h"
#include "frontend/online/lobbypage.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"
#include "net/netvoice.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"                 // g_feFade.m_strings.m_next
#include "score/scoremessage.h"                         // FormatInt
#include "track/racetasks.h"                            // g_turnBasedChallenge
#include "game/eventrequest.h"                         // g_game.crashSetup2P
#include "core/vec2.h"

// The screen's fields. m_local is wrong: it is set for the online form of the menu. m_action says what each row of the
// other form does, m_retireRow that its last row retires from the event.
struct CActivateView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[7];             // +0x08
    int         m_state;                // +0x40
    int         m_action[7];            // +0x44
    bool        m_local;                // +0x60
    bool        m_retireRow;                   // +0x61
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
    int layer = g_widgetMgr.m_background.m_layer;
    int hi = layer + 2;
    float off = kMinusOne;                  // -1.0f, no fade running
    w->m_loadingShown = g_feFade.m_loading;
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
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown();
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual void GetOfflineGameModeType(); virtual void GetOnlineGameModeType();
    virtual bool IsTurnBased();                      // +0x98
    virtual void IsCooperative(); virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring();
    virtual void GetBoostEarnScale(); virtual void IsRoadRage(); virtual void IsCrashType(); virtual void CanRestart();
    virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered(); virtual void SetGameModeStatusMessageArrived();
    virtual void LeaveLobby(); virtual void AllowRestartButton();
    virtual bool CanEndEarly();                      // +0xD4
};
static inline IActivateMode *ActivateMode() { return (IActivateMode *)g_session->m_mode; }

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
        flag = ActivateMode()->IsTurnBased();
    return flag;
}

// FUNCTION: 0x00085f70?Activate@CB3PausePage@@QAE_N_N0@Z
// Makes the screen current and builds its menu. The online form (`a`) has seven fixed rows. The other one has RESUME,
// restart (not in Crash Party), restart the Grand Prix (in a series, after its first race), audio, controllers and a last
// row that retires, ends the session or quits. The title is "PAUSED", in the two-player crash game with the number
// of the player who paused. The online form also builds the voice row and reads the voice state.
bool CB3PausePage::Activate(bool a, bool instant)
{
    CActivateView *v = (CActivateView *)this;
    int count = 0;
    MakeCurrent(instant);
    v->m_local = a;
    v->m_retireRow = false;
    v->m_left = false;
    if (instant)
        g_feFade.m_inGameMenu = true;
    else
        count = v->m_list.pos;
    CMenuItem *items = v->m_items;
    if (v->m_local) {
        items[0].text = g_textBank->strings[0x468 / 4];
        items[0].disabled = false;
        items[0].isNew = false;
        v->m_items[1].text = g_textBank->strings[0x46C / 4];
        v->m_items[1].disabled = false;
        v->m_items[1].isNew = false;
        v->m_items[2].text = g_textBank->strings[0x60C / 4];
        v->m_items[2].disabled = false;
        v->m_items[2].isNew = false;
        v->m_items[3].text = g_textBank->strings[0x2B8 / 4];
        v->m_items[3].disabled = false;
        v->m_items[3].isNew = false;
        v->m_items[4].text = g_textBank->strings[0xBCC / 4];
        v->m_items[4].disabled = false;
        v->m_items[4].isNew = false;
        v->m_items[5].text = g_textBank->strings[0x50 / 4];
        v->m_items[5].disabled = false;
        v->m_items[5].isNew = false;
        v->m_items[6].text = g_textBank->strings[g_buddyClient.m_state == BUDDYSTATE_6 ? 0xD5F : 0xD5E];
        v->m_items[6].disabled = false;
        v->m_items[6].isNew = false;
        v->m_list.pos = count;
        v->m_list.count = 7;
    } else {
        items[0].text = g_textBank->strings[0x468 / 4];
        items[0].disabled = false;
        items[0].isNew = false;
        v->m_action[0] = 0;
        int n = 1;
        if (!ActivateModeFlag38()) {
            items[n].text = g_textBank->strings[0x474 / 4];
            items[n].disabled = false;
            items[n].isNew = false;
            v->m_action[n] = n;
            n++;
            if (g_session && (void *)g_session->m_owner == (void *)&g_game.series
                && g_game.series.stage > 0) {
                CMenuItem *item = &v->m_items[n];
                item->text = g_textBank->strings[0x2720 / 4];
                item->disabled = false;
                item->isNew = false;
                v->m_action[n] = n;
                n++;
            }
        }
        v->m_items[n].text = g_textBank->strings[0x60C / 4];
        v->m_items[n].disabled = false;
        v->m_items[n].isNew = false;
        v->m_action[n] = 3;
        n++;
        v->m_items[n].text = g_textBank->strings[0x2B8 / 4];
        v->m_items[n].disabled = false;
        v->m_items[n].isNew = false;
        v->m_action[n] = 4;
        n++;
        if (g_session && ActivateMode()->CanEndEarly()) {
            v->m_retireRow = true;
            bool none = g_raceState.racerPool[0].progress.finishReason == 0;
            v->m_items[n].text = g_textBank->strings[0x470 / 4];
            v->m_items[n].disabled = !none;
        } else {
            if (g_session && (void *)g_session->m_owner == (void *)&g_game.series)
                v->m_items[n].text = g_textBank->strings[0x480 / 4];
            else
                v->m_items[n].text = g_textBank->strings[0x47C / 4];
            v->m_items[n].disabled = false;
        }
        v->m_items[n].isNew = false;
        v->m_action[n] = 5;
        n++;
        v->m_list.pos = count;
        v->m_list.count = n;
    }
    const unsigned short *title = g_textBank->strings[0x464 / 4];
    if (!v->m_local && g_session && g_session == (CSnapSession *)&g_game.crashSetup2P) {
        unsigned short *buf = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        count = ActivateMax(0, g_game.pausedBy);
        if (ActivateModeFlag38())
            count += g_turnBasedChallenge.m_race * 2;
        int number = count + 1;
        FormatInt(&number, buf, g_textBank->strings[0x2FF0 / 4]);
        title = buf;
    }
    g_widgetMgr.m_heading.SetText(5, title);
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->m_list, items, false, krScreenWidth, false);
    g_widgetMgr.m_prompts.Prepare(0x184, 3);
    g_widgetMgr.m_promptBar.Refresh();
    FeFaderBegin(&g_widgetMgr.m_background, 7);
    v->m_state = 6;
    if (v->m_local) {
        BuildVoiceRow(this);
        v->m_voiceMode = g_netComms.m_voiceModeWanted;
        v->m_headset = g_netComms.HasHeadset();
    }
    return true;
}

// The same fields again, for 0x863F0. m_state is the prompt that is open: "Are you sure you want to ..." 0 quit, 1 retire,
// 2 restart the event, 3 restart the Grand Prix, 4 end the session; 6 for none.
struct CExitMenuView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[7];             // +0x08
    int         m_state;                // +0x40
    int         m_action[7];            // +0x44
    bool        m_local;                // +0x60
    bool        m_canEndSession;                   // +0x61
    bool        m_left;                 // +0x62
    char        m_pad63;
    int         m_voiceMode;            // +0x64
    bool        m_headset;              // +0x68
};
// The pad record of the active online player (COnlinePlayerInput): the pad's state (+0x04), the up/down/accept words and
// the activity stamp. Of the pad's state only the START button is read here: it closes the menu.
struct SExitPad
{
    char  m_pad00[8];
    bool  m_connected;                         // +0x08
    char  m_pad09[0x15 - 0x09];
    bool  m_wasDown;                        // +0x15
    char  m_pad16[0x31 - 0x16];
    bool  m_isDown;                        // +0x31
    char  m_pad32[0x74 - 0x32];
    float m_pressure;                        // +0x74 how far START is pressed
};
struct SExitPlayer
{
    char     m_pad00[4];
    SExitPad *m_pad;                    // +0x04
    char     m_pad08[0x28 - 0x08];
    short    m_up;                      // +0x28 up
    char     m_pad2a[0x34 - 0x2a];
    short    m_down;                      // +0x34 down
    char     m_pad36[0x4c - 0x36];
    short    m_accept;                      // +0x4C accept
    char     m_pad4e[0x184 - 0x4e];
    float    m_lastInputTime;                     // +0x184 last stick activity (g_audioTime)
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
    g_widgetMgr.m_messageBox.SetPromptTexts(7, text, button1, button2, 5, false);
    g_sfx.PlaySelect();
}
void BuildVoiceRow(CB3PausePage *screen);
void ToggleOnlinePresence(CB3PausePage *screen);

// FUNCTION: 0x000863f0
// The menu's input while no prompt is open (state 6). On accept it runs the row's action (leave, change
// the voice mode or buddy presence, or open a prompt with the two button captions); otherwise up/down move
// the cursor, a changed headset state rebuilds the voice row, and START closes the menu.
// The rows online (m_local): 0 resume, 1 retire, 2 audio, 3 controllers, 4 quit to the lobby, 5 the voice's output,
// 6 appear offline. Otherwise m_action says it: 0 resume, 1 restart, 2 restart the Grand Prix, 3 audio, 4 controllers,
// 5 end the session or quit.
void UpdatePauseMakeChoice(CB3PausePage *screen, COnlinePlayerInput *player)
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    SExitPlayer *pl = (SExitPlayer *)player;
    CExitMenuView *s = (CExitMenuView *)screen;
    const unsigned short **strings;
    if (pl->m_accept != 0) {
        int idx = s->m_list.pos;
        if (s->m_items[idx].disabled)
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
                if (g_hostPlayerId == g_netSession.m_localPlayerId) {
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
                ToggleOnlinePresence(screen);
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
            if (s->m_canEndSession) {
                s->m_state = 4;
                strings = g_textBank->strings;
                ExitMenuPrompt(strings, strings[0x4C4 / 4]);
            } else {
                int msg = 0x12F;
                if (g_game.IsInSeries())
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
    if (pl->m_up != 0) {
        if (s->m_list.pos != 0) {
            s->m_list.pos--;
            return;
        }
    }
    if (pl->m_down != 0) {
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
        BuildVoiceRow(screen);
        s->m_voiceMode = g_netComms.m_voiceModeWanted;
        s->m_headset = !g_netComms.m_voip ? false : (bool)(((unsigned)VoipLocal(g_netComms.m_voip) >> 6) & 1);
    }
padCheck:
    SExitPad *pad = pl->m_pad;
    float v = 0.0f;
    if (pad->m_connected) {
        v = pad->m_pressure;
        if (!pad->m_isDown || pad->m_wasDown)
            v = 0.0f;
    }
    if (Abs(v) > 0.15f)
        pl->m_lastInputTime = g_audioTime;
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
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case 5:
        ((CActivateView *)this)->m_state = 6;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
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
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case 5:
        ((CActivateView *)this)->m_state = 6;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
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
void CB3PausePage::UpdateStartAgainPrompt(int player)
{
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case 5:
        ((CActivateView *)this)->m_state = 6;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        if (g_session && (void *)g_session->m_owner == (void *)&g_game.series && g_game.series.stage > 0
            && ((CActivateView *)this)->m_state == 2)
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
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case kResultBack:
        ((CActivateView *)this)->m_state = 6;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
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
void CB3PausePage::Update()
{
    const CActivateView *view = (const CActivateView *)this;
    if (g_feFade.m_phase != 5)
        return;
    int player;
    if (view->m_local) {
        player = 0;
    } else {
        player = g_game.pausedBy;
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
        UpdateStartAgainPrompt(player);
        break;
    case 4:
        UpdateRetirePrompt(player);
        break;
    case 5:
        break;
    }
}

// FUNCTION: 0x00086d80
void CB3PausePage::Release()
{
    if (!m_left)
        g_feFade.m_inGameMenu = false;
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
void BuildVoiceRow(CB3PausePage *screen)
{
    CVoiceMenuView *view = (CVoiceMenuView *)screen;
    int pos = view->m_list.pos;
    g_widgetMgr.m_vSelect.Release();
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
    view->m_items[5].disabled = false;
    view->m_items[5].isNew = false;
    list->pos = 0;
    list->count = 7;
    view->m_list.pos = pos;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, krScreenWidth, false);
}

// FUNCTION: 0x00086e70
// Toggles the buddy client between online and offline presence, captions the seventh row accordingly and
// lays the list out again, keeping the cursor. The last store of `pos` must go through view->m_list.
void ToggleOnlinePresence(CB3PausePage *screen)
{
    CVoiceMenuView *view = (CVoiceMenuView *) screen;
    CFeListPos *list = &view->m_list;
    int pos = list->pos;
    g_widgetMgr.m_vSelect.Release();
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
    view->m_items[6].disabled = false;
    view->m_items[6].isNew = false;
    list->pos = 0;
    list->count = 7;
    view->m_list.pos = pos;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, krScreenWidth, false);
}
