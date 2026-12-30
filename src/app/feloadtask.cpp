// The menus as a task of the program (CB3FrontEnd, vtable 0x3A9E7C): loads and leaves the front end and plays its movies
// with their sound. include/app/feloader.h describes the fields.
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
#include "frontend/carpictures.h"
#include "frontend/widgetmgr.h"         // g_widgetMgr.m_carView.m_visibleSlot
#include "audio/musicplayer.h"
#include "game/b3game.h"
#include "app/appstate.h"
#include "render/graphicsmgr.h"
#include "cg1/audioengine.h"
#include "core/valuedb.h"
#include "game/eventrequest.h"
#include "frontend/raceresults.h"
#include "frontend/menuflow.h"
#include "audio/soundmgr.h"
#include "audio/trackaudio.h"
#include "cg1/audiostream.h"
#include "gamemodes/memorymanagerxbox.h"

#include "game/memoryblock.h"
#include "world/environment.h"
#include "world/statictrack.h"
#include "net/netsession.h"

#include "game/memorymanager.h"
#include "core/loadsteps.h"             // LOADSTEP_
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

// FUNCTION: 0x00014760
// Start-up: no movie, nothing loaded, and the menus shall begin with the films before the title.
void CB3FrontEnd::Construct()
{
    CB3FrontEnd *d = this;
    static bool s_gainRegistered;       // 0x004A1C7B
    d->m_movie.m_frames[0].m_surface = 0;
    d->m_movie.m_frames[1].m_surface = 0;
    d->m_movie.m_decoder = 0;
    d->m_movie.m_current = 0;
    d->m_movie.m_state = 1;
    if (!s_gainRegistered) {
        g_valueDB->m_registry.RegisterFloat("Gain", g_feMovieGroup, &g_feMovieGain, g_feMovieCfg, 0.0f, 0.0f, 0, 0);
        s_gainRegistered = true;
    }
    g_eventRequest.Reset();
    d->m_texturesLoaded = false;
    d->m_loadState = LOADSTEP_BEGIN;
    d->m_movieState = MOVIESTATE_CLOSED;
    g_menuFlow.m_menuFlowType = 0;
    d->m_firstMenuState[0] = 0x5E03E9D1;        // the two halves of kMenuStateLogoVideos (frontend/menustates.h)
    d->m_firstMenuState[1] = 0x94413FA7;
    d->m_movieNumber = 0;
    d->m_250 = 1;
    d->m_voice = 0;
    d->m_stream = 0;
    d->m_stageHeaders = 0;
    d->m_stageHeadersLoaded = false;
    d->m_firstSeriesStage = 0;
    d->m_profileResetPending= true;
    ResetFrontEndRequest(&g_frontEndRequest);
    g_frontEndRequest.m_awardsShown = true;     // the byte at 0x464015, not m_dirty 0x464014
    mode = 0;
    owner = 0;
    reset = true;
}

extern int g_rsCount;                       // 0x0075DB60
extern int g_rsList[];                      // 0x0075DE20
extern int g_rsQueuedTab[];                 // 0x0075DB80 + id * 4
extern int g_rsValueTab[];                  // 0x0075D4A0 + id * 4
#define g_worldStaticTrack IN_OBJECT(g_world, 0x12adb0, CB3StaticTrack *)  // 0x007397B0

#define g_loadQueue IN_OBJECT(g_game, 0x7c3c, CLoadQueue *)  // 0x004AEDDC (g_game+0x7C3C)
#define g_rumbleStop IN_OBJECT(g_game, 0x7be9, unsigned short *)  // 0x004AED89 (g_game+0x7BE9, two bytes set to 1)
extern float g_menuMusicFadeScale;                   // 0x003EC930
extern int g_language;                      // 0x0045B9BC
bool PlayerListChangedCallback(void *unused, CNetSession *session);   // 0x000FD710 (cdecl lobby callback)
bool LeftGameCallback(int value, CNetSession *session); // 0x000FD720

