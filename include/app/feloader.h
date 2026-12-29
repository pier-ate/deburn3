// CB3FrontEnd: the stage that runs the front end (the menus), at 0x004D4008 (vtable 0x3A9E7C, src/app/feloadtask.cpp). It
// loads Data/Frontend.txd and Data/stagehed.bin and plays the movies. CB3Game::current points at it while the menus run.
#ifndef APP_FELOADER_H
#define APP_FELOADER_H

#include "app/stagebase.h"
#include "cg1/xmvmovie.h"               // the movie, and the memory it is decoded into

class CAudioStream;                     // cg1/audiostream.h
struct CStreamVoice;                    // audio/trackaudio.h

// CB3FrontEnd::m_movieNumber: the place of the film's name in g_feMovieNames (app/feloadtask.cpp). 0 is the film of the title, and there
// are more numbers than these: the films of the locations, for example.
enum EFeMovie
{
    // the films before the title: D:\ovid\dutch%d.xmv, englis%d, french%d .. for the language, then cri_rw%d
    FEMOVIE_LOGOS_DUTCH             = 1,
    FEMOVIE_LOGOS_ENGLISH           = 2,
    FEMOVIE_LOGOS_FRENCH            = 3,
    FEMOVIE_LOGOS_GERMAN            = 4,
    FEMOVIE_LOGOS_ITALIAN           = 5,
    FEMOVIE_LOGOS_JAPANESE          = 6,
    FEMOVIE_LOGOS_SPANISH           = 7,
    FEMOVIE_LOGOS_SWEDISH           = 8,
    FEMOVIE_LOGO_MAKERS             = 9,
    // the training films, one for each language that has its own: D:\ovid\TrC_DUT.xmv .. and TrD_DUT.xmv ..
    FEMOVIE_CRASH_TRAINING_DUTCH    = 0x0A,
    FEMOVIE_CRASH_TRAINING_ENGLISH  = 0x0B,
    FEMOVIE_CRASH_TRAINING_FRENCH   = 0x0C,
    FEMOVIE_CRASH_TRAINING_GERMAN   = 0x0D,
    FEMOVIE_CRASH_TRAINING_ITALIAN  = 0x0E,
    FEMOVIE_CRASH_TRAINING_JAPANESE = 0x0F,
    FEMOVIE_CRASH_TRAINING_SPANISH  = 0x10,
    FEMOVIE_CRASH_TRAINING_SWEDISH  = 0x11,
    FEMOVIE_RACE_TRAINING_DUTCH     = 0x12,
    FEMOVIE_RACE_TRAINING_ENGLISH   = 0x13,
    FEMOVIE_RACE_TRAINING_FRENCH    = 0x14,
    FEMOVIE_RACE_TRAINING_GERMAN    = 0x15,
    FEMOVIE_RACE_TRAINING_ITALIAN   = 0x16,
    FEMOVIE_RACE_TRAINING_JAPANESE  = 0x17,
    FEMOVIE_RACE_TRAINING_SPANISH   = 0x18,
    FEMOVIE_RACE_TRAINING_SWEDISH   = 0x19,
    // a class of cars was won: D:\ovid\complock.xmv, muunlock, counlock, spunlock, suunlock
    FEMOVIE_COMPACT_UNLOCKED        = 0x1B,
    FEMOVIE_MUSCLE_UNLOCKED         = 0x1C,
    FEMOVIE_COUPE_UNLOCKED          = 0x1D,
    FEMOVIE_SPORTS_UNLOCKED         = 0x1E,
    FEMOVIE_SUPER_UNLOCKED          = 0x1F,

    FEMOVIE_MENU_BACKGROUND = 0x1A,     // D:\tracks\_FEMain.xmv
    FEMOVIE_STATIC          = 0x80      // D:\tracks\Static.xmv, in place of the film of a junction that is not open yet
};

// The steps of CB3FrontEnd::Prepare (m_loadState) between LOADSTEP_BEGIN and LOADSTEP_READY (core/loadsteps.h).
enum EFrontEndLoadStep
{
    FELOAD_MOVIE_MEMORY    = 2,
    FELOAD_TEXTURES        = 3,         // Data/Frontend.txd
    FELOAD_TEXTURES_WAIT   = 4,
    FELOAD_STAGE_HEADERS   = 5,         // Data/stagehed.bin
    FELOAD_HEADERS_WAIT    = 6,
    FELOAD_ENVIRONMENT     = 7,         // the light
    FELOAD_STATIC_TRACK    = 8,         // the fixed scenery behind the menus, and the settings of the bloom
    FELOAD_MUSIC           = 9,
    FELOAD_MUSIC_WAIT      = 0xA,
    FELOAD_SOUNDS          = 0xB,
    FELOAD_DONE            = 0xC
};

