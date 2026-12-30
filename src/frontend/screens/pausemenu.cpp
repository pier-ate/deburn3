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
#include "vehicle/snapshotbuffer.h"
#include "game/b3game.h"
#include "net/netvoice.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next
#include "score/crashmessage.h"                         // FormatInt
#include "track/racetasks.h"                            // g_turnBasedChallenge
#include "game/eventrequest.h"                         // g_splitScreenStage
#include "core/vec2.h"

// Opens the background in `style` (STYLE_), without its pictures: CB3BackgroundComponent::BeginOpen (frontend/widgetmgr.h)
// written out, which gives other registers here. All of it must stay as it is, the equal arms too.
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();                     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_background.m_layer;
    int hi = layer + 2;
    float off = kMinusOne;                  // -1.0f, no fade running
    w->m_loadingShown = g_frontEndShared.m_loading;
    w->CFeWidget::Prepare();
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
    int hiOffset = lo ? hi * (int)sizeof(g_frontEndShared.m_spritePool.m_layers[0]) : hi * (int)sizeof(g_frontEndShared.m_spritePool.m_layers[0]);
    ((CFeHeapLayer *)((char *)g_frontEndShared.m_spritePool.m_layers + hiOffset))->mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lo].mode = 8;
    return layer;
}

#pragma inline_depth(0)             // ONLY-MATCHING: Max (0x11510) must stay a call here
static __forceinline int ActivateMax(int a, int b)
{
    return Max(a, b);
}
#pragma inline_depth()

// The rules of the running mode. Must stay a helper: 0x85F70 changes without it.
static inline CB3StageLogic *SessionMode() { return g_session->mode; }

// Whether the players take turns; false without a stage or a mode.
static __forceinline bool PlayersTakeTurns()
{
    bool flag = false;
    if (g_session && SessionMode())
        flag = SessionMode()->IsTurnBased();
    return flag;
}

