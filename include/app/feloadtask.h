// What the front-end stage (CB3FrontEnd, app/feloader.h) plays its movies with: the names and sounds of the movies.
#ifndef APP_FELOADTASK_H
#define APP_FELOADTASK_H

#include "core/inobject.h"
#include <xtl.h>
#include <xmv.h>
#include "cg1/xmvmovie.h"
#include "cg1/spheretree.h"
#include "cg1/packedtexture.h"
#include "app/feloader.h"
#include "cg1/audiostream.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"

// The two audio objects OpenMovieSound uses for a movie's sound, with the one function of each that their own headers do not
// have: the engine's stream voices, and one of them.
struct CFeVoicePool : public CVoicePool
{
    CStreamVoice *Acquire(bool all);   // 0x001CBF30 (this=ECX, ret 4)
};
// One of those voices: plays a sound file while it is read from the disc.
struct CFeStreamVoice : public CStreamVoice
{
    // 0x001CB6C0 (this=EAX, path=ECX, segment=EDI, the other two on the stack, ret 8)
    bool Open(const char *path, int startSample, int numBuffers, int segment);
};

// The loader's per-movie tables (OpenMovieSound and OpenMovieFile index them with CB3FrontEnd::m_movieNumber).
enum
{
    FEMOVIEID_MENU   = 0x22,            // the main menu's film: its sound is a file of its own, played by a voice
    FEMOVIEID_SILENT = 0x24             // no sound: the makers' logo and the films of the locations
};
extern const int g_feMovieIds[];        // 0x00383808 sound id of each movie: FEMOVIEID_ or an entry of g_feMovieBank
extern const int g_feMovieFlags[];      // 0x00383A10 CXmvMovie::m_flags: 1 = the picture repeats
extern const char *g_feVoiceFile;       // 0x003C837C "tracks\_femain.rws"
extern const char *g_feMovieBank;       // 0x003C8378 "ovid\movie.xwb"
extern const char *const g_feMovieNames[];  // 0x00383600 each movie's file name (the first ten with a %d for the frame rate)
extern const int g_feMovieSizes[];      // 0x00383C18 heights in pixels; OpenMovieFile reads them and does not use them
extern char g_feMovieName[];            // 0x00420C64 the formatted file name
extern const char *g_feMovieGroup;      // 0x003C8388 "Sound/Front End"
extern const char *g_feMovieCfg;        // 0x003C8384 "../export/ValueDB/Sound/Movie.cfg"
extern float g_feMovieGain;             // 0x003C8380 (1.0)
#define g_optionMusicVolume IN_OBJECT(g_game, 0x7035, signed char *)  // 0x004AE1D5 (percent)
#define g_effectsVolume IN_OBJECT(g_game, 0x7034, signed char *)  // 0x004AE1D4 (percent)

// Decompressed texture dictionary fix-up (0x14730, table in ESI): fixes up the table, then
// relocates each entry's texture.
void FixupTextureTable(CPackedTable *table);    // 0x00014730

class CB3World;
void __stdcall RenderFrontEndWorld(CB3World *mgr, int cursor);   // 0x001AE6F0 (both on the stack, ret 8)


#endif
