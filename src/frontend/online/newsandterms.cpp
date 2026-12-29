// The screen for reading one of two texts that are downloaded (CB3OnlineNewsMenuPage, g_screenMgr+0x9518): the news or
// EA's terms of service.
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
#include <math.h>
#include "frontend/online/newsandterms.h"
#include "frontend/online/terms.h"                     // g_termsBuffer
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "cg1/unicode.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const CVec2 kNewsAnchor(48.0f, 96.0f);                                  // 0x004057B0
const CVec2 kNewsSize(544.0f, 224.0f);                                  // 0x004057B8
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x004057C0
const float krNewsRowTop = krTilePixels * 23.0f;                        // 0x0056EE24 368
// The game has an object here that leaves nothing in the image; a zero vector fits. Its name is a guess.
const CVec2 kListPivot(0.0f, 0.0f);
const CVec2 kListStart(kNewsAnchor.x + kNewsSize.x + 8.0f, kNewsAnchor.y); // 0x0056EE18 600 96
const float krScrollHeight = kNewsSize.y;                               // 0x0056EE44 224

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants262(float r) { return r * krPopupWidth; }
char *SkipBlockHeader(char *text);                      // 0x00104800 (include/vehicle/vehiclesim.h clashes with assets/progressiondata.h here)

// Starts the back-out: the screen timer restarts, the screen fades out and the "back" cue plays once.
static __forceinline void StartBackOut()
{
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}

// Back out of a running download: the same steps, but the text is freed together with the cue. Returns false when the
// cue had been played already: the caller then frees the text. Must stay in this form.
static __forceinline bool CancelDownload()
{
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        g_netSession.m_lobby.FreeWebText();
        return true;
    }
    return false;
}

// Opens the text box again on `text`, a message shown while the other text is downloaded, and starts its scroll list at the top.
static __forceinline void ReopenTextBox(CB3OnlineNewsMenuPage *s, const unsigned short *text)
{
    g_widgetMgr.m_pageText.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize, text, 0x65);
    unsigned short rows = g_widgetMgr.m_pageText.NumTextLines();
    s->m_view.pos = 0;
    s->m_view.count = rows;
}

// One poll of the text download. Only the second text, EA's terms, starts with a block
// header that is skipped; the news is converted as it is. Returns true once the download is over (the
// caller frees the text). Both arms must convert the text themselves.
static __forceinline bool PollTextDownload(CB3OnlineNewsMenuPage *s, bool skipHeader)
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    const unsigned short *text;
    int length = lobby->ReceiveWebText();
    if (length == 0)
        return false;
    if (length < 0) {
        text = g_textBank->strings[TEXT_NEWS_FAILED];
    } else {
        char *&buffer = s->m_text;
        buffer = (char *)g_termsBuffer;
        *(buffer + length - 1) = 0;     // the game's mistake: this cuts off the last character
        if (*s->m_text == 0) {
            text = g_textBank->strings[TEXT_NEWS_FAILED];
        } else {
            if (skipHeader) {
                char *body = SkipBlockHeader(s->m_text);
                s->m_wide = (unsigned short *)g_onlineAlloc(length * 2 + 2, 0);
                Utf8ToUnicode(body, s->m_wide, length * 2 + 2);
            } else {
                s->m_wide = (unsigned short *)g_onlineAlloc(length * 2 + 2, 0);
                Utf8ToUnicode(s->m_text, s->m_wide, length * 2 + 2);
            }
            text = s->m_wide;
        }
    }
    // Shows the text, or that there is none, and goes back to the menu.
    s->m_state = CB3OnlineNewsMenuPage::STATE_MENU;
    g_widgetMgr.m_pageText.Release();
    g_widgetMgr.m_pageText.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize, text, 0x65);
    s->m_view.count = g_widgetMgr.m_pageText.NumTextLines();
    unsigned short *pos = &s->m_view.pos;
    *pos = 0;
    g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    return true;
}
void StartTextDownload();

// FUNCTION: 0x000a66a0 ?Activate@CB3OnlineNewsMenuPage@@
// Called by the online flow state at 0x6EC49: shows the text box and the menu for choosing one of the two texts,
// and starts the download of the first. The locals in front of Init must stay.
bool CB3OnlineNewsMenuPage::Activate()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    SetCurrentScreen(this);
    m_wide = 0;
    m_text = 0;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_NEWS_TITLE]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_pageText.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize,g_textBank->strings[TEXT_RETRIEVING_LIVE_NEWS], 0x65);
    unsigned short lineCount = (unsigned short)ceil(g_widgetMgr.m_pageText.m_text->size.y * (1.0f / 27.0f));
    float scrollHeight = krScrollHeight;
    CFeListPos *textView = &m_view;
    textView->count = lineCount;
    textView->pos = 0;
    g_widgetMgr.m_scrollBar.Init(&kListStart, &kScrollBarPivot,textView, scrollHeight);
    m_list.pos = 0;
    m_list.count = ENTRIES;
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[TEXT_READ_NEWS];
    items->disabled = false;
    items->isNew = false;
    m_items[ENTRY_TERMS].text = g_textBank->strings[TEXT_VIEW_AGREEMENT];
    m_items[ENTRY_TERMS].disabled = false;
    m_items[ENTRY_TERMS].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, krNewsRowTop, 30.0f, 40.0f, &m_list, m_items, false, krScreenWidth, false);
    StartTextDownload();
    m_state = STATE_LOADING_NEWS;
    return true;
}

