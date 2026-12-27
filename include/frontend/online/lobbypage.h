// CB3OnlineLobbyPage, the online lobby screen CB3OnlineLobbyPageStorage (src/frontend/online/lobbypage.cpp,
// 0x9EA20-0xA4900, size 0x13B0): the player/game list with its detail rows.
#ifndef FRONTEND_ONLINE_LOBBYPAGE_H
#define FRONTEND_ONLINE_LOBBYPAGE_H

#include "core/inobject.h"
#include "core/vec4init.h"
#include "frontend/online/onlinescreens.h"
#include "cg1/unicode.h"
#include "cg1/fenode.h"                 // FeDrawIconTextAt (0x1C4A00)
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "net/netvoice.h"               // g_netComms (the voice chat state)
#include "net/netmsg.h"
#include "cg1/wstring.h"                 // IntToWStr, g_minusSign
#include "frontend/fedraw.h"            // DrawFeIconRow, SizeFeIconRow (the bar callbacks)

// Column draw callbacks of the list rows (2D library): DrawFeIcon 0x1C4320 (frontend/fedraw.h)
// and FeDrawIconTextAt 0x1C4A00 (cg1/fenode.h); the icon pair 0xED280/0xED6A0 is DrawFeIconBox /
// SizeFeIconBox (fedraw.h).

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);         // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);     // 0x1C4750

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

class CB3OnlineLobbyPage;
// What CLobbyClient::GetGameInfo (0x1BC710) reports about the joined game: copied from the lobby
// game record (0x3C bytes).
struct SLobbyGameInfo
{
    const char *m_name;                 // +0x00
    const char *m_owner;                // +0x04
    int         m_maxPlayers;
    unsigned    m_trackLo;              // +0x0C
    int         m_10;
    int         m_mode;                 // +0x14
    char        m_18[2];
    char        m_redTeamInfiniteBoost;               // +0x1A
    char        m_1b[4];
    unsigned char m_numLaps;                 // +0x1F
    unsigned    m_trackHi;              // +0x20
    unsigned    m_eventLo;              // +0x24
    unsigned    m_eventHi;              // +0x28
    char        m_2c[0x3c - 0x2c];
};

// Tour/lobby settings the lobby screen fills in.
#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
#define g_tourTrack IN_OBJECT(g_eventRequest, 0xe8, CgsID *)  // 0x00463BD8
#define g_onlineRaceType IN_OBJECT(g_eventRequest, 0x10, int *)  // 0x00463B00 the game's mode
#define g_redTeamInfiniteBoost IN_OBJECT(g_eventRequest, 0x175, bool *)  // 0x00463C65 ranked
#define g_onlineNumLaps IN_OBJECT(g_game, 0x2d994, int *)  // 0x004D4B34 set when the chosen track is available

void OnlineLoadGameInfo();              // 0xA3AA0

// EA's lobby library: the info record for a four-character tag ('self').
struct LobbyInfoT { char m_pad00[0x24]; int m_ping; };
extern "C" LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag);   // 0x216460
unsigned OnlineAveragePing();           // 0xA4800
bool OnlineConfirmPressed();
void OnlineCheckLobbyReady();           // 0xA19B0            // 0xA41B0
bool OnPlayerListEvent(int id, char valid, CB3OnlineLobbyPage *screen);   // 0x9FA30 (callback, cdecl)
bool OnPlayerName(const char *tag, const char *name);                           // 0x9F790 (callback, cdecl)
#ifndef OWN_g_fe_5A3759
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
#else
extern bool g_onlineStage;  // 0x005A3759
#endif
// CB3TableSelectComponent's Release as the game inlines it: frees the widget's block on its layer.
inline void FeReleaseBlockWidget(CB3TableSelectComponent &w)
{
    if (w.m_active) {
        void *&block = w.Raw<void *>(0x14);
        w.m_active = false;
        if (block) {
            g_feFade.m_texDict.Free(w.m_layer, block);
            block = 0;
        }
    }
}

// The button prompt's state byte (g_widgetMgr+0xF04, 0x550E34; 2 = a prompt waits for its answer).
inline unsigned char FePromptState() { return *((unsigned char *)&g_widgetMgr.m_messageBox + 0x94); }

