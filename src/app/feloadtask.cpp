// The menus as a task of the program (CB3FrontEnd, vtable 0x3A9E7C): loads and leaves the front end and plays its movies
// with their sound. include/app/feloadtask.h describes the fields.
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
#include "core/consts/fifty.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "core/conv.h"
#include <xtl.h>
#include <stdio.h>
#include <string.h>
#include "input/options.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "frontend/screenmgr.h"
#include "frontend/felobby.h"
#include "frontend/widgetmgr.h"         // g_widgetMgr.m_carView.m_slotB
#include "audio/musicplayer.h"
#include "game/raceobj.h"
#include "app/appstate.h"
#include "render/graphicsmgr.h"
#include "cg1/audioengine.h"
#include "core/valuedb.h"
#include "game/eventrequest.h"
#include "frontend/loadscreen.h"
#include "frontend/menuflow.h"
#include "audio/soundmgr.h"
#include "audio/trackaudio.h"
#include "cg1/audiostream.h"
#include "gamemodes/memorytable.h"

#include "game/locks.h"
#include "world/environment.h"
#include "world/trackbloom.h"
#include "net/netsession_min.h"

#include "game/statustable.h"
#include "audio/sfxplayer.h"
#include "core/loadqueue.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
extern const char *const g_feMovieNames[130] = {         // 0x00383600
    "D:\\ovid\\Titles%d.xmv", "D:\\ovid\\dutch%d.xmv", "D:\\ovid\\englis%d.xmv", "D:\\ovid\\french%d.xmv",
    "D:\\ovid\\german%d.xmv", "D:\\ovid\\italia%d.xmv", "D:\\ovid\\japan%d.xmv", "D:\\ovid\\spanis%d.xmv",
    "D:\\ovid\\swedis%d.xmv", "D:\\ovid\\cri_rw%d.xmv", "D:\\ovid\\TrC_DUT.xmv", "D:\\ovid\\TrC_ENG.xmv",
    "D:\\ovid\\TrC_FRA.xmv", "D:\\ovid\\TrC_GER.xmv", "D:\\ovid\\TrC_ITA.xmv", "D:\\ovid\\TrC_JAP.xmv",
    "D:\\ovid\\TrC_SPA.xmv", "D:\\ovid\\TrC_SWE.xmv", "D:\\ovid\\TrD_DUT.xmv", "D:\\ovid\\TrD_ENG.xmv",
    "D:\\ovid\\TrD_FRA.xmv", "D:\\ovid\\TrD_GER.xmv", "D:\\ovid\\TrD_ITA.xmv", "D:\\ovid\\TrD_JAP.xmv",
    "D:\\ovid\\TrD_SPA.xmv", "D:\\ovid\\TrD_SWE.xmv", "D:\\tracks\\_FEMain.xmv", "D:\\ovid\\complock.xmv",
    "D:\\ovid\\muunlock.xmv", "D:\\ovid\\counlock.xmv", "D:\\ovid\\spunlock.xmv", "D:\\ovid\\suunlock.xmv",
    "D:\\ovid\\EndRace.xmv", "D:\\ovid\\EndCrsh.xmv", "D:\\ovid\\credits.xmv", "D:\\ovid\\SpcInv01.xmv",
    "D:\\ovid\\SpcInv02.xmv", "D:\\ovid\\SpcInv03.xmv", "D:\\ovid\\SpcPst01.xmv", "D:\\ovid\\SpcPst02.xmv",
    "D:\\ovid\\SpcPst03.xmv", "D:\\ovid\\SpcPst04.xmv", "D:\\ovid\\SpcPst05.xmv", "D:\\ovid\\SpcPst06.xmv",
    "D:\\ovid\\SpcPst07.xmv", "D:\\ovid\\SpcPst08.xmv", "D:\\ovid\\SpcPst09.xmv", "D:\\ovid\\SpcPst10.xmv",
    "D:\\ovid\\SigTkd01.xmv", "D:\\ovid\\SigTkd02.xmv", "D:\\ovid\\SigTkd03.xmv", "D:\\ovid\\SigTkd04.xmv",
    "D:\\ovid\\SigTkd05.xmv", "D:\\ovid\\SigTkd06.xmv", "D:\\ovid\\SigTkd07.xmv", "D:\\ovid\\SigTkd08.xmv",
    "D:\\ovid\\SigTkd09.xmv", "D:\\ovid\\SigTkd10.xmv", "D:\\ovid\\SigTkd11.xmv", "D:\\ovid\\SigTkd12.xmv",
    "D:\\ovid\\SigTkd13.xmv", "D:\\ovid\\SigTkd14.xmv", "D:\\ovid\\SigTkd15.xmv", "D:\\ovid\\SigTkd16.xmv",
    "D:\\ovid\\SigTkd17.xmv", "D:\\ovid\\SigTkd18.xmv", "D:\\ovid\\SigTkd19.xmv", "D:\\ovid\\SigTkd20.xmv",
    "D:\\ovid\\TkdTrp01.xmv", "D:\\ovid\\TkdTrp02.xmv", "D:\\ovid\\TkdTrp03.xmv", "D:\\ovid\\TkdTrp04.xmv",
    "D:\\ovid\\CrshHd01.xmv", "D:\\ovid\\CrshHd02.xmv", "D:\\ovid\\CrshHd03.xmv", "D:\\ovid\\CrshHd04.xmv",
    "D:\\ovid\\CrshHd05.xmv", "D:\\ovid\\CrshHd06.xmv", "D:\\ovid\\CrshHd07.xmv", "D:\\ovid\\CrshHd08.xmv",
    "D:\\ovid\\CrshHd09.xmv", "D:\\ovid\\CrshHd10.xmv", "D:\\tracks\\Alpine1.xmv", "D:\\tracks\\Alpine2.xmv",
    "D:\\tracks\\Alpine3.xmv", "D:\\tracks\\Alpine4.xmv", "D:\\tracks\\Riviera1.xmv", "D:\\tracks\\Riviera2.xmv",
    "D:\\tracks\\Riviera3.xmv", "D:\\tracks\\Riviera4.xmv", "D:\\tracks\\Riviera5.xmv", "D:\\tracks\\Vineyar1.xmv",
    "D:\\tracks\\Vineyar2.xmv", "D:\\tracks\\Vineyar3.xmv", "D:\\tracks\\Vineyar4.xmv", "D:\\tracks\\Vineyar5.xmv",
    "D:\\tracks\\WinterC1.xmv", "D:\\tracks\\WinterC2.xmv", "D:\\tracks\\WinterC3.xmv", "D:\\tracks\\WinterC4.xmv",
    "D:\\tracks\\WinterC5.xmv", "D:\\tracks\\WinterC6.xmv", "D:\\tracks\\Docksid1.xmv", "D:\\tracks\\Docksid2.xmv",
    "D:\\tracks\\Docksid3.xmv", "D:\\tracks\\Docksid4.xmv", "D:\\tracks\\Docksid5.xmv", "D:\\tracks\\GoldenC1.xmv",
    "D:\\tracks\\GoldenC2.xmv", "D:\\tracks\\GoldenC3.xmv", "D:\\tracks\\GoldenC4.xmv", "D:\\tracks\\GoldenC5.xmv",
    "D:\\tracks\\GoldenC6.xmv", "D:\\tracks\\IslandP1.xmv", "D:\\tracks\\IslandP2.xmv", "D:\\tracks\\IslandP3.xmv",
    "D:\\tracks\\IslandP4.xmv", "D:\\tracks\\Downtow1.xmv", "D:\\tracks\\Downtow2.xmv", "D:\\tracks\\Downtow3.xmv",
    "D:\\tracks\\SilverL1.xmv", "D:\\tracks\\SilverL2.xmv", "D:\\tracks\\SilverL3.xmv", "D:\\tracks\\SilverL4.xmv",
    "D:\\tracks\\Waterfr1.xmv", "D:\\tracks\\Waterfr2.xmv", "D:\\tracks\\Waterfr3.xmv", "D:\\tracks\\Waterfr4.xmv",
    "D:\\tracks\\Static.xmv", 0,
};
extern const int g_feMovieIds[130] = {                   // 0x00383808
    11, 23, 23, 23, 23, 23, 23, 23, 23, 36, 5, 5, 9, 13, 18, 21, 27, 5, 4, 4, 8, 12, 17, 20, 26, 4, 34, 24, 24, 2, 30,
    31, 32, 32, 11, 7, 7, 7, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29,
    29, 29, 29, 29, 29, 29, 29, 32, 32, 32, 32, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 36, 36, 36, 36, 36, 36, 36, 36,
    36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36,
    36, 36, 36, 36, 36, 36, 36, 36, 36, 0, 0,
};
extern const int g_feMovieFlags[130] = {                 // 0x00383A10
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
};
extern const int g_feMovieSizes[82] = {                  // 0x00383C18
    480, 480, 480, 480, 480, 480, 480, 480, 480, 480, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352,
    352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352,
    352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352,
    352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352, 352,
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants7(float r) { return r * krPopupWidth; }

// The file's own data. It must stand in front of the code: that decides where its texts (0x3A8428-0x3A8470) lie in memory.
const char *g_feMovieBank = "ovid\\movie.xwb";           // 0x003C8378
const char *g_feVoiceFile = "tracks\\_femain.rws";       // 0x003C837C
float g_feMovieGain = 1.0f;                              // 0x003C8380
const char *g_feMovieCfg = "../export/ValueDB/Sound/Movie.cfg"; // 0x003C8384
const char *g_feMovieGroup = "Sound/Front End";          // 0x003C8388
char g_feMovieName[36];                                  // 0x00420C64

// FUNCTION: 0x00014730
void FixupTextureTable(CPackedTable *table)
{
    table->Fixup();
    for (int i = 0; i < table->m_count; i++) {
        SPackedEntry *e = table->m_entries;
        ((CPackedTexture *)e[i].m_data)->Fixup();
    }
}

// The two objects at CB3FrontEnd+0x1B8 / +0x1BC; what they are is not known.
struct CFeSubObject
{
    virtual void V0() = 0;
    virtual void V1() = 0;
    virtual void V2() = 0;
    virtual void V3() = 0;
    virtual void V4() = 0;
};

// The fields of the loader that CB3FrontEnd::Reset writes.
struct SFeLoaderReset
{
    char  m_pad000[0x1B8];
    int   m_mode, m_owner;
    bool  m_1c0;
    char  m_pad1c1[0x1CC - 0x1C1];
    int   m_movieStream;
    char  m_pad1d0[0x1E4 - 0x1D0];
    int   m_1e4;
    char  m_pad1e8[0x204 - 0x1E8];
    int   m_204;
    char  m_pad208[0x210 - 0x208];
    int   m_210;
    char  m_pad214[0x21C - 0x214];
    int   m_21c, m_220;
    char  m_pad224[0x234 - 0x224];
    bool  m_234;
    char  m_pad235[0x238 - 0x235];
    int   m_step, m_movieState, m_movieIndex;
    char  m_pad244[0x248 - 0x244];
    int   m_248, m_24c, m_250, m_254, m_258;
    char  m_pad25c[0x261 - 0x25C];
    bool  m_261, m_262, m_263;
};

// FUNCTION: 0x00014760
void CB3FrontEnd::Reset()
{
    SFeLoaderReset *d = (SFeLoaderReset *)this;
    static bool s_gainRegistered;       // 0x004A1C7B
    d->m_1e4 = 0;
    d->m_204 = 0;
    d->m_220 = 0;
    d->m_210 = 0;
    d->m_21c = 1;
    if (!s_gainRegistered) {
        g_valueDB->m_registry.RegisterFloat("Gain", g_feMovieGroup, &g_feMovieGain, g_feMovieCfg, 0.0f, 0.0f, 0, 0);
        s_gainRegistered = true;
    }
    g_eventRequest.Reset();
    d->m_261 = false;
    d->m_step = 1;
    d->m_movieState = 0x18;
    *(int *)((char *)&g_menuFlow + 0x968) = 0;   // CB3MenuFlowFSM::m_968 (private)
    d->m_248 = 0x5E03E9D1;
    d->m_24c = 0x94413FA7;
    d->m_movieIndex = 0;
    d->m_250 = 1;
    d->m_258 = 0;
    d->m_254 = 0;
    d->m_movieStream = 0;
    d->m_262 = false;
    d->m_263 = false;
    d->m_234 = true;
    ResetFrontEndRequest(&g_frontEndRequest);
    g_frontEndRequest.m_awardsShown = true;     // the byte at 0x464015, not m_dirty 0x464014
    d->m_mode = 0;
    d->m_owner = 0;
    d->m_1c0 = true;
}

extern int g_rsCount;                       // 0x0075DB60
extern int g_rsList[];                      // 0x0075DE20
extern int g_rsQueuedTab[];                 // 0x0075DB80 + id * 4
extern int g_rsValueTab[];                  // 0x0075D4A0 + id * 4
#define g_worldTrackBloom IN_OBJECT(g_world, 0x12adb0, CTrackBloom *)  // 0x007397B0

#define g_loadQueue IN_OBJECT(g_game, 0x7c3c, CLoadQueue *)  // 0x004AEDDC (g_game+0x7C3C)
#define g_raceW4AED89 IN_OBJECT(g_game, 0x7be9, unsigned short *)  // 0x004AED89 (g_game+0x7BE9, two bytes set to 1)
extern float g_menuMusicFadeScale;                   // 0x003EC930
extern int g_language;                      // 0x0045B9BC
bool PlayerListChangedCallback(void *unused, CNetSession *session);   // 0x000FD710 (cdecl lobby callback)
bool NotifyLobbyEvent(int value, CNetSession *session); // 0x000FD720

// CMusicPlayer::SetMode (audio/musicplayer.h) once more for Start alone. ONLY-MATCHING: it must read m_mode through a
// plain reference, not the header's volatile one.
static __forceinline void MusicSetModeFwd(CMusicPlayer &m, int mode)
{
    int &cur = *(int *)&m.m_mode;
    int old = cur;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    float fade;
    if (mode == 5) {
        m.m_paused = 1;
        fade = g_sfxScaleD;
    } else {
        m.m_paused = 0;
        if (mode == 4 || mode == 6)
            fade = g_sfxScaleD;
        else
            fade = g_menuMusicFadeScale;
    }
    m.m_fade = fade;
    g_musicOn = (mode == 5 || mode == 6);
    if (old == mode)
        return;

    cur = mode;
    switch (old) {
    case 4:
        if (mode == 5 && m.m_state != 13) {
            stopB = false;
            stopA = false;
        }
        // fall through
    case 1:
    case 2:
    case 3:
    case 5:
        if (m.m_state != 1 || mode == 4) {
            if (stopA)
                m.StopAll();
            if (cur != 3 && stopB) {
                if (m.IsIdle() || !m.IsReady()) {
                    m.Restart();
                    restarted = true;
                }
                if (m.m_noSongForMode)
                    m.m_state = 11;
                else {
                    m.PrepareSong();
                    m.m_state = 0;
                }
            }
        }
        break;
    }
    if (cur == 4) {
        m.StopDjStream();
        if (!restarted && (!m.m_isBuiltIn || m.m_isIdle || !m.IsReady()))
            m.Restart();
        m.m_state = 0;
    }
}

// FUNCTION: 0x00014860 ?Start@CB3FrontEnd@@
// Front-end loader start (virtual slot 1): status table mode 0, stop the sounds, then the steps
// (+0x238) 1..0xC: the buffers for Data/Frontend.txd and Data/stagehed.bin, the environment,
// the bloom, the music player and the SFX banks; then the online lobby hookup, the menu flow's first
// state, the race task start and the view. Returns true when the front end can run.
bool CB3FrontEnd::Start()
{
    char *c = (char *)this;
    char *mp = (char *)&g_musicPlayer;
    if (g_feFade.m_carSlotsWait)
        return false;
    int &state = *(int *)(c + 0x238);
    switch (state) {
    case 0x18:                          // left by Stop (0x14D80): begin again
    case 1:
        if (!g_memoryManager.SetMode(0))
            return false;
        g_raceViewReset = false;
        g_raceViewFlag = false;
        g_raceW4AED89 = 0x101;
        g_soundMgr.StopAll();
        memset(c + 8, 0, 0x6C * 4);
        state = 2;
    case 2:
        *(int *)(c + 0x25C) = g_memoryManager.m_moviePackets.TryAcquire(g_memoryManager.mode);
        if (!*(int *)(c + 0x25C))
            return false;
        state = 3;
    case 3: {
        int buf = g_memoryManager.m_frontEndTextures.TryAcquire(g_memoryManager.mode);
        *(int *)(c + 0x1C8) = buf;
        if (!buf)
            return false;
        g_loadQueue.Load("Data/Frontend.txd", (bool *)(c + 0x261), (void *)buf, g_memoryManager.m_frontEndTextures.size);
        state = 4;
    }
    case 4:
        if (!c[0x261])
            return false;
        FixupTextureTable(*(CPackedTable **)(c + 0x1C8));
        LoadFeSlotTextures((SCarSlotTextures *)&g_carSlots);
        state = 5;
    case 5: {
        int buf = g_memoryManager.m_stageHeaders.TryAcquire(g_memoryManager.mode);
        *(int *)(c + 0x1CC) = buf;
        if (!buf)
            return false;
        c[0x262] = 0;
        g_loadQueue.Load("Data/stagehed.bin", (bool *)(c + 0x262), (void *)buf, g_memoryManager.m_stageHeaders.size);
        state = 6;
    }
    case 6:
        if (!c[0x262])
            return false;
        state = 7;
    case 7:
        if (!g_environment.LoadStep())
            return false;
        state = 8;
    case 8:
        if (!UpdateTrackBloom(&g_worldTrackBloom))
            return false;
        state = 9;
    case 9:
        MusicSetModeFwd(g_musicPlayer, 1);
        state = 0xA;
    case 0xA:
        if (!g_musicPlayer.PrepareStep(1))
            return false;
        state = 0xB;
    case 0xB:
        if (!g_sfx.LoadBanks(false))
            return false;
        state = 0xC;
    default:
        break;
    }
    if (((char *)&g_netSession)[0x92E8])
        g_netSession.m_lobby.Prepare(0x4D2, (void (*)(void *))PlayerListChangedCallback, &g_netSession,
                                         (void (*)(void *))NotifyLobbyEvent, &g_netSession, g_language);
    if (*(int *)&g_netSession == 0x17)
        g_netSession.ClearAllPlayers();
    ((CStateMachine *)&g_menuFlow)->SetState(*(CgsID *)(c + 0x248), 0);
    ((CTaskLink *)this)->CTaskLink::Start();
    g_frameTimerMode = 1;
    g_frameSaverOn = false;
    if (!g_rsQueuedTab[0x7F]) {
        g_rsQueuedTab[0x7F] = 1;
        g_rsList[g_rsCount] = 0x7F;
        g_rsCount++;
    }
    g_rsValueTab[0x7F] = 0x80000001;
    state = 0x17;
    g_graphicsManager.SetView(0);
    return true;
}

// FUNCTION: 0x00014c80 ?Update@CB3FrontEnd@@
// Runs the movie on the screen and fades out its sound once it is over. The two objects at the end must be read twice, for
// the test and for the call.
void CB3FrontEnd::Update()
{
    SFeLoaderData *d = (SFeLoaderData *)this;
    if (g_game.worldRunning && g_app.paused) {
        if (d->m_state == MOVIESTATE_DONE) {
            d->m_movie.Update();
            if (d->m_stream && d->m_stream->m_state != 0xB)
                d->m_stream->Resume();
            if (d->m_voice && d->m_voice->state != 6) {
                if (g_feMovieIds[d->m_240] == 0x22)
                    FadeOutStream(d->m_voice, 0, true);
                else
                    FadeOutStream(d->m_voice, 0, false);
            }
        }
        if (*(CFeSubObject **)((char *)this + 0x1B8))
            (*(CFeSubObject **)((char *)this + 0x1B8))->V2();
        if (*(CFeSubObject **)((char *)this + 0x1BC))
            (*(CFeSubObject **)((char *)this + 0x1BC))->V4();
    }
}

// FUNCTION: 0x00014d20 ?Render@CB3FrontEnd@@
void CB3FrontEnd::Render()
{
    D3DDevice_Clear(0, NULL, 0xF3, 0, 1.0f, 0);
    g_graphicsManager.m_feClearedFlag = true;
    if (g_feFade.m_screen == &g_screenMgr.m_carSelect || g_feFade.m_screen == &g_screenMgr.m_myBurnoutRewardsCar ||
        g_feFade.m_screen == &g_screenMgr.m_carAward ||
        (g_feFade.m_screen == &g_screenMgr.m_awardPresentation && g_screenMgr.m_awardPresentation.m_flag))
        RenderFrontEndWorld(&g_world, g_widgetMgr.m_carView.m_slotB);
}

// FUNCTION: 0x00014d80
// Leaving the front end: stops the movie and its soundtrack, gives back the three buffers
// (+0x25C, Frontend.txd +0x1C8, stagehed.bin +0x1CC), releases the stream buffer and the lobby, resets the
// lighting and the bloom, stops the owner and the mode, puts the music player back to mode 0
// and clears the menu-selection block.
void CB3FrontEnd::Stop()
{
    char *c = (char *)this;
    SFeLoaderData *d = (SFeLoaderData *)this;
    CloseMovie();
    StopMovie();
    g_memoryManager.m_moviePackets.busy = 2;
    *(int *)(c + 0x25C) = 0;
    d->m_buffer.Release();
    if (((char *)&g_netSession)[0x92E8])
        g_netSession.m_lobby.Release();
    g_memoryManager.m_frontEndTextures.busy = 2;
    *(int *)(c + 0x1C8) = 0;
    c[0x261] = 0;
    g_memoryManager.m_stageHeaders.busy = 2;
    *(int *)(c + 0x1CC) = 0;
    c[0x262] = 0;
    g_environment.ResetLighting();
    ResetTrackBloom(&g_worldTrackBloom);
    if (!g_rsQueuedTab[0x7F]) {     // RwXbSetRenderState's order (rw/rwcore.h)
        g_rsQueuedTab[0x7F] = 1;
        g_rsList[g_rsCount] = 0x7F;
        g_rsCount++;
    }
    g_rsValueTab[0x7F] = 0x80000001;
    CTaskLink *task = (CTaskLink *)this;
    task->reset = true;
    if (task->owner)
        task->owner->Release();
    if (task->mode)
        task->mode->Stop();
    g_memoryManager.m_modeHold = 2;
    char *mp = (char *)&g_musicPlayer;
    if (*(int *)(mp + 0x5FC)) {
        mp[0x62D] = 0;
        *(int *)(mp + 0x5FC) = 0;
    }
    g_musicPlayer.SetMode(0);
    c[0x263] = 0;
    *(int *)(c + 0x238) = 0x18;
    *(int *)((char *)&g_game + 0x2E0C0) = 0;     // 0x4D5260
    *(int *)((char *)&g_game + 0x2E0C4) = 0;     // 0x4D5264
    ResetAwardState(&g_frontEndRequest);
}

// The voice's volume (CStreamVoice +0x15C; the owner's header doesn't name it).
static __forceinline float *VoiceVolume(CStreamVoice *v)
{
    return (float *)((char *)v + 0x15C);
}

// FUNCTION: 0x00014fb0 ?LoadMovie@CB3FrontEnd@@
// Opens the soundtrack of the current movie (voice or stream) and sets its volume from the music
// and sfx percentages. Returns false only when the engine refuses to open it. Each of the four calls must keep its own
// `if (!..) return false`.
bool CB3FrontEnd::LoadMovie()
{
    CONV_STACK_THIS();
    SFeLoaderData *d = (SFeLoaderData *)this;
    int mode = g_musicPlayer.m_mode;
    if ((mode != 0 && mode != 3) || (d->m_voice && d->m_voice->state == 6))
        return true;
    int id = g_feMovieIds[d->m_240];
    if (id != 0x24) {
        if (id == 0x22) {
            if (!d->m_voice)
                d->m_voice = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        } else if (!d->m_stream) {
            d->m_stream = ((CAudioStreamPool *)&g_soundMgr.m_streams)->Allocate();
        }
        if (g_feMovieFlags[d->m_240] & 2) {
            id = g_feMovieIds[d->m_240];
            if (id == 0x22) {
                if (!((CFeStreamVoice *)d->m_voice)->Open(g_feVoiceFile, 0, 4, 0))
                    return false;
            } else {
                if (!d->m_stream->Play(g_feMovieBank, id, 0))
                    return false;
            }
        } else {
            id = g_feMovieIds[d->m_240];
            if (id == 0x22) {
                if (!((CFeStreamVoice *)d->m_voice)->Open(g_feVoiceFile, 0, 4, 0))
                    return false;
            } else {
                if (!d->m_stream->Play(g_feMovieBank, id, 0))
                    return false;
            }
        }
        float a = (float)g_optionMusicVolume * 0.01f;
        float b = (float)g_audioVolumeB * 0.01f;
        if (a > b) {
            if (d->m_stream) {
                float vol = g_feMovieGain * a;
                if (d->m_240 != 0)
                    vol *= 0.7f;
                d->m_stream->m_volume = vol;
            } else if (d->m_voice) {
                *VoiceVolume(d->m_voice) = g_feMovieGain * a;
            }
        } else {
            if (d->m_stream) {
                int m = d->m_240;
                if (m != 0 && m != 1 && m != 2 && m != 3 && m != 4 && m != 5 && m != 6 && m != 7 &&
                    m != 8 && m != 9)
                    d->m_stream->m_volume = g_feMovieGain * b * 0.7f;
                else
                    d->m_stream->m_volume = g_feMovieGain * b;
            } else if (d->m_voice) {
                *VoiceVolume(d->m_voice) = g_feMovieGain * b;
            }
        }
    } else {
        d->m_voice = 0;
    }
    return true;
}

// The fields of the loader that CB3FrontEnd::StreamReady uses.
struct SFeLoaderStream
{
    char  m_pad000[0x1D0];
    CXmvMovie m_movie;                  // +0x1D0
    char  m_pad234[0x23C - 0x234];
    int   m_movieState;                      // +0x23C
    int   m_movieIndex;                        // +0x240 movie index
    char  m_pad244[0x25C - 0x244];
    char *m_packets;                        // +0x25C the packet buffer
    char  m_pad260[0x264 - 0x260];
    bool  m_bufferActive;                        // +0x264 first byte of the stream buffer (CFeStreamBuffer)
    char  m_pad265[0x26C - 0x265];
    char *m_bufferRead, *m_bufferEnd, *m_bufferWrite;        // +0x26C read, end and write pointers
};

// The packet buffer's own fields (CFeStreamBuffer, 0x14 bytes at +0x264).
struct SFeBuf
{
    bool  m_active;                     // +0x00
    char  m_pad01[7];
    char *m_read, *m_end, *m_write;     // +0x08, +0x0C, +0x10
};

// Points an empty buffer at `base`. Must be a function of its own.
static __forceinline void FeBufInit(SFeBuf *b, char *base, int size)
{
    b->m_read = base;
    b->m_end = b->m_read + size;
    b->m_write = b->m_read;
    b->m_active = true;
}

// FUNCTION: 0x000151d0 ?StreamReady@CB3FrontEnd@@
// Once the loader is closed (0x18) sets up its packet buffer, then opens the current movie's file
// (one step per call); true when the open succeeded or has nothing to do.
bool CB3FrontEnd::StreamReady()
{
    SFeLoaderStream *d = (SFeLoaderStream *)this;
    switch (d->m_movieState) {
    case 0x18: {
        memset(d->m_packets, 0, g_memoryManager.m_moviePackets.size);
        FeBufInit((SFeBuf *)&d->m_bufferActive, d->m_packets, g_memoryManager.m_moviePackets.size);
        d->m_movieState = 2;
    }
        // fall through
    case 2:
        break;
    default:
        return true;
    }
    int idx = d->m_movieIndex;
    MATCH_VOLATILE int h;   // ONLY-MATCHING: volatile. The height is set and never used.
    if (idx < 0x52) {
        h = 0x280;
        if (g_pal50Hz)
            h = g_feMovieSizes[idx];
        else
            h = g_feMovieSizes[idx];
    } else {
        h = 0xC0;
        h = 0x90;
    }
    sprintf(g_feMovieName, g_feMovieNames[idx], 30);
    if (!d->m_movie.Open((SMovieHeap *)&d->m_bufferActive, g_feMovieFlags[d->m_movieIndex], g_feMovieName, 1.0f / 29.97f))
        return false;
    d->m_movieState = 0x17;
    return true;
}

// Fades a stream voice out (state 5, RenderWare stream state 1) unless it is already stopping, releases it
// to the voice pool and forgets it. __forceinline must stay.
static __forceinline void FeReleaseVoice(CStreamVoice *&slot)
{
    CStreamVoice *v = slot;
    if (v) {
        if (v->state != 5 && v->state != 4) {
            v->state = 5;
            RwStreamSetState(v->handle, 1);
        }
        v->m_196 = 0;
        slot->Close();
        g_soundMgr.m_voicePool.Release(slot);
        slot = NULL;
    }
}

// FUNCTION: 0x000152e0
// Stops the movie's soundtrack: the stream (+0x254) is closed and handed back to the engine's stream pool and the
// music player goes back to mode 1; the voice (+0x258) is faded out and released to the voice pool.
void CB3FrontEnd::StopMovie()
{
    CONV_STACK_THIS();
    SFeLoaderData *d = (SFeLoaderData *)this;
    if (d->m_stream) {
        d->m_stream->Close();
        g_soundMgr.m_streams.Free(d->m_stream);
        d->m_stream = NULL;
        g_musicPlayer.SetMode(1);
    }
    FeReleaseVoice(d->m_voice);
}

// FUNCTION: 0x000154a0
void CB3FrontEnd::CloseMovie()
{
    SFeLoaderData *d = (SFeLoaderData *)this;
    if (d->m_state != MOVIESTATE_CLOSED) {
        CXmvMovie *movie = &d->m_movie;
        XMVDecoder_TerminateImmediately(movie->m_decoder);
        movie->m_paused = true;
        while (!d->m_movieDone)
            movie->Update();
        movie->Close();
        d->m_buffer.Release();
    }
    d->m_state = MOVIESTATE_CLOSED;
}

// FUNCTION: 0x00015500
// Puts the loader into the step 0x19; what that means is not known.
void CB3FrontEnd::StartReplay()
{
    *(int *)((char *)this + 0x238) = 0x19;
}

// A size, 7 / 20 by 7 / 30, that game/gameobj.cpp has too; nothing reads it.
#include "core/vec2.h"
CVec2 g_unread3F8360(0.35f, 0.23333333f);                // 0x003F8360