// FUNCTION: 0x00085f70?Activate@CB3PausePage@@QAE_N_N0@Z
// Makes the screen current and builds its menu. The online form (`online`) has seven fixed rows. The other one has RESUME,
// restart (not in Crash Party), restart the Grand Prix (in a series, after its first race), audio, controllers and a last
// row that ends the session, goes back to Crash Nav or quits. The title is "PAUSED", in split screen with the number
// of the player who paused. The online form also builds the voice row and reads the voice state. `slideIn` is false when the
// player comes back from an option screen: then the cursor stays where it was.
bool CB3PausePage::Activate(bool online, bool slideIn)
{
    CB3PausePage *v = this;
    int count = 0;
    MakeCurrent(slideIn);
    v->m_online = online;
    v->m_canEndSession = false;
    v->m_left = false;
    if (slideIn)
        g_frontEndShared.m_inGameMenu = true;
    else
        count = v->m_list.pos;
    CMenuItem *items = v->m_items;
    // The rows of an online game are always the same (ONLINEROW_).
    if (v->m_online) {
        items[0].text = g_textBank->strings[TEXT_RESUME];
        items[0].disabled = false;
        items[0].isNew = false;
        v->m_items[1].text = g_textBank->strings[TEXT_RETIRE];
        v->m_items[1].disabled = false;
        v->m_items[1].isNew = false;
        v->m_items[2].text = g_textBank->strings[TEXT_AUDIO];
        v->m_items[2].disabled = false;
        v->m_items[2].isNew = false;
        v->m_items[3].text = g_textBank->strings[TEXT_CONTROLLERS];
        v->m_items[3].disabled = false;
        v->m_items[3].isNew = false;
        v->m_items[4].text = g_textBank->strings[TEXT_QUIT_TO_LOBBY];
        v->m_items[4].disabled = false;
        v->m_items[4].isNew = false;
        v->m_items[5].text = g_textBank->strings[TEXT_CHANGE_VOICE_OUTPUT];
        v->m_items[5].disabled = false;
        v->m_items[5].isNew = false;
        v->m_items[6].text = g_textBank->strings[g_buddyClient.m_state == BUDDYSTATE_HIDDEN ? TEXT_APPEAR_ONLINE : TEXT_APPEAR_OFFLINE];
        v->m_items[6].disabled = false;
        v->m_items[6].isNew = false;
        v->m_list.pos = count;
        v->m_list.count = 7;
    } else {
        items[0].text = g_textBank->strings[TEXT_RESUME];
        items[0].disabled = false;
        items[0].isNew = false;
        v->m_action[0] = ACTION_RESUME;
        int n = 1;
        if (!PlayersTakeTurns()) {
            items[n].text = g_textBank->strings[TEXT_RESTART];
            items[n].disabled = false;
            items[n].isNew = false;
            v->m_action[n] = n;         // ACTION_RESTART, and below ACTION_RESTART_GP
            n++;
            if (g_session && g_session->owner == (CChallenge *)&g_game.series
                && g_game.series.stage > 0) {
                CMenuItem *item = &v->m_items[n];
                item->text = g_textBank->strings[TEXT_RESTART_GP];
                item->disabled = false;
                item->isNew = false;
                v->m_action[n] = n;
                n++;
            }
        }
        v->m_items[n].text = g_textBank->strings[TEXT_AUDIO];
        v->m_items[n].disabled = false;
        v->m_items[n].isNew = false;
        v->m_action[n] = ACTION_AUDIO;
        n++;
        v->m_items[n].text = g_textBank->strings[TEXT_CONTROLLERS];
        v->m_items[n].disabled = false;
        v->m_items[n].isNew = false;
        v->m_action[n] = ACTION_CONTROLLERS;
        n++;
        // The last row ends the session, goes back to Crash Nav or quits.
        if (g_session && SessionMode()->CanEndEarly()) {
            v->m_canEndSession = true;
            bool none = g_raceState.racerPool[0].progress.finishReason == FINISH_NONE;
            v->m_items[n].text = g_textBank->strings[TEXT_END_SESSION];
            v->m_items[n].disabled = !none;
        } else {
            if (g_session && g_session->owner == (CChallenge *)&g_game.series)
                v->m_items[n].text = g_textBank->strings[TEXT_CRASH_NAV];
            else
                v->m_items[n].text = g_textBank->strings[TEXT_QUIT];
            v->m_items[n].disabled = false;
        }
        v->m_items[n].isNew = false;
        v->m_action[n] = ACTION_QUIT;
        n++;
        v->m_list.pos = count;
        v->m_list.count = n;
    }
    // The heading: "PAUSED", or which player paused.
    const unsigned short *title = g_textBank->strings[TEXT_PAUSED];
    if (!v->m_online && g_session && g_session == &g_splitScreenStage) {
        unsigned short *buf = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        count = ActivateMax(0, g_game.pausedBy);
        if (PlayersTakeTurns())
            count += g_turnBasedChallenge.m_player * 2;
        int number = count + 1;
        FormatInt(&number, buf, g_textBank->strings[TEXT_PAUSED_BY_PLAYER]);
        title = buf;
    }
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, title);
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->m_list, items, false, krScreenWidth, false);
    g_widgetMgr.m_prompts.Prepare(HINT_SELECT | HINT_RESUME | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    FeFaderBegin(&g_widgetMgr.m_background, CB3BackgroundComponent::STYLE_NOTHING);
    v->m_state = STATE_MENU;
    if (v->m_online) {
        BuildVoiceRow(this);
        v->m_voiceMode = g_netComms.m_voiceModeWanted;
        v->m_headset = g_netComms.HasHeadset();
    }
    return true;
}

// Opens the message box with YES and NO under the question `text`.
static __forceinline void ExitMenuPrompt(const unsigned short **strings, const unsigned short *text)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_YES_NO].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].first]];
    if (g_promptButtons[MSGBOX_YES_NO].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_YES_NO, text, button1, button2, ANSWER_NO, false);
    g_sfx.PlaySelect();
}
void BuildVoiceRow(CB3PausePage *screen);
void ToggleOnlinePresence(CB3PausePage *screen);