// Whether this console controls the session (inlined in 0xA19B0, 0xA1450, 0xA41B0): in a game its
// owner, else the host.
__forceinline bool OnlineIsController()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (lobby->AmIInGame() || g_onlineStage) {
        if (g_onlineMenus)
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

class CB3OnlineLobbyPage : public CScreen
{
public:
    void Update();                       // 0x9EE60
    void Release();                       // 0xA1AB0 (clears the lobby's buddy callback)
    bool Open(int arg);                 // 0x9EA20 (this=EAX, arg (a UTF-8 title) on the stack, ret 4; returns true)
    void LayoutScreen();                  // 0xA1AC0 (this=ESI)
    void UpdateHints();                 // 0xA30D0 (this on the stack, ret 4)

    // Entries of the pop-up list.
    int  FindEntry(int id);             // 0xA48D0 (this EDX, id ESI)
    void AddEntry(int text, int id, bool enabled);  // 0xA4880 (this EAX, text ESI, id/enabled on the stack, ret 8)

    void SetRowStyle(int row, unsigned char flags);   // 0xA28F0 (row EAX, this ECX, flags EBX)
    void SetRowIcon(int row, CgsID id, int param);  // 0xA2A20 (row EAX, this EDX, id and param on the stack, ret 0xC)
    void ShowDetail();                  // 0xA3000 (this EAX)
    void BuildGameOptionsText();        // 0xA3D80 (this on the stack, ret 4): the joined game's one-line options text at +0x1384
    int  GetCarClass(CgsID id);        // 0xA3B30 (ret 8; this is unused): the class index of a vehicle id, else the id's low word
    void ScrollBack();                  // 0xA3420 (this ECX)
    void ShowRows();                    // 0x9FC20 (this ESI): resets the widgets and the row layout, state 1
    void ClosePopup();                  // 0xA2FC0 (this EAX)
    void ConfirmPrompt();               // 0xA1220 (this ESI)
    void PollPrompt();                  // 0x9F9C0 (this on the stack, ret 4)
    void UpdateSelectPlayerPageMode();  // 0xA0BF0 (this=EDI): list navigation with the pad's up/down/accept of the active player
    void UpdateBuddyDetailsPageMode();  // 0xA0EA0 (this=EAX): the buddy details page's input
    void RebuildList();                 // 0xA3460 (this=EAX)
    void ShowLobbyMenu();                  // 0x9FE30 (this=EAX)
    void UpdateNormalPageMode();        // 0xA07F0 (this=EAX): the pop-up list's input
    void ShowPlayerMenu();                  // 0xA01F0 (this EAX): runs the chosen pop-up entry
    void SetRowCallbacks(int row);      // 0xA29C0 (row EAX, this ECX)
    void PollKickPrompt();                  // 0xA1450 (this=EAX)
    void UpdateConfirmLeave();                  // 0xA1870 (this=EAX)
    void UpdateLaunchGame();                  // 0xA1560 (this=EAX)
    void UpdateKeyboard();                  // 0x9F7D0 (this=EAX): menu buttons of the lobby
    void UpdateNATData();               // 0xA05B0 (this on the stack, ret 4): lobby readiness and NAT link checks between the peers
    void UpdateVoIP();                  // 0x9FA60 (this on the stack, ret 4): per-frame voice chat upkeep
    void HandleError(int code);          // 0x9ED10 (this=ECX, code=EAX): closes the open widgets and shows lobby error `code` (state 0x10)
    bool CheckCarClassLimit(CgsID id, bool flag);   // 0xA3C40 (this=EAX, id and flag on the stack, ret 0xC): whether the vehicle `id` fits the game's class limits
    void UpdateBuddyBanningMode();                  // 0xA1250 (this=EAX): state 5 prompt poll (ban/block the buddy at +0x50)
    void OnKeyboardDone();                  // 0xA2DC0 (this=EAX): the text entry was confirmed (state 2: chat line, state 5: message)
    void UpdateLatency();                  // 0xA16E0 (this on the stack, ret 4): refreshes every row's signal bars
    // Per-row helpers: `row` is a list row; rows outside the visible window are ignored.
    void SetRowLabel(int row, const char *name, bool flagA, bool flagB);   // 0xA2640 (row EAX, name EDX, this EDI, flagB BL, flagA on the stack, ret 4)
    void SetPlayerHeadsetStatus(int row, int value, bool flagA, bool flagB);          // 0xA2760 (row EAX, value ECX, this EDI, flagB BL, flagA on the stack, ret 4)
    void SetRowBars(int row, int level);                                   // 0xA2AE0 (row EAX, this ECX, level ESI)
    void ClearRow(int row);                                                // 0xA2C20 (row EAX, this ESI)
    template <class T> T &At(int offset) { return *(T *)((char *)this + offset); }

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

typedef char CheckSize_COnlineScreen3ABF34[sizeof(CB3OnlineLobbyPage) == 0x13B0 ? 1 : -1];


// A row's bar record (0x50 bytes each, six from +0xF20): the colour and the level 0..3 (-1: none).
struct SOnlineBarF34
{
    CVec4 colour;                       // +0x00
    char  m_pad10[0x48 - 0x10];
    int   level;                        // +0x48
    char  m_pad4c[4];
};

// The draw context of a row icon (FeDrawIcon's ctx: 0x34 bytes at the rows' icon slots): a colour,
// then the size, pivot and UV rectangle of the image, and its texture.
struct SOnlineIconCtx
{
    CVec4 colour;                       // +0x00
    CVec2 size;                         // +0x10
    CVec2 pivot;                        // +0x18
    CVec2 uv0;                          // +0x20
    CVec2 uv1;                          // +0x28
    struct CTexture *texture;           // +0x30
};
// A network player's connection quality (probably seconds of lag, +0x5D8).
inline float &OnlinePlayerLag(CNetPlayer *p) { return *(float *)((char *)p + 0x5D8); }

// A player's voice-state message (+0xC58 in the player object; src/net/netmsgvoicestate.cpp).
struct CNetMsgVoiceState : CNetMsgHeader
{
    unsigned char state;        // +0x10
    void Post(unsigned char st);    // 0xFBD90 (this=EAX, st=DL)
};
template <class T> inline T &PlayerAt(CNetPlayer *p, int offset) { return *(T *)((char *)p + offset); }

// The vehicle a network player chose (+0x4D8).
inline CgsID OnlinePlayerVehicle(CNetPlayer *p) { return *(CgsID *)((char *)p + 0x4D8); }
// 0x0057C3CA is g_localPlayerKey.m_32 (gamemodes/modec.h).

// The online players' input records (0x4AE724, stride 0x188; the active one is selected by the
// signed byte at 0x4AED45). Only the fields the lobby screen reads.
struct COnlinePlayerInput
{
    char  m_pad00[0x28];
    short m_up;                         // +0x28 up (0xA0BF0)
    char  m_pad2a[0x34 - 0x2a];
    short m_down;                         // +0x34 down
    char  m_pad36[0x40 - 0x36];
    short m_accept;                         // +0x40 accept (0xAE320)
    short m_acceptHeld;                     // +0x42 the same input is down
    char  m_pad44[0x58 - 0x44];
    short m_back;                         // +0x58 (0xA0BF0: the kick prompt request)
    char  m_pad5a[0x72 - 0x5a];
    short m_72;                         // +0x72 (cleared when the screen reads it, 0x9FA60)
    char  m_pad74[0x7c - 0x74];
    short m_7C;                         // +0x7C nonzero while the player may start the game
    char  m_pad7e[0x88 - 0x7e];
    short m_88;                         // +0x88 (0xA0BF0)
    char  m_pad8a[0x188 - 0x8a];
};
#define g_onlinePlayers IN_OBJECT(g_game, 0x7584, COnlinePlayerInput (*)[])  // 0x004AE724
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45
#define g_numEventPlayers IN_OBJECT(g_eventRequest, 0x1c, int *)  // 0x00463B0C (the lobby screen's m_5000)
#define g_hostPlayerId IN_OBJECT(g_netSession, 0x30dc0, int *)  // 0x005A3740 (the lobby's host id)

// Colours of the list rows (0x4054B0: normal, highlighted, own). The front end's item
// colours are g_feFade.colour (0x557880), g_feFade.m_selected (+0x10) and g_feFade.m_highlight (+0x20).
extern CVec4F g_feRowColours[3];                // 0x004054B0

// Text-size callback of an icon (stored at +0x15C of the screen's rows by Update): the icon's
// size in pixels, doubled in x plus two (0xA4790).
void OnlineIconSize(CVec2 *out, int unused, SOnlineIconCtx *ctx);

// The placement a row's icons are drawn into (position, scale and a colour multiplied in).
struct SOnlineTint
{
    char  pad[0x20];
    CVec2 pos;                          // +0x20
    CVec2 size;                         // +0x28
    CVec4 colour;                       // +0x30
};
// Draw callback of a row's arrow pair (cdecl, 0xA4220): a left and a right icon around the cell centre.
void OnlineArrowsDraw(const CVec2 *origin, const CVec2 *extent, int unused, const SOnlineTint *tint);

#endif
