// The screen for a message or question with buttons (CB3ErrorPage, g_screenMgr+0xF0C). The online flow states open it, mostly to say
// why a connection or a game failed.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
inline float UnplacedConstants198(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "game/b3game.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "score/crashmessage.h"
#include "gamemodes/modetext.h"
#include "app/racetask.h"
#include <stdlib.h>
#include <stdio.h>
#include "core/startvalue.h"

// FUNCTION: 0x00075db0 ?Show@CB3ErrorPage@@
// The message screen (g_screenMgr+0xF0C) used by the flow states for errors and confirmations. `prompt`: MSGBOX_.
bool CB3ErrorPage::Show(int titleId, int messageId, int prompt)
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    SetCurrentScreen(this);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[titleId]);
    if (prompt == MSGBOX_CUSTOM)
        g_widgetMgr.m_messageBox.SetPromptTexts(prompt, g_textBank->strings[messageId],
                                            g_textBank->strings[TEXT_START_TROUBLESHOOTER],
                                            g_textBank->strings[TEXT_PROMPT_CANCEL], ANSWER_CUSTOM_2, false);
    else
        g_widgetMgr.m_messageBox.SetPrompt(prompt, g_textBank->strings[messageId], ANSWER_NONE, false);
    return true;
}

// FUNCTION: 0x00075ea0
// A prompt with one or two answers: the first goes on (OK, CONTINUE, YES), the second goes back.
void CB3ErrorPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
        case ANSWER_OK:
        case ANSWER_CONTINUE:
        case ANSWER_YES:
        case ANSWER_CUSTOM_1:
            g_sfx.PlaySelect();
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            break;

        case ANSWER_CANCEL:
        case ANSWER_RETRY:
        case ANSWER_NO:
        case ANSWER_CUSTOM_2:
            g_sfx.PlayBack();
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
            break;
        }
    }
}