// FUNCTION: 0x000863f0
// The menu's input while no question is open. On accept it runs the row's action (leave, change
// the voice mode or buddy presence, or open a question); otherwise up/down move
// the cursor, a changed headset state rebuilds the voice row, and START closes the menu.
void UpdatePauseMakeChoice(CB3PausePage *screen, CPad *player)
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    CPad *pl = player;
    CB3PausePage *s = screen;
    const unsigned short **strings;
    // A picks the row.
    if (pl->menu.rep[kMenuSelect].pressed != 0) {
        int idx = s->m_list.pos;
        if (s->m_items[idx].disabled)
            return;
        if (s->m_online) {
            switch (idx) {
            case CB3PausePage::ONLINEROW_RESUME:
                g_frontEndShared.m_result = CFrontEndShared::RESULT_RESUME;
                g_frontEndShared.m_startFlag = true;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
                return;
            case CB3PausePage::ONLINEROW_QUIT_TO_LOBBY:
                s->m_state = CB3PausePage::STATE_ASK_QUIT;
                if (g_launchHostId == g_netSession.m_localPlayerId) {
                    strings = g_textBank->strings;
                    ExitMenuPrompt(strings, strings[TEXT_ASK_LEAVE_ENDS_THIS_SESSION]);
                } else {
                    strings = g_textBank->strings;
                    ExitMenuPrompt(strings, strings[TEXT_ASK_QUIT]);
                }
                return;
            case CB3PausePage::ONLINEROW_RETIRE:
                s->m_state = CB3PausePage::STATE_ASK_RETIRE;
                strings = g_textBank->strings;
                ExitMenuPrompt(strings, strings[TEXT_ASK_RETIRE_PAUSED]);
                return;
            case CB3PausePage::ONLINEROW_AUDIO:
                s->m_left = true;
                g_frontEndShared.m_result = CFrontEndShared::RESULT_SOUND_OPTIONS;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
                return;
            case CB3PausePage::ONLINEROW_VOICE:
                g_netComms.CycleVoiceMode();
                return;
            case CB3PausePage::ONLINEROW_PRESENCE:
                ToggleOnlinePresence(screen);
                return;
            case CB3PausePage::ONLINEROW_CONTROLLERS:
                s->m_left = true;
                g_frontEndShared.m_result = CFrontEndShared::RESULT_PAD_OPTIONS;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
                return;
            default:
                return;
            }
        }
        switch (s->m_action[idx]) {
        case CB3PausePage::ACTION_RESUME:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_RESUME;
            g_frontEndShared.m_startFlag = true;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        case CB3PausePage::ACTION_RESTART:
            s->m_state = CB3PausePage::STATE_ASK_RESTART;
            strings = g_textBank->strings;
            ExitMenuPrompt(strings, strings[TEXT_ASK_RESTART_EVENT]);
            return;
        case CB3PausePage::ACTION_RESTART_GP:
            s->m_state = CB3PausePage::STATE_ASK_RESTART_GP;
            strings = g_textBank->strings;
            ExitMenuPrompt(strings, strings[TEXT_ASK_RESTART_GRAND_PRIX]);
            return;
        case CB3PausePage::ACTION_AUDIO:
            s->m_left = true;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_SOUND_OPTIONS;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        case CB3PausePage::ACTION_CONTROLLERS:
            s->m_left = true;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_PAD_OPTIONS;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        case CB3PausePage::ACTION_QUIT:
            if (s->m_canEndSession) {
                s->m_state = CB3PausePage::STATE_ASK_END_SESSION;
                strings = g_textBank->strings;
                ExitMenuPrompt(strings, strings[TEXT_ASK_END_SESSION]);
            } else {
                int msg = TEXT_ASK_QUIT_EVENT_PAUSED;
                if (g_game.IsInSeries())
                    msg = TEXT_ASK_QUIT_GP_PAUSED;
                s->m_state = CB3PausePage::STATE_ASK_QUIT;
                strings = g_textBank->strings;
                ExitMenuPrompt(strings, strings[msg]);
            }
            return;
        default:
            return;
        }
    }
    if (pl->menu.rep[kMenuUp].pressed != 0) {
        if (s->m_list.pos != 0) {
            s->m_list.pos--;
            return;
        }
    }
    if (pl->menu.rep[kMenuDown].pressed != 0) {
        if (s->m_list.pos + 1 < s->m_list.count) {
            s->m_list.pos++;
            return;
        }
    }
    // Online: a headset that is put in or taken out, or a new voice mode, changes the text of the voice row.
    if (s->m_online) {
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
    // START goes on with the game.
    CPadDevice *pad = pl->device;
    float start = 0.0f;
    if (pad->connected) {
        start = pad->value[kPadStart];
        if (!pad->isDown[kPadStart] || pad->wasDown[kPadStart])
            start = 0.0f;
    }
    if (Abs(start) > 0.15f)
        pl->lastActive = g_audioTime;
    if (start > 0.0f) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_RESUME;
        g_frontEndShared.m_startFlag = true;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
    }
}

// FUNCTION: 0x00086800
// The answer to the question about retiring (online only): NO returns to the menu, YES leaves it.
void CB3PausePage::UpdateRetirePrompt(int player)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case ANSWER_NO:
        m_state = STATE_MENU;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case ANSWER_YES:
        g_frontEndShared.m_result = CFrontEndShared::RESULT_RETIRE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086910
// The answer to the question about quitting the event: as UpdateRetirePrompt, with another result.
void CB3PausePage::UpdateLeavePrompt(int player)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case ANSWER_NO:
        m_state = STATE_MENU;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case ANSWER_YES:
        g_frontEndShared.m_result = CFrontEndShared::RESULT_QUIT_EVENT;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086a20
