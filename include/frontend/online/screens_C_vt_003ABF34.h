// The online lobby screen C_vt_003ABF34 (g_screenMgr+0x?, src/frontend/online/C_vt_003ABF34.cpp,
// 0x9EA20-0xA4900, size 0x13B0): the player/game list with its detail rows. Layout from the
// member offsets in the functions; unknown ranges are padding. Names are placeholders.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABF34_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABF34_H

#include "frontend/online/onlinescreens.h"
#include "cg1/unicode.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"

// Column draw callbacks of the list rows (2D library, 0x1C4320 / 0x1C4A00).
void FeDrawRowCell(void *spr, void *ctx);       // 0x1C4320
void FeDrawRowText(void *spr, void *ctx);       // 0x1C4A00

void FeDrawBlank(void *spr, void *ctx);         // 0x1C3750
void FeDrawBlankText(void *spr, void *ctx);     // 0x1C4750
void FeDrawIcon(void *spr, void *ctx);          // 0xED280
void FeDrawIconText(void *spr, void *ctx);      // 0xED6A0

struct SOnlineRow                               // 0x48 bytes, six rows from +0x188
{
    void (*m_draw)(void *spr, void *ctx);       // +0x00 (0x188)
    void (*m_drawText)(void *spr, void *ctx);   // +0x04
    void *m_ctx;                                // +0x08
    void (*m_iconDraw)(void *spr, void *ctx);   // +0x0C (0x194)
    void (*m_iconText)(void *spr, void *ctx);   // +0x10
    void *m_iconCtx;                            // +0x14
    char  m_pad18[0x48 - 0x18];
};

// A row's icon (0x20 bytes each, six from +0x7D0).
struct SOnlineIcon
{
    CgsID id;                                   // +0x00
    int   m_08;                                 // +0x08
    char  m_pad0c[0x20 - 0x0c];
};

enum
{
    ONLINE_VISIBLE_ROWS = 6,
    ONLINE_MAX_ENTRIES  = 7,
};

class COnlineScreen3ABF34;
// What CLobbyClient::GetGameInfo (0x1BC710) reports about the joined game: copied from the lobby
// game record (placeholders; 0x3C bytes).
struct SLobbyGameInfo
{
    const char *m_name;                 // +0x00
    const char *m_owner;                // +0x04
    int         m_08;
    unsigned    m_trackLo;              // +0x0C
    int         m_10;
    int         m_mode;                 // +0x14
    char        m_18[2];
    char        m_ranked;               // +0x1A
    char        m_1b[4];
    unsigned char m_1f;                 // +0x1F
    unsigned    m_trackHi;              // +0x20
    unsigned    m_eventLo;              // +0x24
    unsigned    m_eventHi;              // +0x28
    char        m_2c[0x3c - 0x2c];
};

// Tour/lobby settings the lobby screen fills in (placeholders; owners: src/track/C_vt_003AA0F8.cpp).
extern CgsID g_tourEvent;               // 0x00463C30
extern CgsID g_tourTrack;               // 0x00463BD8
extern int   g_fe_463B00;               // 0x00463B00 the game's mode
extern bool  g_fe_463C65;               // 0x00463C65 ranked
extern int   g_fe_4D4B34;               // 0x004D4B34 set when the chosen track is available

void OnlineLoadGameInfo();              // 0xA3AA0

// EA's lobby library (non-LTCG, cdecl): the info record for a four-character tag ('self').
struct LobbyInfoT { char m_pad00[0x24]; int m_ping; };
extern "C" LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag);   // 0x216460
unsigned OnlineAveragePing();           // 0xA4800
bool OnlineConfirmPressed();
void OnlineCheckLobbyReady();           // 0xA19B0            // 0xA41B0
bool OnPlayerListEvent(int id, char valid, COnlineScreen3ABF34 *screen);   // 0x9FA30 (callback, cdecl)
bool OnPlayerName(const char *volatile tag, const char *name);                           // 0x9F790 (callback, cdecl)
extern bool g_fe_5A3759;                // 0x005A3759
// C_vt_003AB590's Release as the game inlines it: frees the widget's block on its layer.
inline void FeReleaseBlockWidget(C_vt_003AB590 &w)
{
    if (w.m_active) {
        void *&block = w.Raw<void *>(0x14);
        w.m_active = false;
        if (block) {
            g_feTexDict.Free(block, w.m_layer);
            block = 0;
        }
    }
}

