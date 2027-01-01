// PC port partial override of src/frontend/screens/languageselect.cpp (docs/research/pc-port.md "The PAL release"): the language
// screen of the PAL release (PAL 0x77720, 0x77940). The USA release has this screen too, but never shows it, and it is not finished
// there: three flags in place of four, the wrong ones (France, Germany, Italy), and nothing happens when Swedish is picked.
//
// The original's functions become those of a derived class without members of its own, so that the class's real ones can be here.
#include "frontend/screenmgr.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "input/options.h"
#include "gamemodes/memorymanagerxbox.h"
#include <port/region.h>

class CB3LanguageSelectPageUsa : public CB3LanguageSelectPage
{
public:
    void Update();
    void Release();
    bool Activate();
};

#define CB3LanguageSelectPage CB3LanguageSelectPageUsa
#include PORT_ORIGINAL_TU
#undef CB3LanguageSelectPage

#include "net/netsession.h"

bool PlayerListChangedCallback(void *unused, CNetSession *session);     // 0x000FD710
bool LeftGameCallback(int value, CNetSession *session);                 // 0x000FD720

#define g_flagTextures IN_OBJECT(g_carSlots, 0x5c4, CGtTexture *(*)[])  // "GB", "Dutch", "Spanish", "Swedish"
#define g_boxTextures  IN_OBJECT(g_carSlots, 0x5d4, CGtTexture *(*)[])  // the ones that the message box shows

static const int kLanguages = 4;
static const float krFlagRow = 40.0f;

// The box that Activate has opened gets its fourth flag, and everything above it moves up by half a row or a whole one.
static void AddFourthFlag(CB3MessageBoxComponent *box)
{
    struct CFeSpriteDef **icons = box->m_icons;     // the fourth has its place in the original's class (+0x34)
    box->m_list.count = kLanguages;
    box->m_top -= krFlagRow;
    if (!icons[3])
        icons[3] = g_frontEndShared.m_spritePool.Alloc(g_frontEndShared.m_spritePool.m_rootNode, box->m_layer + 1);
    for (int i = 0; i < kLanguages; i++)
        box->PlaceIcon(i, 320.0f, false);
    if (box->m_text)
        box->m_text->pos.y -= krFlagRow * 0.5f;
    box->MoveBar(0.0f);
    // UpdateFrame counts three rows for a box without answers of its own, else those of the list
    g_promptButtons[MSGBOX_LANGUAGES].first = ANSWER_FIRST_LANGUAGE;
}

bool CB3LanguageSelectPage::Activate()
{
    CB3LanguageSelectPageUsa *usa = (CB3LanguageSelectPageUsa *)this;
    if (!PortIsPal())
        return usa->CB3LanguageSelectPageUsa::Activate();
    for (int i = 0; i < kLanguages; i++)
        g_boxTextures[i] = g_flagTextures[i];
    g_promptButtons[MSGBOX_LANGUAGES].first = ANSWER_NONE;
    usa->CB3LanguageSelectPageUsa::Activate();
    AddFourthFlag(&g_widgetMgr.m_messageBox);
    return true;
}

void CB3LanguageSelectPage::Update()
{
    if (!PortIsPal()) {
        ((CB3LanguageSelectPageUsa *)this)->CB3LanguageSelectPageUsa::Update();
        return;
    }
    static const struct { int language; const char *global, *head; } kFiles[kLanguages] = {
        {LANGUAGE_ENGLISH_UK, "Data/GlobalEn.bin", "Data/HeadEn.bin"},
        {LANGUAGE_DUTCH, "Data/GlobalDu.bin", "Data/HeadDu.bin"},
        {LANGUAGE_SPANISH, "Data/GlobalSp.bin", "Data/HeadSp.bin"},
        {LANGUAGE_SWEDISH, "Data/GlobalSw.bin", "Data/HeadSw.bin"},
    };
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (!m_chosen) {
        int i = g_widgetMgr.m_messageBox.Poll(0, true) - ANSWER_FIRST_LANGUAGE;
        if (i < 0 || i >= kLanguages)
            return;
        g_language = kFiles[i].language;
        m_chosen = true;
        UpdateNumberSeparators();
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        m_globalLoaded = m_headLoaded = false;
        g_loadQueue.Load(kFiles[i].global, &m_globalLoaded, m_globalBuf, g_memoryManager.m_globalText.size);
        g_loadQueue.Load(kFiles[i].head, &m_headLoaded, m_headBuf, g_memoryManager.m_headText.size);
        m_state = STATE_LOADING;
        return;
    }
    if (m_state != STATE_LOADING || !m_globalLoaded || !m_headLoaded)
        return;
    g_game.SetTextBank(m_globalBuf);
    g_game.SetHeadBank(m_headBuf);
    m_state = STATE_DONE;
    g_eventRequest.m_languagePicked = true;
    // the lobby connection tells the server the language: open it again (PAL does so without a connection too)
    if (g_netSession.m_link.m_connected) {
        g_netSession.m_lobby.Release();
        g_netSession.m_lobby.Prepare(0x4D2, (void (*)(void *))PlayerListChangedCallback, &g_netSession,
                                     (void (*)(void *))LeftGameCallback, &g_netSession, g_language);
    }
    g_frontEndShared.m_pad = g_game.input.acceptPad;
    g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    PlayFeStartSound();
}

// Comes before the box's own release, which frees three flags (PAL 0xCD030 frees four).
void CB3LanguageSelectPage::Release()
{
    CB3MessageBoxComponent *box = &g_widgetMgr.m_messageBox;
    struct CFeSpriteDef **icons = box->m_icons;
    if (PortIsPal() && icons[3]) {
        g_frontEndShared.m_spritePool.Free(box->m_layer + 1, icons[3]);
        icons[3] = 0;
        g_promptButtons[MSGBOX_LANGUAGES].first = ANSWER_NONE;
    }
    ((CB3LanguageSelectPageUsa *)this)->CB3LanguageSelectPageUsa::Release();
}