// CMusicPlayer::SetMode (audio/musicplayer.h) once more for Prepare alone. ONLY-MATCHING: it must read m_mode through a
// plain reference, not the header's volatile one.
static __forceinline void MusicSetModeFwd(CMusicPlayer &m, int mode)
{
    int &cur = *(int *)&m.m_mode;
    int old = cur;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    float fade;
    if (mode == MUSICMODE_RACE) {
        m.m_inRace = 1;
        fade = g_eventMusicFadeScale;
    } else {
        m.m_inRace = 0;
        if (mode == MUSICMODE_PRE_RACE || mode == MUSICMODE_CRASH)
            fade = g_eventMusicFadeScale;
        else
            fade = g_menuMusicFadeScale;
    }
    m.m_fade = fade;
    g_musicOn = (mode == MUSICMODE_RACE || mode == MUSICMODE_CRASH);
    if (old == mode)
        return;

    cur = mode;
    switch (old) {
    case MUSICMODE_PRE_RACE:
        if (mode == MUSICMODE_RACE && m.m_state != MUSICSTATE_OFF) {
            stopB = false;
            stopA = false;
        }
        // fall through
    case MUSICMODE_MENU:
    case MUSICMODE_MENU_2:
    case MUSICMODE_SILENT:
    case MUSICMODE_RACE:
        if (m.m_state != MUSICSTATE_START_SONG || mode == MUSICMODE_PRE_RACE) {
            if (stopA)
                m.StopAll();
            if (cur != MUSICMODE_SILENT && stopB) {
                if (m.NeedsNewSong() || !m.IsSongAllowed()) {
                    m.ChooseNextSong();
                    restarted = true;
                }
                if (m.m_noSongForMode)
                    m.m_state = MUSICSTATE_NO_SONG;
                else {
                    m.PrepareSong();
                    m.m_state = MUSICSTATE_WAIT_SONG;
                }
            }
        }
        break;
    }
    if (cur == MUSICMODE_PRE_RACE) {
        m.StopDjStream();
        if (!restarted && (!m.m_isBuiltIn || m.m_needsNewSong || !m.IsSongAllowed()))
            m.ChooseNextSong();
        m.m_state = MUSICSTATE_WAIT_SONG;
    }
}

// FUNCTION: 0x00014860 ?Prepare@CB3FrontEnd@@
// Loads the menus, called every frame until it returns true. The steps (m_loadState, FELOAD_) fall through one another; the first
// sets the memory plan and stops all sounds. When all are done it listens to the online lobby again if there is a connection,
// and sets the menu flow to its first state.
bool CB3FrontEnd::Prepare()
{
    CB3FrontEnd *d = this;
    if (g_frontEndShared.m_loadPictureWait)
        return false;
    int &state = d->m_loadState;
    switch (state) {
    case LOADSTEP_RELEASED:
    case LOADSTEP_BEGIN:
        if (!g_memoryManager.SetMode(MEMMODE_FRONT_END))
            return false;
        g_player1Active = false;
        g_player2Active = false;
        g_rumbleStop = 0x101;
        g_soundMgr.StopAll();
        memset(&d->setup, 0, sizeof(d->setup));
        state = FELOAD_MOVIE_MEMORY;
    case FELOAD_MOVIE_MEMORY:
        d->m_moviePackets = g_memoryManager.m_moviePackets.TryAcquire(g_memoryManager.mode);
        if (!d->m_moviePackets)
            return false;
        state = FELOAD_TEXTURES;
    case FELOAD_TEXTURES: {
        int buf = g_memoryManager.m_frontEndTextures.TryAcquire(g_memoryManager.mode);
        d->m_frontEndTextures = buf;
        if (!buf)
            return false;
        g_loadQueue.Load("Data/Frontend.txd", &d->m_texturesLoaded, (void *)buf, g_memoryManager.m_frontEndTextures.size);
        state = FELOAD_TEXTURES_WAIT;
    }
    case FELOAD_TEXTURES_WAIT:
        if (!d->m_texturesLoaded)
            return false;
        FixupTextureTable((CPackedTable *)d->m_frontEndTextures);
        LoadFeSlotTextures((SCarSlotTextures *)&g_carSlots);
        state = FELOAD_STAGE_HEADERS;
    case FELOAD_STAGE_HEADERS: {
        int buf = g_memoryManager.m_stageHeaders.TryAcquire(g_memoryManager.mode);
        d->m_stageHeaders = buf;
        if (!buf)
            return false;
        d->m_stageHeadersLoaded = false;
        g_loadQueue.Load("Data/stagehed.bin", &d->m_stageHeadersLoaded, (void *)buf, g_memoryManager.m_stageHeaders.size);
        state = FELOAD_HEADERS_WAIT;
    }
    case FELOAD_HEADERS_WAIT:
        if (!d->m_stageHeadersLoaded)
            return false;
        state = FELOAD_ENVIRONMENT;
    case FELOAD_ENVIRONMENT:
        if (!g_environment.LoadStep())
            return false;
        state = FELOAD_STATIC_TRACK;
    case FELOAD_STATIC_TRACK:
        if (!PrepareStaticTrack(&g_worldStaticTrack))
            return false;
        state = FELOAD_MUSIC;
    case FELOAD_MUSIC:
        MusicSetModeFwd(g_musicPlayer, MUSICMODE_MENU);
        state = FELOAD_MUSIC_WAIT;
    case FELOAD_MUSIC_WAIT:
        if (!g_musicPlayer.PrepareStep(MUSICMODE_MENU))
            return false;
        state = FELOAD_SOUNDS;
    case FELOAD_SOUNDS:
        if (!g_sfx.LoadBanks(false))
            return false;
        state = FELOAD_DONE;
    default:
        break;
    }
    // Everything is loaded: back to the lobby if there is a connection, and to the first menu.
    if (g_netSession.m_link.m_connected)
        g_netSession.m_lobby.Prepare(0x4D2, (void (*)(void *))PlayerListChangedCallback, &g_netSession,
                                         (void (*)(void *))LeftGameCallback, &g_netSession, g_language);
    if (g_netSession.m_managerStep == LOADSTEP_READY)
        g_netSession.ClearAllPlayers();
    ((CStateMachine *)&g_menuFlow)->SetState(*(CgsID *)d->m_firstMenuState, 0);
    CStageBase::Prepare();
    g_frameTimerMode = TIMERMODE_CATCH_UP;
    g_halfRateRequest = false;
    if (!g_rsQueuedTab[D3DRS_PRESENTATIONINTERVAL]) {       // a picture every refresh, a late one at once
        g_rsQueuedTab[D3DRS_PRESENTATIONINTERVAL] = 1;
        g_rsList[g_rsCount] = D3DRS_PRESENTATIONINTERVAL;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_PRESENTATIONINTERVAL] = D3DPRESENT_INTERVAL_ONE_OR_IMMEDIATE;
    state = LOADSTEP_READY;
    g_graphicsManager.SetView(0);
    return true;
}