// CB3FrontEnd::m_movieState between MOVIESTATE_CLOSED and MOVIESTATE_DONE.
enum { FEMOVIE_OPEN_FILE = 2 };         // the memory is there; open the file

#pragma pack(push, 4)                   // as CStageBase
struct CB3FrontEnd : CStageBase         // slots 5 and 6: the base's
{
    virtual void Construct();           // slot 0, 0x14760
    virtual bool Prepare();             // slot 1, 0x14860: the front-end load steps
    virtual void Update();              // slot 2, 0x14C80: runs the open movie and its sound
    virtual void Render();              // slot 3, 0x14D20: clears the screen; the lobby's 3D pass on the car-pick screens
    virtual void Release();             // slot 4, 0x14D80: leaves the front end
    virtual void Destruct();            // slot 7, 0x15500: stores 0x19 at +0x238
    // Two of these names mislead: LoadMovie and StopMovie are about the movie's sound, StreamReady about its picture.
    bool LoadMovie();                   // 0x14FB0 (this on the stack): opens the sound of the movie
    bool StreamReady();                 // 0x151D0 (this ESI): gets the memory and opens the movie's file; true when it is open
    void CloseMovie();                  // 0x154A0
    void StopMovie();                   // 0x152E0 (this on the stack; inlines SetMode(1)): stops the sound, and the menus' music goes on

    char pad1C4[4];
    int  m_frontEndTextures;            // +0x1C8 the buffer with Data/Frontend.txd, a CPackedTable *
    int  m_stageHeaders;                // +0x1CC the buffer with Data/stagehed.bin
    CXmvMovie m_movie;                  // +0x1D0 (0x004D41D8) the movie that plays
    bool m_profileResetPending;         // +0x234 (0x004D423C) no profile has been loaded or made yet: the main menu goes back to the search for a saved game
    bool m_saveFromStart;               // +0x235 (0x004D423D) the player answered YES to the autosave's first question, whether to save
    char pad236[0x238 - 0x236];
    int  m_loadState;                   // +0x238 step of Prepare and Release: LOADSTEP_ and EFrontEndLoadStep
    int  m_movieState;                  // +0x23C (0x004D4244) step of StreamReady: MOVIESTATE_CLOSED, FEMOVIE_OPEN_FILE, MOVIESTATE_DONE the movie is open
    int  m_movieNumber;                 // +0x240 (0x004D4248) which movie, an index into g_feMovieIds (app/feloadtask.h)
    char pad244[4];
    int  m_firstMenuState[2];           // +0x248 CgsID of the state the menu flow begins with (g_initialMenuState, app/racetask.h)
    int  m_250;                         // +0x250 set to 1; no reader known
    CAudioStream *m_stream;             // +0x254 the stream that plays the movie's sound, or 0 (0x1CE140)
    CStreamVoice *m_voice;              // +0x258 the voice that plays it instead for the main menu's movie, or 0 (0x1CBF30)
    int  m_moviePackets;                // +0x25C the memory m_buffer hands out
    char pad260;
    bool m_texturesLoaded;              // +0x261
    bool m_stageHeadersLoaded;          // +0x262
    char m_firstSeriesStage;             // +0x263 (0x004D426B) the stage of the series given to SetupTourStage (g_firstSeriesStage), not a player; only 0 is ever stored
    CFeStreamBuffer m_buffer;           // +0x264 where the movie gets its memory
};
#pragma pack(pop)
typedef char CB3FrontEnd_check[(sizeof(CB3FrontEnd) == 0x280 && (unsigned)&((CB3FrontEnd *)0)->m_movieNumber == 0x240 &&
                                (unsigned)&((CB3FrontEnd *)0)->m_buffer == 0x264) ? 1 : -1];
#include "core/inobject.h"
#define g_frontEnd IN_OBJECT(g_game, 0x2ce68, CB3FrontEnd *)  // 0x004D4008

#endif
