// The front-end loader task (vtable 0x3A9E7C, g_frontEnd at 0x4D4008; src/app/feloadtask.cpp,
// config/tu_split.csv tu 5, 0x146E0-0x15510). include/app/feloader.h declares CB3FrontEnd as an
// opaque block; SFeLoaderData is this TU's view of its fields (placeholder names).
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

// The packet-list object at CB3FrontEnd+0x264 (0x1C9600, this=ESI): releases what it holds.
struct CFeStreamBuffer
{
    void Release();                     // 0x001C9600 (this=ESI)
    char m_pad[0x14];
};

struct SFeLoaderData
{
    char            m_pad000[0x1D0];
    union {
        CXmvMovie   m_movie;            // +0x1D0 (0x1D0 + 0x64 = 0x234)
        struct {
            char    m_pad1D0[0x61];
            bool    m_movieDone;        // +0x231 the same byte as m_movie.m_finished, read through the loader
        };
    };
    char            m_pad234[0x23C - 0x234];
    int             m_state;            // +0x23C EMovieState-like (0x18: closed)
    int             m_240;              // +0x240 index into the lobby request table
    char            m_pad244[0x254 - 0x244];
    CAudioStream   *m_stream;           // +0x254 movie soundtrack stream (0x1CE140)
    CStreamVoice   *m_voice;            // +0x258 voice playing the soundtrack (0x1CBF30)
    char            m_pad25c[0x264 - 0x25C];
    CFeStreamBuffer m_buffer;           // +0x264
};

// Views of the audio engine objects LoadMovie drives (placeholder names; the owners' headers
// declare the other members).
struct CFeVoicePool : public CVoicePool
{
    CStreamVoice *Acquire(bool all);   // 0x001CBF30 (this=ECX, ret 4)
};
struct CFeStreamVoice : public CStreamVoice
{
    bool Open(const char *path, int a, int b, int c);   // 0x001CB6C0 (this=EAX, path=ECX, c=EDI, a and b on the stack, ret 8)
};

// The loader's per-movie tables (LoadMovie indexes them with SFeLoaderData::m_240).
extern const int g_feMovieIds[];        // 0x00383808 sound id of each movie (0x22: voice, 0x24: none)
extern const int g_feMovieFlags[];      // 0x00383A10 bit 1 tested by LoadMovie
extern const char *g_feVoiceFile;       // 0x003C837C "tracks\_femain.rws"
extern const char *g_feMovieBank;       // 0x003C8378 "ovid\movie.xwb"
extern const char *const g_feMovieNames[];  // 0x00383600 format of each movie's file name (one %d)
extern const int g_feMovieSizes[];      // 0x00383C18 (480 ...: per-movie height, read on both the PAL and NTSC paths)
extern char g_feMovieName[];            // 0x00420C64 the formatted file name
extern struct CLock g_lockFeA3FA624;  // 0x003FA624
#define g_feStreamBytes IN_OBJECT(g_lockFeA3FA624, 0x8, unsigned *)  // 0x003FA62C size of the loader's packet buffer
extern const char *g_feMovieGroup;      // 0x003C8388 "Sound/Front End"
extern const char *g_feMovieCfg;        // 0x003C8384 "../export/ValueDB/Sound/Movie.cfg"
extern float g_feMovieGain;             // 0x003C8380 (1.0)
#define g_audioVolumeA IN_OBJECT(g_game, 0x7035, signed char *)  // 0x004AE1D5 (percent)
#define g_audioVolumeB IN_OBJECT(g_game, 0x7034, signed char *)  // 0x004AE1D4 (percent)

// Decompressed texture dictionary fix-up (0x14730, table in ESI): fixes up the table, then
// relocates each entry's texture.
void FixupTextureTable(CPackedTable *table);    // 0x00014730

// Slot 3 of the loader (0x14D20; this unused): clears the screen and, on the lobby screens, hands
// the lobby cursor to the entity manager.
void FeLoaderSlot3();                   // 0x00014D20

class CB3World;
void __stdcall EntityMgrSetLobbyCursor(CB3World *mgr, int cursor);   // 0x001AE6F0 (both on the stack, ret 8)

extern bool g_feClearedFlag;            // 0x004D6B30 (placeholder; was shown as g_playerFlows+0x7010)

#endif