// FUNCTION: 0x00014c80 ?Update@CB3FrontEnd@@
// While a movie is open (MOVIESTATE_DONE is the end of the opening steps, not of the movie): shows its next picture and starts
// its sound if that does not play yet. The last argument of PlayStream makes it repeat, as
// the sound of the main menu does. The mode and the owner must be read twice, for the test and for the call.
void CB3FrontEnd::Update()
{
    CB3FrontEnd *d = this;
    if (g_game.worldRunning && g_app.running) {
        if (d->m_movieState == MOVIESTATE_DONE) {
            d->m_movie.Update();
            if (d->m_stream && d->m_stream->m_state != STREAM_PLAYING)
                d->m_stream->Resume();
            if (d->m_voice && d->m_voice->state != STREAMVOICE_PLAYING) {
                if (g_feMovieIds[d->m_movieNumber] == FEMOVIEID_MENU)
                    PlayStream(d->m_voice, 0, true);
                else
                    PlayStream(d->m_voice, 0, false);
            }
        }
        if (mode)
            mode->Update();
        if (owner)
            owner->Update();
    }
}

// FUNCTION: 0x00014d20 ?Render@CB3FrontEnd@@
// Clears the screen and draws the 3D car on the four screens that show one. The menus' own pictures are drawn elsewhere.
void CB3FrontEnd::Render()
{
    D3DDevice_Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0);
    g_graphicsManager.m_feClearedFlag = true;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_carSelect || g_frontEndShared.m_screen == &g_screenMgr.m_myBurnoutRewardsCar ||
        g_frontEndShared.m_screen == &g_screenMgr.m_carAward ||
        (g_frontEndShared.m_screen == &g_screenMgr.m_awardPresentation && g_screenMgr.m_awardPresentation.m_flag))
        RenderFrontEndWorld(&g_world, g_widgetMgr.m_carView.m_visibleSlot);
}

