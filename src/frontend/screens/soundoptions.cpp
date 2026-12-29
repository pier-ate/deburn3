// The sound-options screen (g_screenMgr+0x185C): the volumes of the effects and the music ("radio") and the DJ on or off, with
// a sound test while the cursor is on the first row.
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
inline float UnplacedConstants227(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "app/feloadtask.h"
#include "game/savegame.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/felist.h"
#include "frontend/feheap.h"
#include "frontend/voptionsselect.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "game/eventrequest.h"
#include "vehicle/snapshotbuffer.h"
#include "app/racetask.h"
#include "game/input.h"
#include "frontend/flow.h"
#include "net/netsession.h"

extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row
int g_soundMenuTexts[2] = { TEXT_SOUND_OFF, TEXT_SOUND_ON };   // 0x003EAFD0 text numbers of the third row's two choices

// Leaving the screen: where to go next (g_frontEndShared.m_result), its flag, and the restarted timer in the
// fade-out phase (4).
__forceinline void LeaveSoundScreen(int next, bool flag)
{
    g_frontEndShared.m_result = next;
    g_frontEndShared.m_startFlag = flag;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
}

// ONLY-MATCHING: 16-aligns Prepare's stack. Must stay a helper: with the CVec4 in the function itself, FindSound
// (0x1C9E50) takes its parameters in other registers.
static __forceinline void SoundScreenAlign16()
{
    CVec4 align16;
    (void)align16;
}

// FUNCTION: 0x000828f0 ?Prepare@CB3MyBurnoutSettingsAudioPage@@
// Opens the screen: lays out the option rows (in a crash event or an event of two players one row, in an
// online race two, else three), opens the header widgets, starts the speaker or effects test and shows
// the value of every row. `paused`: the screen was opened from the pause menu.
// The walked `row` pointer and the locals `list`, `rows` and `shown` must stay.
bool CB3MyBurnoutSettingsAudioPage::Prepare(bool paused)
{
    CB3MyBurnoutSettingsAudioPage *v = this;
    SoundScreenAlign16();
    SetCurrentScreen(this);
    v->m_accepted = false;
    // The rows: effects volume, radio volume, DJ.
    v->m_mode = MODE_PAUSED_CRASH;
    COption *body = &v->m_body0;
    {
        // ONLY-MATCHING: the equal arms change nothing but the register of this load
        const unsigned short *label = g_textBank->strings[TEXT_EFFECTS_VOLUME];
        body->label = label ? label : label;
    }
    body->kind = OPTION_VOLUME;
    body->choices = 0;
    body->count = 0x13;
    body->disabled = false;
    body->choiceDisabled = 0;
    body->shortened = 0;
    v->m_rows[0] = ROW_EFFECTS;
    int count = 1;
    if (!g_game.IsCrashMode() && !(g_session && g_session == &g_splitScreenStage)) {
        int *row = &v->m_rows[1];
        v->m_mode = MODE_PAUSED_ONLINE;
        v->m_body1.label = g_textBank->strings[TEXT_RADIO_VOLUME];
        v->m_body1.kind = OPTION_VOLUME;
        v->m_body1.choices = 0;
        v->m_body1.count = 0x13;
        v->m_body1.disabled = false;
        v->m_body1.choiceDisabled = 0;
        v->m_body1.shortened = 0;
        count = 2;
        *row++ = ROW_MUSIC;
        if (!g_onlineStage) {
            v->m_mode = MODE_PAUSED_RACE;
            v->m_body2.label = g_textBank->strings[TEXT_DJ];
            v->m_body2.count = 2;
            v->m_body2.choices = g_soundMenuTexts;
            v->m_body2.kind = OPTION_CHOICE;
            v->m_body2.disabled = false;
            v->m_body2.choiceDisabled = 0;
            v->m_body2.shortened = 0;
            *row = ROW_DJ;
            *(volatile int *)&count = 3;        // ONLY-MATCHING: volatile, stored in its stack slot here
            if (!paused)
                v->m_mode = MODE_SETTINGS;
        }
    }
    for (int i = count; i < 3; i++)
        v->m_rows[i] = ROW_NONE;
    CFeListPos *list = &v->m_list;
    int rows = count;
    list->pos = 0;
    list->count = (short)rows;
    // Over a paused event: the background of the pause menu and a sound of the car. In the menus: the speaker test.
    int hints;
    int arrows = PADARROW_ALL;
    switch (v->m_mode) {
    case MODE_PAUSED_CRASH:
        arrows = PADARROW_LEFT_RIGHT;
    case MODE_PAUSED_ONLINE:
    case MODE_PAUSED_RACE: {
        hints = HINT_CANCEL | HINT_CONFIRM | HINT_RESUME | HINT_CHANGE;
        g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[TEXT_AUDIO]);
        CB3BackgroundComponent &fader = g_widgetMgr.m_background;
        int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
        int upperLayer = g_widgetMgr.m_background.m_layer + 2;
        fader.m_loadingShown = g_frontEndShared.m_loading;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = CB3BackgroundComponent::STYLE_NOTHING;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
        g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
        g_sfx.StartEffectsTest();
        break;
    }
    case MODE_SETTINGS:
        hints = HINT_CANCEL | HINT_CONFIRM | HINT_CHANGE;
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_AUDIO]);
        g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
        g_sfx.StartSpeakerTest();
        break;
    }
    // The menu and the values of its rows.
    g_widgetMgr.m_prompts.Prepare(PromptMask(hints, 0), arrows);
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)&v->m_list, 240.0f, &v->m_body0);
    g_widgetMgr.m_promptBar.Refresh();
    int shown = count;
    for (int i = 0; i < shown; i++)
        ShowRowValue(i);
    return true;
}

