// The title screen (CB3TitleScreenPage): waits for START, and leaves by itself after 90 s without input.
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
#include "cg1/xnetlink.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/connecting.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "game/b3game.h"
#include "core/textbank.h"
#include "frontend/fetitle.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"                  // g_pads

// The file's own constants, in the game's order.
const float krAttractIdleSeconds = 90.0f;
const float krAcceptDelaySeconds = 2.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants245(float r) { return r * krPopupWidth; }

// FUNCTION: 0x0008d760
// Whether the game was started to accept an invitation of an online friend; true only the first time it is asked. The network
// start-up sets both flags (cg1/online/xnetlink.cpp). One caller (0x8DB83, g_xnetLink).
int XNetLinkTakePending(CXNetLink *link)
{
    bool pending = link->m_invitePending;
    link->m_invitePending = false;
    if (link->m_startedByInvite && pending)
        return 1;
    return 0;
}

extern const float krBarTitleSlidePixels;  // 0x005707B0
extern const float krBarTitleOutY;  // 0x005707EC

// PrepareTitleScreenPage must call SetupFull and Prepare through these two helpers: called directly, they take their parameters
// in other registers.
static __forceinline void SplashSetupFullW(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot)
{
    ((CFeTitleSprite *)spr)->SetupFull(anchor, pivot);
}

static __forceinline bool SplashRealignW(CB3TitleScreenComponent *w)
{
    return w->Prepare();
}

// FUNCTION: 0x0008d790 ?PrepareTitleScreenPage@@YG_NPAVCB3TitleScreenPage@@@Z
// Opens the title screen: makes it the current screen, stamps the four pads' idle clocks,
// sets up the title backdrop sprite, opens the front-end widgets and ends the music (MUSICMODE_NONE).
// The loop counters must be char.
bool __stdcall PrepareTitleScreenPage(CB3TitleScreenPage *screen)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_START;
    CPad *players[4];
    for (char i = 0; i < 4; i++)
        players[i] = &g_pads[i];
    for (char i = 0; i < 4; i++) {
        if (players[i])
            players[i]->lastActive = g_audioTime;
    }
    // The bar of the heading, without a text.
    CB3HeadingComponent &heading = g_widgetMgr.m_heading;
    int layer = heading.m_layer;
    heading.m_active = true;
    heading.m_0B = false;
    heading.m_style = HEADING_PLAIN;
    heading.m_newTextId = TEXT_NONE;
    heading.m_newText = 0;
    heading.m_slideTime = -1.0f;
    heading.m_medalToPlace = false;
    heading.m_medalRolling = false;
    heading.m_text = 0;
    heading.m_backdrop = g_frontEndShared.m_spritePool.Alloc(g_frontEndShared.m_spritePool.m_rootNode, layer);
    float extra = 0.0f;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_START)
        extra = krBarTitleSlidePixels;
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(0.0f, krBarTitleOutY + extra);
    SplashSetupFullW(heading.m_backdrop, &anchor, &pivot);
    SplashRealignW(&g_widgetMgr.m_titleScreen);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_helpBar.Prepare();
    g_widgetMgr.m_promptBar.Refresh();
    g_musicPlayer.SetModeForwarded(MUSICMODE_NONE);
    screen->m_state = CB3TitleScreenPage::STATE_PRESS_START;
    screen->m_startTime = g_audioTime;
    return true;
}

// FUNCTION: 0x0008da30 ?Update@CB3TitleScreenPage@@
// The title screen's update: after 90 s without input it leaves with the back cue; otherwise
// START on any pad, two seconds after the screen opened at the earliest, leaves forward, or first shows a message when
// the game was started to accept a friend's invitation; accept leaves that message.
void CB3TitleScreenPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    int *state = &m_state;
    float *startTime = &m_startTime;
    // Nobody plays: leave for the film.
    if (g_game.input.IdleTime(-1) > krAttractIdleSeconds) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_IDLE;
        g_frontEndShared.m_startFlag = true;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    switch (*state) {
    case STATE_INVITATION:
        if (!g_game.input.MenuAccept(1))        // any pad: no player has one of his own yet
            return;
        if (!(g_audioTime > *startTime + krAcceptDelaySeconds))
            return;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        break;
    case STATE_PRESS_START:
        if (!g_game.input.StartButtonPressed(true, -1))
            return;
        if (!(g_audioTime > *startTime + krAcceptDelaySeconds))
            return;
        if ((char)XNetLinkTakePending(&g_xnetLink)) {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[TEXT_INVITATION_ACCEPTED];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_OK].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
            if (g_promptButtons[MSGBOX_OK].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_NONE, false);
            *state = STATE_INVITATION;
            return;
        }
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        break;
    default:
        return;
    }
    g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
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
}