// FUNCTION: 0x00014d80
// Leaving the menus: stops the movie and its sound, gives back the memory for movies, menu textures and stage headers, lets go
// of the lobby, resets lighting and bloom, stops the music, and clears the points of the series and the awards to show.
void CB3FrontEnd::Release()
{
    CB3FrontEnd *d = this;
    CloseMovie();
    StopMovieSound();
    g_memoryManager.m_moviePackets.busy = 2;
    d->m_moviePackets = 0;
    d->m_buffer.Release();
    if (g_netSession.m_link.m_connected)
        g_netSession.m_lobby.Release();
    g_memoryManager.m_frontEndTextures.busy = 2;
    d->m_frontEndTextures = 0;
    d->m_texturesLoaded = false;
    g_memoryManager.m_stageHeaders.busy = 2;
    d->m_stageHeaders = 0;
    d->m_stageHeadersLoaded = false;
    g_environment.ResetLighting();
    ReleaseStaticTrack(&g_worldStaticTrack);
    if (!g_rsQueuedTab[D3DRS_PRESENTATIONINTERVAL]) {       // RwXbSetRenderState's order (rw/rwcore.h)
        g_rsQueuedTab[D3DRS_PRESENTATIONINTERVAL] = 1;
        g_rsList[g_rsCount] = D3DRS_PRESENTATIONINTERVAL;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_PRESENTATIONINTERVAL] = D3DPRESENT_INTERVAL_ONE_OR_IMMEDIATE;
    reset = true;
    if (owner)
        owner->Release();
    if (mode)
        mode->Release();
    g_memoryManager.m_modeHold = 2;
    if (g_musicPlayer.m_djMenuMode) {
        g_musicPlayer.m_djDone = false;
        g_musicPlayer.m_djMenuMode = 0;
    }
    g_musicPlayer.SetMode(MUSICMODE_NONE);
    d->m_firstSeriesStage = 0;
    d->m_loadState = LOADSTEP_RELEASED;
    g_game.series.totalPoints = 0;
    g_game.series.totalTakedowns = 0;
    ResetAwardState(&g_frontEndRequest);
}

// FUNCTION: 0x00014fb0 ?OpenMovieSound@CB3FrontEnd@@
// Opens the sound of the current movie, called until it returns true. The main menu's is a file of its own played by a
// voice, the others are entries of ovid\movie.xwb, some films have none. Nothing is opened while the music player plays or the
// voice does. The volume is the louder of the player's settings for music and sound effects. It is lowered to 0.7 of that for all
// films of the bank but the title film, or, when the setting for the effects is the louder one or equal, the first ten (title and
// logos). No movie has flag 2, so the first half of the branch on it never runs.
// Each of the four calls must keep its own `if (!..) return false`.
bool CB3FrontEnd::OpenMovieSound()
{
    CONV_STACK_THIS();
    CB3FrontEnd *d = this;
    int mode = g_musicPlayer.m_mode;
    if ((mode != MUSICMODE_NONE && mode != MUSICMODE_SILENT) || (d->m_voice && d->m_voice->state == STREAMVOICE_PLAYING))
        return true;
    int id = g_feMovieIds[d->m_movieNumber];
    if (id != FEMOVIEID_SILENT) {
        if (id == FEMOVIEID_MENU) {
            if (!d->m_voice)
                d->m_voice = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        } else if (!d->m_stream) {
            d->m_stream = ((CAudioStreamPool *)&g_soundMgr.m_streams)->Allocate();
        }
        if (g_feMovieFlags[d->m_movieNumber] & 2) {
            id = g_feMovieIds[d->m_movieNumber];
            if (id == FEMOVIEID_MENU) {
                if (!((CFeStreamVoice *)d->m_voice)->Open(g_feVoiceFile, 0, 4, 0))
                    return false;
            } else {
                if (!d->m_stream->Play(g_feMovieBank, id, 0))
                    return false;
            }
        } else {
            id = g_feMovieIds[d->m_movieNumber];
            if (id == FEMOVIEID_MENU) {
                if (!((CFeStreamVoice *)d->m_voice)->Open(g_feVoiceFile, 0, 4, 0))
                    return false;
            } else {
                if (!d->m_stream->Play(g_feMovieBank, id, 0))
                    return false;
            }
        }
        // The louder of the two settings.
        float musicVolume = (float)g_optionMusicVolume * 0.01f;
        float effectsVolume = (float)g_effectsVolume * 0.01f;
        if (musicVolume > effectsVolume) {
            if (d->m_stream) {
                float vol = g_feMovieGain * musicVolume;
                if (d->m_movieNumber != 0)
                    vol *= 0.7f;
                d->m_stream->m_volume = vol;
            } else if (d->m_voice) {
                d->m_voice->m_levels[0] = g_feMovieGain * musicVolume;
            }
        } else {
            if (d->m_stream) {
                int movie = d->m_movieNumber;
                if (movie != 0 && movie != 1 && movie != 2 && movie != 3 && movie != 4 && movie != 5 && movie != 6 && movie != 7 &&
                    movie != 8 && movie != 9)
                    d->m_stream->m_volume = g_feMovieGain * effectsVolume * 0.7f;
                else
                    d->m_stream->m_volume = g_feMovieGain * effectsVolume;
            } else if (d->m_voice) {
                d->m_voice->m_levels[0] = g_feMovieGain * effectsVolume;
            }
        }
    } else {
        d->m_voice = 0;
    }
    return true;
}

