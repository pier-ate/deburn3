// Harness driver for src/frontend/widgets/heading.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#define FE_WIDGETMGR
// esc676: no FE_FEFREE / FE_ALLOC: CFeSpritePool::Free / Alloc are the real batch2d.cpp bodies (heading.r2d6.cpp)
#define FE_FREEROOT
#define FE_TITLETEXT_GAMEBODY   // esc282
#include "core/inobject.h"
#include "widget_standins.h"
#include "common/align.h"
#include "frontend/fetitle.h"
#include "frontend/scrollbar.h"
#include "cg1/fenode.h"
#include "audio/sfxplayer.h"
#include "frontend/posteventpage.h"
#include "render/graphicsmgr.h"

#define g_gameSubMode IN_OBJECT(g_eventRequest, 0x8, int *)  // 0x00463AF8
// g_k3A1248 (FeMedalDraw's pi/180), g_k3A7964 (FeTitleShowWinner's title x) and g_k3A2928: heading.consts.nogl.cpp.
#define g_screenMyBurnout IN_OBJECT(g_screenMgr, 0x2f0, char (*)[4])  // 0x00559680
#define g_screenMyBurnoutDevelopment IN_OBJECT(g_screenMgr, 0xf14, char (*)[4])  // 0x0055A2A4
#define g_screenMyBurnoutRecords IN_OBJECT(g_screenMgr, 0xff8, char (*)[4])  // 0x0055A388
#define g_screenRecordsSelect IN_OBJECT(g_screenMgr, 0x3294, char (*)[4])  // 0x0055C624
#define g_screenMyBurnoutProgress IN_OBJECT(g_screenMgr, 0x1004, char (*)[4])  // 0x0055A394
#define g_screenMyBurnoutRewards IN_OBJECT(g_screenMgr, 0x1030, char (*)[4])  // 0x0055A3C0
#define g_screenMyBurnoutRewardsTrophies IN_OBJECT(g_screenMgr, 0x1068, char (*)[4])  // 0x0055A3F8
#define g_screenMyBurnoutRewardsCar IN_OBJECT(g_screenMgr, 0x1078, char (*)[4])  // 0x0055A408
#define g_screenMyBurnoutRewardsHeadlines IN_OBJECT(g_screenMgr, 0x1090, char (*)[4])  // 0x0055A420
#define g_screenMyBurnoutRewardsStats IN_OBJECT(g_screenMgr, 0x10a0, char (*)[4])  // 0x0055A430
#define g_screenMyBurnoutProfile IN_OBJECT(g_screenMgr, 0x17d0, char (*)[4])  // 0x0055AB60
#define g_screenMyBurnoutProfileLoad IN_OBJECT(g_screenMgr, 0x17d8, char (*)[4])  // 0x0055AB68
#define g_screenMyBurnoutProfileSave IN_OBJECT(g_screenMgr, 0x17e4, char (*)[4])  // 0x0055AB74
#define g_screenMyBurnoutProfileRename IN_OBJECT(g_screenMgr, 0x180c, char (*)[4])  // 0x0055AB9C
#define g_screenMyBurnoutProfileCreateNew IN_OBJECT(g_screenMgr, 0x1810, char (*)[4])  // 0x0055ABA0
#define g_screenMyBurnoutSettings IN_OBJECT(g_screenMgr, 0x1834, char (*)[4])  // 0x0055ABC4
#define g_screenMyBurnoutSettingsAudio IN_OBJECT(g_screenMgr, 0x185c, char (*)[4])  // 0x0055ABEC
#define g_screenMyBurnoutSettingsGameplay IN_OBJECT(g_screenMgr, 0x18b4, char (*)[4])  // 0x0055AC44
#define g_screenMyBurnoutSettingsEATrax IN_OBJECT(g_screenMgr, 0x18f0, char (*)[4])  // 0x0055AC80
#define g_screenMyBurnoutSettingsController IN_OBJECT(g_screenMgr, 0x22c0, char (*)[4])  // 0x0055B650
#define g_screenMyBurnoutAutoSave IN_OBJECT(g_screenMgr, 0x2320, char (*)[4])  // 0x0055B6B0
#define g_screenMyBurnoutTraining IN_OBJECT(g_screenMgr, 0x2324, char (*)[4])  // 0x0055B6B4
#define g_screenOnlineLobby IN_OBJECT(g_screenMgr, 0x3810, char (*)[4])  // 0x0055CBA0
#define g_screenOnlineMenu IN_OBJECT(g_screenMgr, 0x4bc0, char (*)[4])  // 0x0055DF50
#define g_screenOnlineGameCreateOptions IN_OBJECT(g_screenMgr, 0x4bfc, char (*)[4])  // 0x0055DF8C
#define g_screenOnlineGameCreate IN_OBJECT(g_screenMgr, 0x4cec, char (*)[4])  // 0x0055E07C
#define g_screenOnlineJoinGame IN_OBJECT(g_screenMgr, 0x4d20, char (*)[4])  // 0x0055E0B0
#define g_screenOnlineConnecting IN_OBJECT(g_screenMgr, 0x6840, char (*)[4])  // 0x0055FBD0
#define g_screenOnlineSignIn IN_OBJECT(g_screenMgr, 0x684c, char (*)[4])  // 0x0055FBDC
#define g_screenOnlineFeedback IN_OBJECT(g_screenMgr, 0x6be0, char (*)[4])  // 0x0055FF70
#define g_screenOnlineLoginToLobby IN_OBJECT(g_screenMgr, 0x6c3c, char (*)[4])  // 0x0055FFCC
#define g_screenOnlineBuddiesMenu IN_OBJECT(g_screenMgr, 0x6c5c, char (*)[4])  // 0x0055FFEC
#define g_screenOnlineRankingsMenu IN_OBJECT(g_screenMgr, 0x6dbc, char (*)[4])  // 0x0056014C
#define g_screenOnlineReadMailMenu IN_OBJECT(g_screenMgr, 0x6df4, char (*)[4])  // 0x00560184
#define g_screenOnlineCrashRecordsMenu IN_OBJECT(g_screenMgr, 0x6e20, char (*)[4])  // 0x005601B0
#define g_screenOnlineRecordsDisplayMenu IN_OBJECT(g_screenMgr, 0x6e40, char (*)[4])  // 0x005601D0
#define g_screenOnlineLobbySelect IN_OBJECT(g_screenMgr, 0x7d70, char (*)[4])  // 0x00561100
#define g_screenOnlineTrackRecordsMenu IN_OBJECT(g_screenMgr, 0x9500, char (*)[4])  // 0x00562890
#define g_screenOnlineNewsMenu IN_OBJECT(g_screenMgr, 0x9518, char (*)[4])  // 0x005628A8
#define g_screenOnlineOptimatchMenu IN_OBJECT(g_screenMgr, 0x9550, char (*)[4])  // 0x005628E0
#define g_screenOnlineOptimatchOptions IN_OBJECT(g_screenMgr, 0xaea0, char (*)[4])  // 0x00564230
#define g_screenCreateAccount1Menu IN_OBJECT(g_screenMgr, 0xaef4, char (*)[4])  // 0x00564284
#define g_screenOnlineDupNameMenu IN_OBJECT(g_screenMgr, 0xb0a8, char (*)[4])  // 0x00564438
#define g_screenOnlineOpenLobby IN_OBJECT(g_screenMgr, 0xb100, char (*)[4])  // 0x00564490
#define g_screenOnlineGameOptions IN_OBJECT(g_screenMgr, 0xb570, char (*)[4])  // 0x00564900
#define g_screenOnlineWait IN_OBJECT(g_screenMgr, 0xbc78, char (*)[4])  // 0x00565008
#define g_screenOnlineWaitingForPlayers IN_OBJECT(g_screenMgr, 0xbc7c, char (*)[4])  // 0x0056500C
#define g_screenOnlineCrashResults IN_OBJECT(g_screenMgr, 0xbc80, char (*)[4])  // 0x00565010
#define g_screenOnlineUploadResults IN_OBJECT(g_screenMgr, 0xbcd0, char (*)[4])  // 0x00565060
#define g_screenOnlinePlayerStats IN_OBJECT(g_screenMgr, 0xbda0, char (*)[4])  // 0x00565130
#define g_screenOnlineSelectTrack IN_OBJECT(g_screenMgr, 0xc9c0, char (*)[4])  // 0x00565D50
#define g_screenOnlinePlayersMenu IN_OBJECT(g_screenMgr, 0xd020, char (*)[4])  // 0x005663B0
#define g_screenSingleEventGameOptions IN_OBJECT(g_screenMgr, 0x2340, char (*)[4])  // 0x0055B6D0
#define g_screenCarSelect IN_OBJECT(g_screenMgr, 0x2b8, char (*)[4])  // 0x00559648
#define g_screenCrashJunctionSelect IN_OBJECT(g_screenMgr, 0x3304, char (*)[4])  // 0x0055C694
#define g_screenCrashNav IN_OBJECT(g_screenMgr, 0xce0, char (*)[4])  // 0x0055A070
#define g_screenMultiplayerGameOptions IN_OBJECT(g_screenMgr, 0x2a08, char (*)[4])  // 0x0055BD98
#define g_screenMultiplayerModeSelect IN_OBJECT(g_screenMgr, 0x30d0, char (*)[4])  // 0x0055C460
#define g_screenMultiplayerNames IN_OBJECT(g_screenMgr, 0x3194, char (*)[4])  // 0x0055C524
#define g_screenPartyCrashSetup IN_OBJECT(g_screenMgr, 0xb40, char (*)[4])  // 0x00559ED0
#define g_screenGenericVSelect IN_OBJECT(g_screenMgr, 0x214, char (*)[4])  // 0x005595A4
void *volatile g_escScr[] = {g_screenMyBurnout,g_screenMyBurnoutDevelopment,g_screenMyBurnoutRecords,g_screenRecordsSelect,g_screenMyBurnoutProgress,g_screenMyBurnoutRewards,g_screenMyBurnoutRewardsTrophies,g_screenMyBurnoutRewardsCar,g_screenMyBurnoutRewardsHeadlines,g_screenMyBurnoutRewardsStats,g_screenMyBurnoutProfile,g_screenMyBurnoutProfileLoad,g_screenMyBurnoutProfileSave,g_screenMyBurnoutProfileRename,g_screenMyBurnoutProfileCreateNew,g_screenMyBurnoutSettings,g_screenMyBurnoutSettingsAudio,g_screenMyBurnoutSettingsGameplay,g_screenMyBurnoutSettingsEATrax,g_screenMyBurnoutSettingsController,g_screenMyBurnoutAutoSave,g_screenMyBurnoutTraining,g_screenOnlineLobby,g_screenOnlineMenu,g_screenOnlineGameCreateOptions,g_screenOnlineGameCreate,g_screenOnlineJoinGame,g_screenOnlineConnecting,g_screenOnlineSignIn,g_screenOnlineFeedback,g_screenOnlineLoginToLobby,g_screenOnlineBuddiesMenu,g_screenOnlineRankingsMenu,g_screenOnlineReadMailMenu,g_screenOnlineCrashRecordsMenu,g_screenOnlineRecordsDisplayMenu,g_screenOnlineLobbySelect,g_screenOnlineTrackRecordsMenu,g_screenOnlineNewsMenu,g_screenOnlineOptimatchMenu,g_screenOnlineOptimatchOptions,g_screenCreateAccount1Menu,g_screenOnlineDupNameMenu,g_screenOnlineOpenLobby,g_screenOnlineGameOptions,g_screenOnlineWait,g_screenOnlineWaitingForPlayers,g_screenOnlineCrashResults,g_screenOnlineUploadResults,g_screenOnlinePlayerStats,g_screenOnlineSelectTrack,g_screenOnlinePlayersMenu,g_screenSingleEventGameOptions,g_screenGenericVSelect,g_screenCarSelect,g_screenCrashJunctionSelect,g_screenCrashNav,g_screenMultiplayerGameOptions,g_screenMultiplayerModeSelect,g_screenMultiplayerNames,g_screenPartyCrashSetup,g_screenGenericVSelect};
CB3HeadingComponent g_widget;


