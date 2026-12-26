// Terms-of-service text screen C_vt_003ABFA4 (g_screenMgr+0x9518) (config/tu_split.csv tu 263,
// 0xA66A0-0xA6EE0, .CRT$XCU segment 249: headers H1 H2 H3 H5 H4 H6).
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
#include "core/consts/oldnames.h"
#include <math.h>
#include "frontend/online/screens_C_vt_003ABFA4.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"     // g_fe_57C1C4
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "cg1/unicode.h"

// The file's own constants, in the game's order (row 262 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const CVec2 kNewsAnchor(48.0f, 96.0f);                                  // 0x004057B0
const CVec2 kNewsSize(544.0f, 224.0f);                                  // 0x004057B8
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x004057C0
const float krNewsRowTop = krTilePixels * 23.0f;                        // 0x0056EE24 368
// One object of two compiler numbers stands here in the game (ownconsts.py: hidden objects); a zero vector leaves nothing in .data. Its name is a guess.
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
    g_feFade.m_phase = 4;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// Back out of a running download: the same steps, but the text is freed together with the cue. Returns false when the
// cue had been played already: the caller then frees the text.
static __forceinline bool CancelDownload()
{
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 4;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        g_netSession.m_lobby.FreeWebText();
        return true;
    }
    return false;
}

// Re-opens the text box on `text` (the text just changed): the cursor widget is released, the box
// is set up again, the scroll list restarts and the prompt shows `prompt`.
static __forceinline void ReopenTextBox(COnlineScreen3ABFA4 *s, const unsigned short *text)
{
    g_widgetMgr.m_w4A70.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize,text, 0x65);
    unsigned short rows = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
    s->m_view.pos = 0;
    s->m_view.count = rows;
}

// One poll of the text download (states 2 and 3, expanded twice). Only the second text (state 3, the EA terms)
// starts with a block header that is skipped; the first one (state 2) is converted as it is. Returns true once the
// download is over (the caller frees the text).
static __forceinline bool PollTextDownload(COnlineScreen3ABFA4 *s, bool skipHeader)
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    const unsigned short *text;
    int length = lobby->ReceiveWebText();
    if (length == 0)
        return false;
    if (length < 0) {
        text = g_textBank->strings[0x3CB];
    } else {
        char *&buffer = s->m_text;
        buffer = (char *)g_fe_57C1C4;
        *(buffer + length - 1) = 0;
        if (*s->m_text == 0) {
            text = g_textBank->strings[0x3CB];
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
    g_widgetMgr.m_w4A70.Release();
    g_widgetMgr.m_w4A70.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize,text, 0x65);
    s->m_view.count = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
    unsigned short *pos = &s->m_view.pos;
    *pos = 0;
    g_widgetMgr.m_w0D80.Func_D5DA0(0x145, 3);
    return true;
}
void StartTextDownload();

// FUNCTION: 0x000a66a0 ?Activate@COnlineScreen3ABFA4@@
// (esc244, ddc: CONV_STACK_THIS, the line count / scroll height / view pointer locals before Init, and the driver's
// ONL_SETUP_F0EA0_NEED + ONL_OPEN_NEED (0xD0150 and 0xB9620 hold aligned locals: W callees, so Activate realigns
// as a provider). History while it differed: esc188 115 -> 91: the Setup 0xD0150 stand-in now gets this=EDI, pos=EBX as the game (a busier local takes ESI), which splits the EBX zero web like the game's, and the Init 0xE2880 stand-in takes C_vt_003AC0C0's matched form; left: the frame below (CONV_ALIGN_NEED in the Setup/Init stand-ins and ONL_ALIGNED_CALLEE in the driver did not bring it). Earlier: the game has an `and esp,-8` EBP frame with an unused 4-byte local, so `this` stays at [ebp+8] and ESI/EBX allocation shifts; same unexplained frame as 0x73AE0/0x7E960/0x85170; tried: dead CVec2 local (removed with the frame), double temp for ceil, named struct)
// Called by the online flow state 0x6EC49 (this on the stack): shows the text box and the
// "accept / decline" menu, and starts the download.
bool COnlineScreen3ABFA4::Activate()
{
    CONV_STACK_THIS();
    SetCurrentScreen(this);
    m_wide = 0;
    m_text = 0;
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x3C7]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4A70.Setup((const CVec2f *)&kNewsAnchor, (const CVec2f *)&kNewsSize,g_textBank->strings[0xB8], 0x65);
    unsigned short lineCount = (unsigned short)ceil(g_widgetMgr.m_w4A70.m_text->size.y * (1.0f / 27.0f));
    float scrollHeight = krScrollHeight;
    CFeListPos *textView = &m_view;
    textView->count = lineCount;
    textView->pos = 0;
    g_widgetMgr.m_w6078.Init(&kListStart, &kScrollBarPivot,textView, scrollHeight);
    m_list.pos = 0;
    m_list.count = 2;
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[0x3C8];
    items->enabled = false;
    items->highlight = false;
    m_items[1].text = g_textBank->strings[0x3C9];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, krNewsRowTop, 30.0f, 40.0f, &m_list, m_items, false, kScreenWidth, false);
    StartTextDownload();
    m_state = 2;
    return true;
}

