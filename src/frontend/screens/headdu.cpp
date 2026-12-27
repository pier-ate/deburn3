// The language screen (CB3LanguageSelectPage, g_screenMgr+0x3200). Picks English, German or Spanish and loads that language's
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
#include "gamemodes/memorytable.h"

// A text bank file as loaded: a count and a table of string offsets, relocated in place.
struct CTextBankFile
{
    char                   pad[8];
    int                    count;       // +0x08
    const unsigned short **strings;     // +0x0C (file offsets until relocated)
};

#define g_textBankBuffer IN_OBJECT(g_game, 0x2e1fc, void **)  // 0x004D539C (g_game+0x2E1FC) buffer for Data/Global??.bin
#define g_headBankBuffer IN_OBJECT(g_game, 0x2e200, void **)  // 0x004D53A0 (g_game+0x2E200) buffer for Data/Head??.bin
#include "game/eventrequest.h"          // g_eventRequest.m_languagePicked (0x463C66)

enum { TEXT_LANGUAGE_PROMPT = 0x97C };

// FUNCTION: 0x00077430
// Takes a loaded text bank into use: the offsets in it become pointers.
bool CB3Game::SetTextBank(void *data)
{
    CTextBankFile *bank = (CTextBankFile *)data;
    *(CTextBankFile **)((char *)this + 0x2E18C) = bank;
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
    CTextBankFile *bank = (CTextBankFile *)data;
    *(CTextBankFile **)((char *)this + 0x2E190) = bank;
    bank->strings = (const unsigned short **)((char *)bank->strings + (int)bank);
    for (int i = 0; i < bank->count; i++) {
        if (bank->strings[i])
            bank->strings[i] = (const unsigned short *)((char *)bank->strings[i] + (int)bank);
    }
    return true;
}

// FUNCTION: 0x000774b0
// Becomes the current screen and asks for a language, starting on the console's. The backdrop must be opened with
// the inline OpenBackground.
bool CB3LanguageSelectPage::Activate()
{
    SetCurrentScreen(this);
    g_frontEnd.CloseMovie();
    WStrCpy(m_title, g_textBank->strings[TEXT_LANGUAGE_PROMPT]);

    g_language = GetGameLanguage();
    int initial;
    switch (g_language) {
    case 0:
        initial = 6;
        break;
    case 10:
        initial = 7;
        break;
    case 5:
        initial = 8;
        break;
    case 11:
        initial = 9;
        break;
    default:
        initial = 6;
        break;
    }

    OpenBackground(&g_widgetMgr.m_background, 3);
    g_widgetMgr.m_messageBox.SetPrompt(8, m_title, initial, false);
    g_widgetMgr.m_prompts.Prepare(4, 15);
    m_chosen = false;
    m_state = 1;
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

    if (g_feFade.m_phase != 5)
        return;

    if (!m_chosen) {
        switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
        case 6:
            globalName = "Data/GlobalEn.bin";
            headName = "Data/HeadEn.bin";
            g_language = 0;
            m_chosen = true;
            break;
        case 7:
            globalName = "Data/GlobalDu.bin";
            headName = "Data/HeadDu.bin";
            g_language = 10;
            m_chosen = true;
            break;
        case 8:
            globalName = "Data/GlobalSp.bin";
            headName = "Data/HeadSp.bin";
            g_language = 5;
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
    case 1:
    case 0x18:
        if (m_globalBuf) {
            g_loadQueue.Load(globalName, &m_globalLoaded, m_globalBuf, g_memoryManager.m_globalText.size);
            g_loadQueue.Load(headName, &m_headLoaded, m_headBuf, g_memoryManager.m_headText.size);
            m_state = 2;
        }
        break;
    case 2:
        if (m_globalLoaded && m_headLoaded) {
            g_game.SetTextBank(m_globalBuf);
            g_game.SetHeadBank(m_headBuf);
            m_state = 0x17;
            g_feFade.m_pad = g_game.input.acceptPad;
            g_eventRequest.m_languagePicked = true;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        }
        break;
    }
}

// FUNCTION: 0x000778c0
void CB3LanguageSelectPage::Release()
{
    m_state = 0x18;
}
