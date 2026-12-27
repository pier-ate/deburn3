// The screen for a message or question with buttons (CB3ErrorPage, g_screenMgr+0xF0C). 0x75F40 is not a function of its
// own: it is inside 0x75EA0.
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
#include "game/raceobj.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "score/scoremessage.h"
#include "gamemodes/modetext.h"
#include "app/racetask.h"
#include <stdlib.h>
#include <stdio.h>
#include "core/startvalue.h"

enum
{
    TEXT_PROMPT_BUTTON1 = 0x8B,
    TEXT_PROMPT_BUTTON2 = 0x13E,
    PROMPT_CUSTOM = 9,
};

// FUNCTION: 0x00075db0 ?Show@CB3ErrorPage@@
// The message screen (g_screenMgr+0xF0C) used by the flow states for errors and confirmations.
bool CB3ErrorPage::Show(int titleId, int messageId, int prompt)
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    SetCurrentScreen(this);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(8, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[titleId]);
    if (prompt == PROMPT_CUSTOM)
        g_widgetMgr.m_messageBox.SetPromptTexts(prompt, g_textBank->strings[messageId],
                                            g_textBank->strings[TEXT_PROMPT_BUTTON1],
                                            g_textBank->strings[TEXT_PROMPT_BUTTON2], 0xE, false);
    else
        g_widgetMgr.m_messageBox.SetPrompt(prompt, g_textBank->strings[messageId], 0xF, false);
    return true;
}

// FUNCTION: 0x00075ea0
// A yes/no prompt: confirming starts the fade-out (phase 3), backing out the "back" fade (4).
void CB3ErrorPage::Update()
{
    if (g_feFade.m_phase == 5) {
        switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
        case 0:
        case 3:
        case 4:
        case 13:
            g_sfx.PlaySelect();
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            break;

        case 1:
        case 2:
        case 5:
        case 14:
            g_sfx.PlayBack();
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            break;
        }
    }
}
