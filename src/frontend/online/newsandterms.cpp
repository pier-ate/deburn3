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
char *SkipBlockHeader(char *text);                      // 0x00104800 (include/vehicle/vehiclesim.h clashes with assets/vehicledb.h here)

// Starts the back-out: the screen timer restarts, the phase becomes 4 and the "back" cue plays once.
static __forceinline void StartBackOut()
{
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = CFeFade::PHASE_BACK;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}

// Back out of a running download: the same steps, but the text is freed together with the cue. Returns false when the
// cue had been played already: the caller then frees the text. Must stay in this form.
static __forceinline bool CancelDownload()
{
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = CFeFade::PHASE_BACK;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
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
    g_widgetMgr.m_pageText.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize,text, 0x65);
    unsigned short rows = ((CB3PassCodeComponent *)&g_widgetMgr.m_pageText)->NumRows();
    s->m_view.pos = 0;
    s->m_view.count = rows;
}

// One poll of the text download (states 2 and 3). Only the second text (state 3, the EA terms) starts with a block
// header that is skipped; the first one (state 2) is converted as it is. Returns true once the download is over (the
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
        *(buffer + length - 1) = 0;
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
    s->m_state = 0;
    g_widgetMgr.m_pageText.Release();
    g_widgetMgr.m_pageText.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize,text, 0x65);
    s->m_view.count = ((CB3PassCodeComponent *)&g_widgetMgr.m_pageText)->NumRows();
    unsigned short *pos = &s->m_view.pos;
    *pos = 0;
    g_widgetMgr.m_prompts.SetPrompts(0x145, 3);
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
    g_widgetMgr.m_heading.SetText(0xe, g_textBank->strings[TEXT_NEWS_TITLE]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_pageText.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize,g_textBank->strings[TEXT_RETRIEVING_LIVE_NEWS], 0x65);
    unsigned short lineCount = (unsigned short)ceil(g_widgetMgr.m_pageText.m_text->size.y * (1.0f / 27.0f));
    float scrollHeight = krScrollHeight;
    CFeListPos *textView = &m_view;
    textView->count = lineCount;
    textView->pos = 0;
    g_widgetMgr.m_scrollBar.Init(&kListStart, &kScrollBarPivot,textView, scrollHeight);
    m_list.pos = 0;
    m_list.count = 2;
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[TEXT_READ_NEWS];
    items->disabled = false;
    items->isNew = false;
    m_items[1].text = g_textBank->strings[TEXT_VIEW_AGREEMENT];
    m_items[1].disabled = false;
    m_items[1].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, krNewsRowTop, 30.0f, 40.0f, &m_list, m_items, false, krScreenWidth, false);
    StartTextDownload();
    m_state = 2;
    return true;
}

// FUNCTION: 0x000a6820 ?Update@CB3OnlineNewsMenuPage@@UAEXXZ
// Per-frame update (phase 5 only), by state: 0 the menu (up/down switch between the two texts, accept goes
// into the text), 1 reading (up/down scroll the text, back returns to the menu), 2 and 3 waiting for the
// download of the first / second text. When scrolling, `pos` and `rows` must be read first and stored after.
void CB3OnlineNewsMenuPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    switch (m_state) {
    case 0:
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            g_widgetMgr.m_pageText.PlaceCursor();
            m_state = 1;
            g_widgetMgr.m_vSelect.Items()[0].disabled = true;
            g_widgetMgr.m_vSelect.RefreshItem(0, g_widgetMgr.m_vSelect.Selected() == 0, g_widgetMgr.m_vSelect.Width());
            g_widgetMgr.m_vSelect.Items()[1].disabled = true;
            g_widgetMgr.m_vSelect.RefreshItem(1, g_widgetMgr.m_vSelect.Selected() == 1, g_widgetMgr.m_vSelect.Width());
            g_widgetMgr.m_prompts.SetPrompts(0x141, 3);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            goto backOut;
        }
        if (g_game.input.MenuPressedY(0))
            goto pressed10;
        if (g_game.input.MenuUp(0) && m_list.Prev()) {
            g_widgetMgr.m_prompts.SetPrompts(1, 3);
            g_widgetMgr.m_pageText.Release();
            if (m_wide) {
                g_onlineFree(m_wide);
                m_wide = 0;
            }
            ReopenTextBox(this, g_textBank->strings[TEXT_RETRIEVING_LIVE_NEWS]);
            StartTextDownload();
            m_state = 2;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next()) {
            g_widgetMgr.m_pageText.Release();
            if (m_wide) {
                g_onlineFree(m_wide);
                m_wide = 0;
            }
            g_widgetMgr.m_prompts.SetPrompts(1, 3);
            ReopenTextBox(this, g_textBank->strings[TEXT_RETRIEVING_TERMS]);
            StartEaTosDownload();
            m_state = 3;
        }
        return;
    case 1:
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayBack();
            ((CB3PassCodeComponent *)&g_widgetMgr.m_pageText)->FreeExtra();
            m_state = 0;
            g_widgetMgr.m_prompts.SetPrompts(0x145, 3);
            g_widgetMgr.m_vSelect.Items()[0].disabled = false;
            g_widgetMgr.m_vSelect.RefreshItem(0, g_widgetMgr.m_vSelect.Selected() == 0, g_widgetMgr.m_vSelect.Width());
            g_widgetMgr.m_vSelect.Items()[1].disabled = false;
            g_widgetMgr.m_vSelect.RefreshItem(1, g_widgetMgr.m_vSelect.Selected() == 1, g_widgetMgr.m_vSelect.Width());
            return;
        }
        if (g_game.input.MenuPressedY(0))
            goto pressed10;
        if (g_game.input.MenuUp(0) && g_widgetMgr.m_pageText.ScrollUp()) {
            int pos = m_view.pos;
            unsigned short rows = ((CB3PassCodeComponent *)&g_widgetMgr.m_pageText)->NumRows();
            m_view.pos = pos - 1;
            m_view.count = rows;
            return;
        }
        if (g_game.input.MenuDown(0) && g_widgetMgr.m_pageText.ScrollDown()) {
            int pos = m_view.pos;
            unsigned short rows = ((CB3PassCodeComponent *)&g_widgetMgr.m_pageText)->NumRows();
            m_view.pos = pos + 1;
            m_view.count = rows;
        }
        return;
    case 2:
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            if (CancelDownload())
                return;
        } else if (!PollTextDownload(this, false)) {
            return;
        }
        g_netSession.m_lobby.FreeWebText();
        return;
    case 3:
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            if (CancelDownload())
                return;
        } else if (!PollTextDownload(this, true)) {
            return;
        }
        g_netSession.m_lobby.FreeWebText();
        return;
    }
    return;
pressed10:
    g_feFade.m_result = 0x24;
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
    lobby->GetConfigUrl(url, sizeof(url));
    if (url[0])
        source = url;
    lobby->m_webHttp = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 0x708;
    ProtoHttpRequest(lobby->m_webHttp, source, 3);
    lobby->m_webText = 0;
}
