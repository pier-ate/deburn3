// The online screen that sends the result of a game to the ranking (g_screenMgr+0xBCD0): waits for the requests to the lobby
// and shows an error if one fails.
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants276(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/lobbypage.h"
#include "audio/sfxplayer.h"
#include "net/netsession.h"
#include "online/lobbyerrorbox.h"

// A lobby request failed: shows the error and waits until the player has closed its box.
static __forceinline void FailLobbyRequest(int &state, CLobbyClient *lobby)
{
    state = CB3OnlineUploadResultsPage::STATE_ERROR;
    int code = lobby->m_lastError;
    lobby->m_failed = false;
    lobby->m_busy = false;
    lobby->m_requestDone = true;
    ShowLobbyError(code);
}

// FUNCTION: 0x000b4930 ?Update@CB3OnlineUploadResultsPage@@UAEXXZ
// The screen's step per frame: waits for the request under way, then submits the ranking; waits for that,
// then leaves the screen. An error is shown, and the screen leaves once the player has closed it.
void CB3OnlineUploadResultsPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    // ONLY-MATCHING: every arm must have its own copy of its tail and its own return.
    switch (State()) {
    case STATE_LOBBY_BUSY:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_FAILED:
            FailLobbyRequest(State(), lobby);
            return;
        case LOBBYREQ_DONE:
            State() = STATE_SUBMITTING;
            SubmitRanking();
            return;
        }
        return;
    case STATE_SUBMITTING:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_FAILED:
            FailLobbyRequest(State(), lobby);
            return;
        case LOBBYREQ_DONE:
            goto advance;
        }
        return;
    case STATE_ERROR:
        if (g_widgetMgr.m_messageBox.Poll(0, true) != ANSWER_OK)
            return;
        // the same leaving tail as at `advance`
        g_frontEndShared.m_pad = g_game.input.acceptPad;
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
        return;
    default:
        return;
    }
advance:
    {
        g_frontEndShared.m_pad = g_game.input.acceptPad;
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
}