void *volatile g_esc490[] = { &g_frontEndShared.m_white, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, &g_sfx, g_medalTextures,
                              &g_graphicsManager.m_font };
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
// FeTitleBackDraw's colours, arc size and arc texture (written by the game's front-end set-up elsewhere).
CVec4 g_fe_407250;  

void *volatile g_escBackDraw[] = { &g_frontEndShared.m_black, &g_frontEndShared.m_panelA, &g_frontEndShared.m_panelB,
                                   /* esc284: g_fe_407250/407240 unescaped (game W0 A0) */ &g_feTitleArcTexture, g_2dCorners };
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: pts=EAX, colour=ECX, origin/count/uvs on the stack; the game's declaration order (esc99/esc100:
// pts stored first, colour pinned to ECX by a shift count).
static void *volatile g_esc2;
int g_stripColourShift, g_flatColourShift;
// esc676: Draw2DTexturedStrip = the real batch2d.cpp body (r2d6 case file).
#include "common/pin.h"
// 0x1C7C90 Draw2DStrip: pts=EAX, colour=ECX, origin and count on the stack, caller-pop.
// esc676: Draw2DStrip = the real batch2d.cpp body (r2d6 case file).
// 0x1C7EC0 DrawFeColouredQuad: corners=EAX, origin/count/colours on the stack.
// esc676: DrawFeColouredQuad = the real batch2d.cpp body (r2d6 case file).