// FUNCTION: 0x000a6820 ?Slot0@COnlineScreen3ABFA4@@UAEXXZ
// i1o 87 -> MATCH: whole conversion per arm in the poll, the cue's played arm frees the text itself, the other one shares the
// poll's free (PollTextDownload returns bool), the view position through a pointer. (History: w56b 91 -> 87: scroll up/down `int pos = m_view.pos; unsigned short rows = NumRows(); m_view.pos = pos -/+ 1; m_view.count = rows` stores pos (+0x18) before count (+0x1A) as the game; tried: `s->m_text = g_fe_57C1C4; s->m_text[length-1] = 0` gives the game's `mov edx,ecx` copy but after the store and `[eax+edx-1]` (93, kept the named buffer local); the remaining diff is the cross-jumped poll copies (the game's state-3 copy jumps into state 2's negative-length block +0x420 and empty-text block +0x44a, and keeps its own `call [alloc]`); w34b 137 -> 91 (skeleton 27 -> 14, insns 406 -> 411 of 413): state 3 only skips the block header (state 2 converts the text as downloaded: SkipBlockHeader is called only in the second copy, behaviour fix), scroll up/down through `int pos = m_view.pos; count = NumRows(); pos = pos -/+ 1` (the game loads the old pos with movzx before the call; `unsigned short` gives `mov si,[..]`), box re-open `rows = NumRows(); pos = 0; count = rows` (pos stored after the call) but the poll's own order count then pos; left: the two poll copies are not cross-jumped like the game's (its state-3 copy jumps into state 2's negative-length block +0x420 and empty-text block +0x44a; ours keeps its own negative block and our state-2 alloc call is shared), buffer pointer copy `mov edx,ecx` before the terminator store, register homes. Older: 384 diff lines; frame (and esp,-8, ebp pushed twice), switch table, call order and callee conventions agree, register homes differ: the game keeps constant 1 in EBX (state store, both items[].enabled byte stores, second RefreshItem index) and loads Selected() once into EBP, ours uses immediates and ESI/ECX; same unexplained frame as Activate 0xA66A0; tried: one transcription, stand-in conventions fixed (Func_D5DA0 this=ESI, RefreshItem width XMM5))
// Slot 0 (phase 5 only), by state: 0 reading (accept moves the cursor to the answer menu, up/down
// switch between the two texts), 1 answer menu (up/down scroll the text, back returns to reading),
// 2 and 3 waiting for the download of the first / second text.
void COnlineScreen3ABFA4::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    switch (m_state) {
    case 0:
        if (g_game.input.MenuAccept(0)) {
            g_sfx.Func_141440();
            g_widgetMgr.m_w4A70.PlaceCursor();
            m_state = 1;
            g_widgetMgr.m_w0AC4.Items()[0].enabled = true;
            g_widgetMgr.m_w0AC4.RefreshItem(0, g_widgetMgr.m_w0AC4.Selected() == 0, g_widgetMgr.m_w0AC4.Width());
            g_widgetMgr.m_w0AC4.Items()[1].enabled = true;
            g_widgetMgr.m_w0AC4.RefreshItem(1, g_widgetMgr.m_w0AC4.Selected() == 1, g_widgetMgr.m_w0AC4.Width());
            g_widgetMgr.m_w0D80.Func_D5DA0(0x141, 3);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            goto backOut;
        }
        if (g_game.input.MenuPressed10(0))
            goto pressed10;
        if (g_game.input.MenuUp(0) && m_list.Prev()) {
            g_widgetMgr.m_w0D80.Func_D5DA0(1, 3);
            g_widgetMgr.m_w4A70.Release();
            if (m_wide) {
                g_onlineFree(m_wide);
                m_wide = 0;
            }
            ReopenTextBox(this, g_textBank->strings[0xB8]);
            StartTextDownload();
            m_state = 2;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next()) {
            g_widgetMgr.m_w4A70.Release();
            if (m_wide) {
                g_onlineFree(m_wide);
                m_wide = 0;
            }
            g_widgetMgr.m_w0D80.Func_D5DA0(1, 3);
            ReopenTextBox(this, g_textBank->strings[0xBF7]);
            StartEaTosDownload();
            m_state = 3;
        }
        return;
    case 1:
        if (g_game.input.MenuBack(0)) {
            g_sfx.Func_141480();
            ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->FreeExtra();
            m_state = 0;
            g_widgetMgr.m_w0D80.Func_D5DA0(0x145, 3);
            g_widgetMgr.m_w0AC4.Items()[0].enabled = false;
            g_widgetMgr.m_w0AC4.RefreshItem(0, g_widgetMgr.m_w0AC4.Selected() == 0, g_widgetMgr.m_w0AC4.Width());
            g_widgetMgr.m_w0AC4.Items()[1].enabled = false;
            g_widgetMgr.m_w0AC4.RefreshItem(1, g_widgetMgr.m_w0AC4.Selected() == 1, g_widgetMgr.m_w0AC4.Width());
            return;
        }
        if (g_game.input.MenuPressed10(0))
            goto pressed10;
        if (g_game.input.MenuUp(0) && g_widgetMgr.m_w4A70.ScrollUp()) {
            int pos = m_view.pos;
            unsigned short rows = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
            m_view.pos = pos - 1;
            m_view.count = rows;
            return;
        }
        if (g_game.input.MenuDown(0) && g_widgetMgr.m_w4A70.ScrollDown()) {
            int pos = m_view.pos;
            unsigned short rows = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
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
// Slot 1: frees the downloaded text (CLobbyClient::FreeWebText inlined), the transfer and the
// UTF-16 copy.
void COnlineScreen3ABFA4::Slot1()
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
// Starts downloading the terms text: from the URL in the lobby configuration, or the default.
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
    ProtoHttpGet(lobby->m_webHttp, source, 3);
    lobby->m_webText = 0;
}