// FUNCTION: 0x000a6820 ?Update@CB3OnlineNewsMenuPage@@UAEXXZ
// Per-frame update while the screen is shown: the menu (up/down switch between the two texts, accept goes
// into the text, back leaves), reading (up/down scroll the text, back returns to the menu), or waiting for the
// download of a text; Y opens the friends list from the first two. When scrolling, `pos` and `rows` must be read first and stored
// after. The ways out share the code behind `friendsList` and `backOut`.
void CB3OnlineNewsMenuPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    switch (m_state) {
    case STATE_MENU:
        // Into the text: the menu's entries turn grey.
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            g_widgetMgr.m_pageText.PlaceCursor();
            m_state = STATE_READING;
            g_widgetMgr.m_vSelect.Items()[ENTRY_NEWS].disabled = true;
            g_widgetMgr.m_vSelect.RefreshItem(ENTRY_NEWS, g_widgetMgr.m_vSelect.Selected() == ENTRY_NEWS, g_widgetMgr.m_vSelect.X());
            g_widgetMgr.m_vSelect.Items()[ENTRY_TERMS].disabled = true;
            g_widgetMgr.m_vSelect.RefreshItem(ENTRY_TERMS, g_widgetMgr.m_vSelect.Selected() == ENTRY_TERMS, g_widgetMgr.m_vSelect.X());
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            goto backOut;
        }
        if (g_game.input.MenuPressedY(0))
            goto friendsList;
        // To the other text: downloads it.
        if (g_game.input.MenuUp(0) && m_list.Prev()) {
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK, PADARROW_UP_DOWN);
            g_widgetMgr.m_pageText.Release();
            if (m_wide) {
                g_onlineFree(m_wide);
                m_wide = 0;
            }
            ReopenTextBox(this, g_textBank->strings[TEXT_RETRIEVING_LIVE_NEWS]);
            StartTextDownload();
            m_state = STATE_LOADING_NEWS;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next()) {
            g_widgetMgr.m_pageText.Release();
            if (m_wide) {
                g_onlineFree(m_wide);
                m_wide = 0;
            }
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK, PADARROW_UP_DOWN);
            ReopenTextBox(this, g_textBank->strings[TEXT_RETRIEVING_TERMS]);
            StartEaTosDownload();
            m_state = STATE_LOADING_TERMS;
        }
        return;
    case STATE_READING:
        // Back to the menu.
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayBack();
            g_widgetMgr.m_pageText.RemoveBar();
            m_state = STATE_MENU;
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
            g_widgetMgr.m_vSelect.Items()[ENTRY_NEWS].disabled = false;
            g_widgetMgr.m_vSelect.RefreshItem(ENTRY_NEWS, g_widgetMgr.m_vSelect.Selected() == ENTRY_NEWS, g_widgetMgr.m_vSelect.X());
            g_widgetMgr.m_vSelect.Items()[ENTRY_TERMS].disabled = false;
            g_widgetMgr.m_vSelect.RefreshItem(ENTRY_TERMS, g_widgetMgr.m_vSelect.Selected() == ENTRY_TERMS, g_widgetMgr.m_vSelect.X());
            return;
        }
        if (g_game.input.MenuPressedY(0))
            goto friendsList;
        // Scrolls the text; the scroll bar follows.
        if (g_game.input.MenuUp(0) && g_widgetMgr.m_pageText.ScrollUp()) {
            int pos = m_view.pos;
            unsigned short rows = g_widgetMgr.m_pageText.NumTextLines();
            m_view.pos = pos - 1;
            m_view.count = rows;
            return;
        }
        if (g_game.input.MenuDown(0) && g_widgetMgr.m_pageText.ScrollDown()) {
            int pos = m_view.pos;
            unsigned short rows = g_widgetMgr.m_pageText.NumTextLines();
            m_view.pos = pos + 1;
            m_view.count = rows;
        }
        return;
    case STATE_LOADING_NEWS:
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            if (CancelDownload())
                return;
        } else if (!PollTextDownload(this, false)) {
            return;
        }
        g_netSession.m_lobby.FreeWebText();
        return;
    case STATE_LOADING_TERMS:
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            if (CancelDownload())
                return;
        } else if (!PollTextDownload(this, true)) {
            return;
        }
        g_netSession.m_lobby.FreeWebText();
        return;
    }
    return;
friendsList:
    g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
backOut:
    StartBackOut();
}

// FUNCTION: 0x000a6df0
// Leaving the screen: frees the downloaded text (CLobbyClient::FreeWebText written out), the transfer and the
// UTF-16 copy.
void CB3OnlineNewsMenuPage::Release()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (lobby->m_webText) {
        g_onlineFree(lobby->m_webText);
        lobby->m_webText = 0;
    }
    if (lobby->m_webHttp) {
        ProtoHttpDestroy(lobby->m_webHttp);
        lobby->m_webHttp = 0;
    }
    if (m_wide) {
        g_onlineFree(m_wide);
        m_wide = 0;
    }
}

// FUNCTION: 0x000a6e50
// Starts downloading the first text, the news: from the URL in the lobby configuration, or the default (a test address of
// EA's, also in the original).
void StartTextDownload()
{
    char url[0x100] = "";
    const char *source = "http://msgconn.beta.ea.com/easo/cso05/pub/TOSAC.txt";
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->GetNewsUrl(url, sizeof(url));
    if (url[0])
        source = url;
    lobby->m_webHttp = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 1800;
    ProtoHttpRequest(lobby->m_webHttp, source, HTTPMODE_BODY);
    lobby->m_webText = 0;
}