// The answer to the two questions about starting again: YES to "restart the event" in a Grand Prix that has passed its first
// race runs this race once more, else everything starts again.
void CB3PausePage::UpdateStartAgainPrompt(int player)
{
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case ANSWER_NO:
        m_state = STATE_MENU;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case ANSWER_YES:
        if (g_session && g_session->owner == (CChallenge *)&g_game.series && g_game.series.stage > 0
            && m_state == STATE_ASK_RESTART)
            g_frontEndShared.m_result = CFrontEndShared::RESULT_RESTART_STAGE;
        else
            g_frontEndShared.m_result = CFrontEndShared::RESULT_RESTART;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086b50
// The answer to the question about ending the session: YES retires the first racer, which ends the event, and closes the
// menu, NO returns to the menu.
void CB3PausePage::UpdateEndSessionPrompt(int player)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    const int kResultAccept = ANSWER_YES;
    const int kResultBack = ANSWER_NO;
    switch (g_widgetMgr.m_messageBox.Poll((char)player, true)) {
    case kResultBack:
        m_state = STATE_MENU;
        g_widgetMgr.m_messageBox.DoRelease();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case kResultAccept:
        g_raceState.racerPool[0].Retire(FINISH_FINISHED);
        g_frontEndShared.m_result = CFrontEndShared::RESULT_RESUME;
        g_frontEndShared.m_startFlag = true;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086c60
// Per-frame update while the screen is shown: the menu, or the question that is open (m_state). The menu closes by
// itself when nobody holds the pause any more (pausedBy -1).
void CB3PausePage::Update()
{
    const CB3PausePage *view = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    int player;
    if (view->m_online) {
        player = 0;
    } else {
        player = g_game.pausedBy;
        if (player < 0) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_RESUME;
            g_frontEndShared.m_startFlag = true;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
            return;
        }
    }
    switch (view->m_state) {
    case STATE_MENU:
        UpdatePauseMakeChoice(this, &g_pads[(&g_padOfPlayer1)[(char)player]]);
        break;
    case STATE_ASK_RETIRE:
        UpdateRetirePrompt(player);
        break;
    case STATE_ASK_QUIT:
        UpdateLeavePrompt(player);
        break;
    case STATE_ASK_RESTART:
    case STATE_ASK_RESTART_GP:
        UpdateStartAgainPrompt(player);
        break;
    case STATE_ASK_END_SESSION:
        UpdateEndSessionPrompt(player);
        break;
    case 5:                             // no code sets this state
        break;
    }
}

// FUNCTION: 0x00086d80
void CB3PausePage::Release()
{
    if (!m_left)
        g_frontEndShared.m_inGameMenu = false;
}

// FUNCTION: 0x00086d90
// Rebuilds the sixth row of the menu with the next voice mode's caption (headset / speakers / off;
// headset is skipped without a headset) and lays the list out again, keeping the cursor.
// The last store of `pos` must go through view->m_list, not `list`.
void BuildVoiceRow(CB3PausePage *screen)
{
    CB3PausePage *view = screen;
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
        text = g_textBank->strings[TEXT_VOICE_TO_COMMUNICATOR];
        break;
    case VOICE_SPEAKERS:
        text = g_textBank->strings[TEXT_VOICE_TO_SPEAKER];
        break;
    case VOICE_OFF:
        text = g_textBank->strings[TEXT_VOICE_TO_MUTE];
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
    CB3PausePage *view = screen;
    CFeListPos *list = &view->m_list;
    int pos = list->pos;
    g_widgetMgr.m_vSelect.Release();
    int text;
    if (BUDDYSTATE_HIDDEN == g_buddyClient.m_state) {
        g_buddyClient.m_state = BUDDYSTATE_ONLINE;
        BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
        BuddyApiPresence(g_buddyClient.m_ref, BUDDYSTATE_ONLINE, g_buddyClient.m_hasHeadset, &g_buddyClient, 0);
        text = TEXT_APPEAR_OFFLINE;
    } else {
        g_buddyClient.m_state = BUDDYSTATE_HIDDEN;
        BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
        BuddyApiPresence(g_buddyClient.m_ref, BUDDYSTATE_OFFLINE, g_buddyClient.m_hasHeadset, &g_buddyClient, 0);
        text = TEXT_APPEAR_ONLINE;
    }
    view->m_items[6].text = g_textBank->strings[text];
    view->m_items[6].disabled = false;
    view->m_items[6].isNew = false;
    list->pos = 0;
    list->count = 7;
    view->m_list.pos = pos;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, krScreenWidth, false);
}