// 0x1C0F50: font=EDI, text=EDX, XMM0; a leaf that keeps XMM2 (the real shape).
__declspec(noinline) float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
// 0xF68E0 CFeSprite::SetText is the real body of textsprites.cpp (heading.textsprite.cpp; q21x).
// 0x1412B0 CSfxPlayer::PlayMedal: this=ESI, medal=EAX, ding=CL; a leaf-ish function that keeps ESI.
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    g_feSink[10] = medal;
    g_feSink[11] = ding;
    g_feClob();
    m_selectStarted = true;
    g_feSink[12] = m_inGame;
}



// FeTitleShowWinner (0xC8CD0) callees and globals.
#include "core/textbank.h"
#include "net/netsession.h"
#include "game/racers.h"
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord);   // 0x5A920
void __stdcall FeTitleShowWinner(CB3HeadingComponent *w, int style);                     // 0xC8CD0
// 0xC8F10 FeTitleSetStyle: frontend/widgetmgr.h
extern "C" char g_netSessionStorage[0x31000];   // no vtable of CLobbyClient wanted
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escApply[] = { &g_textBank, &g_netSession, &g_raceState, &g_onlineStage, &g_frontEndShared.m_strings.m_next };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    w->UpdateFrame(g_feSink[12]);
    ALIGN_PROVIDER();
    g_widget.SetText(g_feSink[4], (const unsigned short *)g_feSink[5]);
    g_widget.ShowMedal(g_feSink[7], (short)g_feSink[8]);
    ShowWinnerCaption(g_feSink[9], &g_widget);
    FeTitleShowWinner(&g_widget, g_feSink[10]);
    FeTitleSetStyle(&g_widget, g_feSink[11]);
}
