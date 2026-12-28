// The sound-options screen (g_screenMgr+0x185C): the volumes of the effects and the music and a two-way choice, with a
// sound test while the cursor is on the first row.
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
#include "game/raceobj.h"
#include "game/eventrequest.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "game/input.h"
#include "frontend/flow.h"
#include "net/netsession_min.h"

extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type
int g_soundMenuTexts[2] = { 414, 413 };   // 0x003EAFD0 text numbers of the third row's two choices

// Leaving the screen: where to go next (g_feFade.m_result), its flag, and the restarted timer in the
// fade-out phase (4).
__forceinline void LeaveSoundScreen(int next, bool flag)
{
    g_feFade.m_result = next;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 4;
}

// This screen's members: the cursor/count pair, the menu's three rows (two volumes and a choice) and the kind of
// each row.
struct CSoundScreenView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04 cursor and item count (also the header the widget takes)
    COption     m_body0;                // +0x08
    COption     m_body1;                // +0x1C
    COption     m_body2;                // +0x30
    int         m_rows[3];              // +0x44 what each row does (ShowRowValue switches on it)
    int         m_mode;                 // +0x50
    bool        m_leaving;                   // +0x54
};
typedef char CheckSize_SoundScreenView[sizeof(CSoundScreenView) == 0x58 ? 1 : -1];

// ONLY-MATCHING: 16-aligns Prepare's stack. Must stay a helper: with the CVec4 in the function itself, FindSound
// (0x1C9E50) takes its parameters in other registers.
static __forceinline void SoundScreenAlign16()
{
    CVec4 align16;
    (void)align16;
}

// FUNCTION: 0x000828f0 ?Prepare@CB3MyBurnoutSettingsAudioPage@@
// Opens the screen: lays out the option rows (in a replay or a two-player crash game one row, with
// g_onlineStage set two, else three), opens the header widgets, starts the speaker or effects test and shows
// the value of every row. `x` probably says that the screen was opened from the pause menu.
// The walked `row` pointer and the locals `list`, `rows` and `shown` must stay.
bool CB3MyBurnoutSettingsAudioPage::Prepare(bool x)
{
    CSoundScreenView *v = (CSoundScreenView *)this;
    SoundScreenAlign16();
    SetCurrentScreen(this);
    v->m_leaving = false;
    v->m_mode = 0;
    COption *body = &v->m_body0;
    {
        // ONLY-MATCHING: the equal arms change nothing but the register of this load
        const unsigned short *t = g_textBank->strings[0x187];
        body->label = t ? t : t;
    }
    body->kind = OPTION_VOLUME;
    body->choices = 0;
    body->count = 0x13;
    body->disabled = false;
    body->choiceDisabled = 0;
    body->shortened = 0;
    v->m_rows[0] = 0;
    int count = 1;
    if (!g_game.IsCrashMode() && !(g_session && (void *)g_session == (void *)&g_game.crashSetup2P)) {
        int *row = &v->m_rows[1];
        v->m_mode = 1;
        v->m_body1.label = g_textBank->strings[0x186];
        v->m_body1.kind = OPTION_VOLUME;
        v->m_body1.choices = 0;
        v->m_body1.count = 0x13;
        v->m_body1.disabled = false;
        v->m_body1.choiceDisabled = 0;
        v->m_body1.shortened = 0;
        count = 2;
        *row++ = 1;
        if (!g_onlineStage) {
            v->m_mode = 2;
            v->m_body2.label = g_textBank->strings[0x9ED];
            v->m_body2.count = 2;
            v->m_body2.choices = g_soundMenuTexts;
            v->m_body2.kind = OPTION_CHOICE;
            v->m_body2.disabled = false;
            v->m_body2.choiceDisabled = 0;
            v->m_body2.shortened = 0;
            *row = 2;
            *(volatile int *)&count = 3;        // ONLY-MATCHING: volatile, stored in its stack slot here
            if (!x)
                v->m_mode = 3;
        }
    }
    for (int i = count; i < 3; i++)
        v->m_rows[i] = 3;
    CFeListPos *list = &v->m_list;
    int rows = count;
    list->pos = 0;
    list->count = (short)rows;
    int a;
    int c = 0xF;
    switch (v->m_mode) {
    case 0:
        c = 0xC;
    case 1:
    case 2: {
        a = 0x18A;
        g_widgetMgr.m_heading.SetText(5, g_textBank->strings[0x183]);
        CB3BackgroundComponent &fader = g_widgetMgr.m_background;
        int lo = g_widgetMgr.m_background.m_layer + 1;
        int hi = g_widgetMgr.m_background.m_layer + 2;
        fader.m_loadingShown = g_feFade.m_loading;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 7;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_feFade.m_texDict.m_layers[hi].mode = 16;
        g_feFade.m_texDict.m_layers[lo].mode = 8;
        g_sfx.StartEffectsTest();
        break;
    }
    case 3:
        a = 0x10A;
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x183]);
        g_widgetMgr.m_background.Open(0);
        g_sfx.StartSpeakerTest();
        break;
    }
    g_widgetMgr.m_prompts.Prepare(PromptMask(a, 0), c);
    g_widgetMgr.m_vOptionsSelect.OpenList((SMenuHeader *)&v->m_list, 240.0f, &v->m_body0);
    g_widgetMgr.m_promptBar.Refresh();
    int shown = count;
    for (int i = 0; i < shown; i++)
        ShowRowValue(i);
    return true;
}