// Points an empty buffer at `base`. Must be a function of its own.
static __forceinline void FeBufInit(CFeStreamBuffer *b, unsigned base, int size)
{
    b->m_base = base;
    b->m_end = b->m_base + size;
    b->m_cur = b->m_base;
    b->m_used = true;
}

// FUNCTION: 0x000151d0 ?OpenMovieFile@CB3FrontEnd@@
// Opens the file of the movie m_movieNumber, called until it returns true: takes the movie memory as an empty buffer, then tries
// to open the file. True at once if a movie is open already. The first ten names get a 30 (Titles30.xmv).
bool CB3FrontEnd::OpenMovieFile()
{
    CB3FrontEnd *d = this;
    switch (d->m_movieState) {
    case MOVIESTATE_CLOSED: {
        memset((void *)d->m_moviePackets, 0, g_memoryManager.m_moviePackets.size);
        FeBufInit(&d->m_buffer, d->m_moviePackets, g_memoryManager.m_moviePackets.size);
        d->m_movieState = FEMOVIE_OPEN_FILE;
    }
        // fall through
    case FEMOVIE_OPEN_FILE:
        break;
    default:
        return true;
    }
    int idx = d->m_movieNumber;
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
    if (!d->m_movie.Open(&d->m_buffer, g_feMovieFlags[d->m_movieNumber], g_feMovieName, 1.0f / 29.97f))
        return false;
    d->m_movieState = MOVIESTATE_DONE;
    return true;
}

// Stops a stream voice unless it is stopping already, gives it back to the voice pool and forgets it.
// __forceinline must stay.
static __forceinline void FeReleaseVoice(CStreamVoice *&slot)
{
    CStreamVoice *v = slot;
    if (v) {
        if (v->state != STREAMVOICE_STOPPING && v->state != STREAMVOICE_ENDED) {
            v->state = STREAMVOICE_STOPPING;
            RwStreamSetState(v->handle, RWSTREAM_STOP);
        }
        v->m_wasPlaying = 0;
        slot->Close();
        g_soundMgr.m_voicePool.Release(slot);
        slot = NULL;
    }
}

// FUNCTION: 0x000152e0
// Stops the movie's sound and gives its stream or voice back; after a stream the music player goes on with the menu music (mode 1).
void CB3FrontEnd::StopMovieSound()
{
    CONV_STACK_THIS();
    CB3FrontEnd *d = this;
    if (d->m_stream) {
        d->m_stream->Close();
        g_soundMgr.m_streams.Free(d->m_stream);
        d->m_stream = NULL;
        g_musicPlayer.SetMode(MUSICMODE_MENU);
    }
    FeReleaseVoice(d->m_voice);
}

// FUNCTION: 0x000154a0
// Ends the movie's picture and waits until the decoder has let go of it.
void CB3FrontEnd::CloseMovie()
{
    CB3FrontEnd *d = this;
    if (d->m_movieState != MOVIESTATE_CLOSED) {
        CXmvMovie *movie = &d->m_movie;
        XMVDecoder_TerminateImmediately(movie->m_decoder);
        movie->m_paused = true;
        while (!d->m_movie.m_finished)
            movie->Update();
        movie->Close();
        d->m_buffer.Release();
    }
    d->m_movieState = MOVIESTATE_CLOSED;
}

// FUNCTION: 0x00015500
// Marks the loader as destroyed; nobody is known to read that step.
void CB3FrontEnd::Destruct()
{
    m_loadState = LOADSTEP_DESTROYED;
}

// A size, 7 / 20 by 7 / 30, that game/gameobj.cpp has too; nothing reads it.
#include "core/vec2.h"
CVec2 g_unread3F8360(0.35f, 0.23333333f);                // 0x003F8360