// The button prompt's state byte (g_widgetMgr+0xF04, 0x550E34; 2 = a prompt waits for its answer).
inline unsigned char FePromptState() { return *((unsigned char *)&g_widgetMgr.m_w0E70 + 0x94); }

// Whether this console controls the session (inlined in 0xA19B0, 0xA1450, 0xA41B0): in a game its
// owner, else the host.
inline bool OnlineIsController()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (lobby->IsConnected() || g_fe_5A3759) {
        if (g_fe_5A375A)
            return lobby->IsGameOwner();
        return g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId;
    }
    return false;
}

inline bool FePromptWaiting()
{
    if (FePromptState() == 2)
        return true;
    return false;
}

extern int g_fe_4A1D4C;                 // 0x004A1D4C (added to the session's player count when scrolling)

class COnlineScreen3ABF34 : public CScreen
{
public:
    void Slot0();                       // 0x9EE60
    void Slot1();                       // 0xA1AB0 (clears the lobby's buddy callback)

    // Entries of the pop-up list.
    int  FindEntry(int id);             // 0xA48D0 (this EDX, id ESI)
    void AddEntry(int text, int id, bool enabled);  // 0xA4880 (this EAX, text ESI, id/enabled on the stack, ret 8)

    void SetRowStyle(int row, unsigned char flags);   // 0xA28F0 (row EAX, this ECX, flags EBX)
    void SetRowIcon(int row, CgsID id, int param);  // 0xA2A20 (row EAX, this EDX, id and param on the stack, ret 0xC)
    void ShowDetail();                  // 0xA3000 (this EAX)
    int  VehicleClass(CgsID id);        // 0xA3B30 (ret 8; this is unused): the class index of a vehicle id, else the id's low word
    void ScrollBack();                  // 0xA3420 (this ECX)
    void ShowRows();                    // 0x9FC20 (this ESI): resets the widgets and the row layout, state 1
    void ClosePopup();                  // 0xA2FC0 (this EAX)
    void ConfirmPrompt();               // 0xA1220 (this ESI)
    void PollPrompt();                  // 0x9F9C0 (this on the stack, ret 4)
    void Func_A01F0();                  // 0xA01F0 (this EAX): runs the chosen pop-up entry
    void SetRowCallbacks(int row);      // 0xA29C0 (row EAX, this ECX)

    char       m_pad04[0x188 - 0x04];
    SOnlineRow m_rows[ONLINE_VISIBLE_ROWS];     // +0x188
    char       m_pad338[0x7d0 - 0x338];         // (+0x320, +0xA10..: draw contexts)
    SOnlineIcon m_icons[ONLINE_VISIBLE_ROWS];   // +0x7D0
    char       m_pad890[0x1288 - 0x890];         // (+0xEE0: the rows' shared draw context)
    CMenuItem  m_items[ONLINE_MAX_ENTRIES];     // +0x1288
    int        m_ids[ONLINE_MAX_ENTRIES];       // +0x12C0
    unsigned char m_count;                      // +0x12DC entries in use
    char       m_pad12dd[0x1378 - 0x12dd];
    UTF16     *m_title;                         // +0x1378
    char       m_pad137c[0x1390 - 0x137c];
    int        m_top;                           // +0x1390 first visible row
    char       m_pad1394[0x13ac - 0x1394];
    char       m_state;                         // +0x13AC
    char       m_pad13ad[3];
};

typedef char CheckSize_COnlineScreen3ABF34[sizeof(COnlineScreen3ABF34) == 0x13B0 ? 1 : -1];

#endif