// FUNCTION: 0x00082bb0 ?Update@CB3MyBurnoutSettingsAudioPage@@UAEXXZ
// Input of the sound options screen. The rows: effects volume (its sound test runs while the cursor is on it),
// music volume, the DJ on or off. Up/down move the cursor, left/right change the row's value (volumes by 5 of 100),
// A keeps the changes, B takes them back; START, from the pause menu, goes straight on with the event.
void CB3MyBurnoutSettingsAudioPage::Update()
{
    CB3MyBurnoutSettingsAudioPage *v = this;
    int row = v->m_rows[v->m_list.pos];
    char who = 0;
    if (row == ROW_EFFECTS) {
        if (v->m_mode != MODE_SETTINGS)
            g_sfx.StartEffectsTest();
        else
            g_sfx.StartSpeakerTest();
    } else {
        g_sfx.m_testTimer = 1;
    }
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    // Over a paused event only the pad that paused it counts.
    if (v->m_mode != MODE_SETTINGS && !g_onlineStage)
        who = (char)g_game.pausedBy;
    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[who]];

    if (pad->menu.rep[kMenuUp].pressed && v->m_list.pos != 0) {
        v->m_list.pos--;
        return;
    }
    if (pad->menu.rep[kMenuDown].pressed && v->m_list.pos + 1 < v->m_list.count) {
        v->m_list.pos++;
        return;
    }
    // Left and right change the value; the flow applies it at once, so that it can be heard.
    if (pad->menu.rep[kMenuLeft].pressed) {
        bool beep = false;
        switch (row) {
        case ROW_DJ:
            if (g_options.djOn-- == 0)
                g_options.djOn = 1;
            beep = true;
            break;
        case ROW_MUSIC:
            if (g_optionMusicVolume >= 5) {
                g_optionMusicVolume -= 5;
                beep = true;
            }
            break;
        case ROW_EFFECTS:
            if (g_effectsVolume > 5) {
                g_effectsVolume -= 5;
                beep = true;
            }
            break;
        }
        if (beep)
            g_sfx.PlayVertical();
        ShowRowValue(v->m_list.pos);
        // 5 is STATEMSG_NOTIFY: the state makes the new volumes heard.
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, CFrontEndShared::RESULT_OPTIONS_CHANGED, 0);
    } else if (pad->menu.rep[kMenuRight].pressed) {
        bool beep = false;
        switch (v->m_list.pos) {
        case ROW_DJ:
            g_options.djOn++;
            if (g_options.djOn > 1)
                g_options.djOn = 0;
            beep = true;
            break;
        case ROW_MUSIC:
            g_optionMusicVolume += 5;
            if (g_optionMusicVolume > 100) {
                g_optionMusicVolume = 100;
                break;
            }
            beep = true;
            break;
        case ROW_EFFECTS:
            g_effectsVolume += 5;
            if (g_effectsVolume > 100) {
                g_effectsVolume = 100;
                break;
            }
            beep = true;
            break;
        }
        if (beep)
            g_sfx.PlayVertical();
        ShowRowValue(v->m_list.pos);
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, CFrontEndShared::RESULT_OPTIONS_CHANGED, 0);
    // A keeps the changes, START too and goes on with a paused event, B takes them back.
    } else if (pad->menu.rep[kMenuSelect].pressed) {
        float fadeTime = g_feFadeDuration;
        v->m_accepted = true;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = fadeTime;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        PlayFeBackSound();
    } else if ((char)pad->StartButton(true)) {
        if (v->m_mode == MODE_SETTINGS) {
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeBackSound();
        } else {
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_RESUME;
            g_frontEndShared.m_startFlag = true;
            PlayFeBackSound();
        }
    } else if (pad->menu.rep[kMenuBack].pressed) {
        v->m_accepted = true;
        g_menuFlow.Notify(CFrontEndShared::RESULT_OPTIONS_UNDONE, 0);
        LeaveSoundScreen(CFrontEndShared::RESULT_BACK, false);
        PlayFeBackSound();
    }
}

// FUNCTION: 0x00082f10
// Ends the sound test in the next frame. Unless A or B closed the screen, the menus over the game (m_inGameMenu) are over
// too.
void CB3MyBurnoutSettingsAudioPage::Release()
{
    g_sfx.m_testTimer = 1;
    if (!m_accepted)
        g_frontEndShared.m_inGameMenu = false;
}

// FUNCTION: 0x00082f30
// Shows the value of option row i (selected by the row's kind) on the sound-options menu. int 0x11 + i of the page is
// m_rows[i], byte 0x39 of the options is djOn.
void CB3MyBurnoutSettingsAudioPage::ShowRowValue(int i)
{
    int value;
    int type;
    int volume;
    switch (((int *)this)[0x11 + i]) {
    case ROW_DJ: {
        unsigned char kind = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
        if (kind == OPTION_ACTION || kind == OPTION_YES_NO)
            return;
        type = kind;
        value = (int)((char *)&g_options)[0x39];
        break;
    }
    case ROW_MUSIC:
        volume = g_optionMusicVolume;
        value = volume / 5;
        g_widgetMgr.m_vOptionsSelect.Items()[i].count = (unsigned char)value;
        type = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
        break;
    case ROW_EFFECTS:
        volume = g_effectsVolume;
        value = volume / 5;
        g_widgetMgr.m_vOptionsSelect.Items()[i].count = (unsigned char)value;
        type = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
        break;
    default:
        return;
    }
    g_widgetMgr.m_vOptionsSelect.SetItem(i, value, krValueColumnX[type]);
}
