// The language screen (CB3LanguageSelectPage, g_screenMgr+0x3200). Picks English, Dutch or Spanish and loads that language's
// Data/Global??.bin (the text bank) and Data/Head??.bin.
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
inline float UnplacedConstants203(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/screens/backgroundopen.h"
#include "frontend/screenload.h"
#include "cg1/wstring.h"
#include "input/options.h"
#include "gamemodes/memorymanagerxbox.h"
#include "frontend/flow.h"              // LANGUAGE_
#include "core/textbank.h"              // CTextBank; in the loaded file `strings` and what it points to are offsets, until relocated here

#define g_textBankBuffer IN_OBJECT(g_game, 0x2e1fc, void **)  // 0x004D539C (g_game+0x2E1FC) buffer for Data/Global??.bin
#define g_headBankBuffer IN_OBJECT(g_game, 0x2e200, void **)  // 0x004D53A0 (g_game+0x2E200) buffer for Data/Head??.bin
#include "game/eventrequest.h"          // g_eventRequest.m_languagePicked (0x463C66)

// FUNCTION: 0x00077430
// Takes a loaded text bank into use: the offsets in it become pointers.
bool CB3Game::SetTextBank(void *data)
{
    CTextBank *bank = (CTextBank *)data;
    textBank = bank;
    bank->strings = (const unsigned short **)((char *)bank->strings + (int)bank);
    for (int i = 0; i < bank->count; i++) {
        if (bank->strings[i])
            bank->strings[i] = (const unsigned short *)((char *)bank->strings[i] + (int)bank);
    }
    return true;
}

// FUNCTION: 0x00077470
bool CB3Game::SetHeadBank(void *data)
{
    CTextBank *bank = (CTextBank *)data;
    headBank = bank;
    bank->strings = (const unsigned short **)((char *)bank->strings + (int)bank);
    for (int i = 0; i < bank->count; i++) {
        if (bank->strings[i])
            bank->strings[i] = (const unsigned short *)((char *)bank->strings[i] + (int)bank);
    }
    return true;
}

// The buttons of the language box. Nothing happens when Swedish is picked: Update has no arm for it (in the original too).
enum
{
    kAnswerEnglish = ANSWER_FIRST_LANGUAGE,
    kAnswerDutch,
    kAnswerSpanish,
    kAnswerSwedish
};

// FUNCTION: 0x000774b0
// Becomes the current screen and asks for a language, starting on the console's. The backdrop must be opened with
// the inline OpenBackground.
bool CB3LanguageSelectPage::Activate()
{
    SetCurrentScreen(this);
    g_frontEnd.CloseMovie();
    WStrCpy(m_title, g_textBank->strings[TEXT_SELECT_LANGUAGE]);

    g_language = GetGameLanguage();
    int initial;
    switch (g_language) {
    case LANGUAGE_ENGLISH_UK:
        initial = kAnswerEnglish;
        break;
    case LANGUAGE_DUTCH:
        initial = kAnswerDutch;
        break;
    case LANGUAGE_SPANISH:
        initial = kAnswerSpanish;
        break;
    case LANGUAGE_SWEDISH:
        initial = kAnswerSwedish;
        break;
    default:
        initial = kAnswerEnglish;
        break;
    }

    OpenBackground(&g_widgetMgr.m_background, CB3BackgroundComponent::STYLE_BLACK);
    g_widgetMgr.m_messageBox.SetPrompt(MSGBOX_LANGUAGES, m_title, initial, false);
    g_widgetMgr.m_prompts.Prepare(HINT_SELECT, PADARROW_ALL);
    m_chosen = false;
    m_state = STATE_START;
    m_globalBuf = g_textBankBuffer;
    m_headBuf = g_headBankBuffer;
    return true;
}

// FUNCTION: 0x000776d0
// Waits for the choice, loads the language's two files into the buffers that are there already and leaves when both
// have been read. `m_chosen = true` must stand in each of the three arms.
void CB3LanguageSelectPage::Update()
{
    const char *globalName;
    const char *headName;

    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    if (!m_chosen) {
        switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
        case kAnswerEnglish:
            globalName = "Data/GlobalEn.bin";
            headName = "Data/HeadEn.bin";
            g_language = LANGUAGE_ENGLISH_UK;
            m_chosen = true;
            break;
        case kAnswerDutch:
            globalName = "Data/GlobalDu.bin";
            headName = "Data/HeadDu.bin";
            g_language = LANGUAGE_DUTCH;
            m_chosen = true;
            break;
        case kAnswerSpanish:
            globalName = "Data/GlobalSp.bin";
            headName = "Data/HeadSp.bin";
            g_language = LANGUAGE_SPANISH;
            m_chosen = true;
            break;
        default:
            return;
        }
        UpdateNumberSeparators();
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
    }

    switch (m_state) {
    case STATE_START:
    case STATE_RELEASED:
        if (m_globalBuf) {
            g_loadQueue.Load(globalName, &m_globalLoaded, m_globalBuf, g_memoryManager.m_globalText.size);
            g_loadQueue.Load(headName, &m_headLoaded, m_headBuf, g_memoryManager.m_headText.size);
            m_state = STATE_LOADING;
        }
        break;
    case STATE_LOADING:
        if (m_globalLoaded && m_headLoaded) {
            g_game.SetTextBank(m_globalBuf);
            g_game.SetHeadBank(m_headBuf);
            m_state = STATE_DONE;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_eventRequest.m_languagePicked = true;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
        }
        break;
    }
}

// FUNCTION: 0x000778c0
void CB3LanguageSelectPage::Release()
{
    m_state = STATE_RELEASED;
}