// FUNCTION: 0x00082bb0 ?Update@CB3MyBurnoutSettingsAudioPage@@UAEXXZ
// Input of the sound options screen. The rows: 0 effects volume (its sound test runs while the cursor is on it),
// 1 music volume, 2 the DJ on or off. Up/down move the cursor, left/right change the row's value (volumes by 5 of 100),
// back, START and one more button leave.
void CB3MyBurnoutSettingsAudioPage::Update()
{
    CSoundScreenView *v = (CSoundScreenView *)this;
    int row = v->m_rows[v->m_list.pos];
    char who = 0;
    if (row == 0) {
        if (v->m_mode != 3)
            g_sfx.StartEffectsTest();
        else
            g_sfx.StartSpeakerTest();
    } else {
        g_sfx.m_testTimer = 1;
    }
    if (g_feFade.m_phase != 5)
        return;
    if (v->m_mode != 3 && !g_onlineStage)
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
    if (pad->menu.rep[kMenuLeft].pressed) {
        bool beep = false;
        switch (row) {
        case 2:
            if (g_options.djOn-- == 0)
                g_options.djOn = 1;
            beep = true;
            break;
        case 1:
            if (g_optionMusicVolume >= 5) {
                g_optionMusicVolume -= 5;
                beep = true;
            }
            break;
        case 0:
            if (g_audioVolumeB > 5) {
                g_audioVolumeB -= 5;
                beep = true;
            }
            break;
        }
        if (beep)
            g_sfx.PlayVertical();
        ShowRowValue(v->m_list.pos);
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x4B, 0);
    } else if (pad->menu.rep[kMenuRight].pressed) {
        bool beep = false;
        switch (v->m_list.pos) {
        case 2:
            g_options.djOn++;
            if (g_options.djOn > 1)
                g_options.djOn = 0;
            beep = true;
            break;
        case 1:
            g_optionMusicVolume += 5;
            if (g_optionMusicVolume > 100) {
                g_optionMusicVolume = 100;
                break;
            }
            beep = true;
            break;
        case 0:
            g_audioVolumeB += 5;
            if (g_audioVolumeB > 100) {
                g_audioVolumeB = 100;
                break;
            }
            beep = true;
            break;
        }
        if (beep)
            g_sfx.PlayVertical();
        ShowRowValue(v->m_list.pos);
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x4B, 0);
    } else if (pad->menu.rep[5].pressed) {
        float t = g_feFadeDuration;
        v->m_leaving = true;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = t;
        g_feFade.m_phase = 4;
        g_feFade.m_pad = g_game.input.acceptPad;
        PlayFeBackSound();
    } else if ((char)pad->StartButton(true)) {
        if (v->m_mode == 3) {
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_pad = g_game.input.acceptPad;
            PlayFeBackSound();
        } else {
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            g_feFade.m_result = 6;
            g_feFade.m_startFlag = true;
            PlayFeBackSound();
        }
    } else if (pad->menu.rep[6].pressed) {
        v->m_leaving = true;
        g_menuFlow.Notify(0x4A, 0);
        LeaveSoundScreen(3, false);
        PlayFeBackSound();
    }
}

// FUNCTION: 0x00082f10
// Restarts the sound-test countdown; the screen's "busy" flag is cleared again unless it is
// being left.
void CB3MyBurnoutSettingsAudioPage::Release()
{
    g_sfx.m_testTimer = 1;
    if (!m_leaving)
        g_feFade.m_inGameMenu = false;
}

// FUNCTION: 0x00082f30
// Shows the value of option row i (selected by the row's kind) on the sound-options menu.
void CB3MyBurnoutSettingsAudioPage::ShowRowValue(int i)
{
    int value;
    int type;
    int volume;
    switch (((int *)this)[0x11 + i]) {
    case 2: {
        unsigned char t = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
        if (t == 0 || t == 6)
            return;
        type = t;
        value = (int)((char *)&g_options)[0x39];
        break;
    }
    case 1:
        volume = g_optionMusicVolume;
        value = volume / 5;
        g_widgetMgr.m_vOptionsSelect.Items()[i].count = (unsigned char)value;
        type = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
        break;
    case 0:
        volume = g_audioVolumeB;
        value = volume / 5;
        g_widgetMgr.m_vOptionsSelect.Items()[i].count = (unsigned char)value;
        type = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
        break;
    default:
        return;
    }
    g_widgetMgr.m_vOptionsSelect.SetItem(i, value, krItemTextCentreX[type]);
}
