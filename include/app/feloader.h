// CB3FrontEnd: the stage that runs the front end (the menus), at 0x004D4008 (vtable 0x3A9E7C, src/app/feloadtask.cpp). It
// loads Data/Frontend.txd and Data/stagehed.bin and plays the movies. CB3Game::current points at it while the menus run.
#ifndef APP_FELOADER_H
#define APP_FELOADER_H

#include "app/stagebase.h"
#include "cg1/xmvmovie.h"               // the movie, and the memory it is decoded into

class CAudioStream;                     // cg1/audiostream.h
struct CStreamVoice;                    // audio/trackaudio.h

#pragma pack(push, 4)                   // as CStageBase
struct CB3FrontEnd : CStageBase         // slots 5 and 6: the base's
{
    virtual void Construct();           // slot 0, 0x14760
    virtual bool Prepare();             // slot 1, 0x14860: the front-end load steps
    virtual void Update();              // slot 2, 0x14C80: runs the open movie and its sound
    virtual void Render();              // slot 3, 0x14D20: clears the screen; the lobby's 3D pass on the car-pick screens
    virtual void Release();             // slot 4, 0x14D80: leaves the front end
    virtual void Destruct();            // slot 7, 0x15500: stores 0x19 at +0x238
    bool LoadMovie();                   // 0x14FB0 (this on the stack)
    bool StreamReady();                 // 0x151D0 (this ESI)
    void CloseMovie();                  // 0x154A0
    void StopMovie();                   // 0x152E0 (this on the stack; inlines SetMode(1))

    char pad1C4[4];
    int  m_frontEndTextures;            // +0x1C8 the buffer with Data/Frontend.txd, a CPackedTable *
    int  m_stageHeaders;                // +0x1CC the buffer with Data/stagehed.bin
    CXmvMovie m_movie;                  // +0x1D0 (0x004D41D8) the movie that plays
    bool m_profileResetPending;         // +0x234 (0x004D423C) no profile has been loaded or made yet: the main menu goes back to the search for a saved game
    bool m_saveFromStart;               // +0x235 (0x004D423D) the autosave was left from its first step
    char pad236[0x238 - 0x236];
    int  m_loadState;                   // +0x238 step of Prepare and Release: 0x17 running, 0x18 left, 0x19 after Destruct
    int  m_movieState;                  // +0x23C (0x004D4244) step of StreamReady: MOVIESTATE_CLOSED, 2 memory taken, MOVIESTATE_DONE the movie is open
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
    char m_raceSetupPlayer;             // +0x263 (0x004D426B) the player given to SetupSingleRace (g_raceSetupPlayer); only 0 is ever stored
    CFeStreamBuffer m_buffer;           // +0x264 where the movie gets its memory
};
#pragma pack(pop)
typedef char CB3FrontEnd_check[(sizeof(CB3FrontEnd) == 0x280 && (unsigned)&((CB3FrontEnd *)0)->m_movieNumber == 0x240 &&
                                (unsigned)&((CB3FrontEnd *)0)->m_buffer == 0x264) ? 1 : -1];
#include "core/inobject.h"
#define g_frontEnd IN_OBJECT(g_game, 0x2ce68, CB3FrontEnd *)  // 0x004D4008

#endif
