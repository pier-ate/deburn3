// The fields of the front-end stage (CB3FrontEnd, include/app/feloader.h) and what it plays its movies with, for
// src/app/feloadtask.cpp.
#ifndef APP_FELOADTASK_H
#define APP_FELOADTASK_H

#include "core/inobject.h"
#include "cg1/xmvmovie.h"
#include "cg1/spheretree.h"
#include "cg1/packedtexture.h"
#include "app/feloader.h"
#include "cg1/audiostream.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"

// The packet buffer at CB3FrontEnd+0x264: a bump allocator over a memory block, with an optional block of its own.
// Must keep its constructor and destructor: 0x18CBC0 has one as a local, whose failure exits call Release twice (0x18CD57 by
// hand, 0x18CD5C the destructor); g_game's constructor 0x15790 stores the same three fields for the member
// (g_game + 0x2D0CC), and its exit function 0x2CC1F0 is the destructor of that member.
struct CFeStreamBuffer
{
    char     m_used;                    // +0x00 set by the first request
    char     m_pad01[3];
    void    *m_buf;                     // +0x04 a block of its own, freed by Release
    unsigned m_base;                    // +0x08
    unsigned m_end;                     // +0x0C
    unsigned m_cur;                     // +0x10
    unsigned m_align;                   // +0x14 alignment of the last request

    CFeStreamBuffer() { m_buf = 0; m_used = 0; m_align = 4; }
    ~CFeStreamBuffer() { Release(); }
    void Release();                     // 0x001C9600 (this=ESI)
};

// CB3FrontEnd's fields: the steps of Start and its buffers, the movie that plays, its soundtrack and the memory for both.
struct SFeLoaderData
{
    char            m_pad000[8];
    char            m_setup[0x1B8 - 8]; // +0x008 the set-up of a race in the other stages (track/series.h's SRaceSetupData)
    char            m_pad1B8[0x1C8 - 0x1B8];    // CStageBase's mode, owner and reset
    int             m_frontEndTextures; // +0x1C8 the buffer with Data/Frontend.txd, a CPackedTable *
    int             m_stageHeaders;     // +0x1CC the buffer with Data/stagehed.bin
    union {
        CXmvMovie   m_movie;            // +0x1D0 (0x1D0 + 0x64 = 0x234)
        struct {
            char    m_pad1D0[0x61];
            bool    m_movieDone;        // +0x231 the same byte as m_movie.m_finished, read through the loader
        };
    };
    bool            m_234;              // +0x234 the same as CB3FrontEnd::m_profileResetPending (app/feloader.h)
    char            m_pad235[3];
    int             m_step;             // +0x238 of Start; 0x17 running, 0x18 left, 0x19 after StartReplay
    int             m_state;            // +0x23C step of StreamReady: MOVIESTATE_CLOSED, 2 memory taken, MOVIESTATE_DONE the movie is open
    int             m_movieIndex;       // +0x240 the movie, an index into g_feMovieIds
    char            m_pad244[4];
    int             m_menuState[2];     // +0x248 CgsID of the state the menu flow begins with
    int             m_250;              // +0x250
    CAudioStream   *m_stream;           // +0x254 movie soundtrack stream (0x1CE140)
    CStreamVoice   *m_voice;            // +0x258 voice playing the soundtrack (0x1CBF30)
    int             m_moviePackets;     // +0x25C the buffer m_buffer hands out
    char            m_pad260;
    bool            m_texturesLoaded;   // +0x261
    bool            m_stageHeadersLoaded;   // +0x262
    bool            m_263;              // +0x263
    CFeStreamBuffer m_buffer;           // +0x264
};

// The two audio objects LoadMovie uses for a movie's sound, with the one function of each that their own headers do not
// have: the engine's stream voices, and one of them.
struct CFeVoicePool : public CVoicePool
{
    CStreamVoice *Acquire(bool all);   // 0x001CBF30 (this=ECX, ret 4)
};
struct CFeStreamVoice : public CStreamVoice
{
    bool Open(const char *path, int a, int b, int c);   // 0x001CB6C0 (this=EAX, path=ECX, c=EDI, a and b on the stack, ret 8)
};

// The loader's per-movie tables (LoadMovie indexes them with SFeLoaderData::m_movieIndex).
extern const int g_feMovieIds[];        // 0x00383808 sound id of each movie (0x22: voice, 0x24: none)
extern const int g_feMovieFlags[];      // 0x00383A10 CXmvMovie::m_flags: 1 = the picture repeats
extern const char *g_feVoiceFile;       // 0x003C837C "tracks\_femain.rws"
extern const char *g_feMovieBank;       // 0x003C8378 "ovid\movie.xwb"
extern const char *const g_feMovieNames[];  // 0x00383600 each movie's file name (the first ten with a %d for the frame rate)
extern const int g_feMovieSizes[];      // 0x00383C18 heights in pixels; StreamReady reads them and does not use them
extern char g_feMovieName[];            // 0x00420C64 the formatted file name
extern const char *g_feMovieGroup;      // 0x003C8388 "Sound/Front End"
extern const char *g_feMovieCfg;        // 0x003C8384 "../export/ValueDB/Sound/Movie.cfg"
extern float g_feMovieGain;             // 0x003C8380 (1.0)
#define g_optionMusicVolume IN_OBJECT(g_game, 0x7035, signed char *)  // 0x004AE1D5 (percent)
#define g_audioVolumeB IN_OBJECT(g_game, 0x7034, signed char *)  // 0x004AE1D4 (percent)

// Decompressed texture dictionary fix-up (0x14730, table in ESI): fixes up the table, then
// relocates each entry's texture.
void FixupTextureTable(CPackedTable *table);    // 0x00014730

class CB3World;
void __stdcall RenderFrontEndWorld(CB3World *mgr, int cursor);   // 0x001AE6F0 (both on the stack, ret 8)


#endif
