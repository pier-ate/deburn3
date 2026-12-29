// The game options the player can change (g_game+0x7000 = 0x004AE1A0, 0x40 bytes), and the functions that reset and apply them
// (src/input/options.cpp). CB3Game's `padRumble` at +0x702C (game/b3game.h) is this object's `rumble[4]`. The menus reach the same
// object as g_options, with a shorter description: SGameOptions (game/savegame.h). It is saved with the profile.
#ifndef INPUT_OPTIONS_H
#define INPUT_OPTIONS_H

struct CGameOptions
{
    unsigned char  songFlags[0x2C];     // 0x00 of each song of EA Trax: where it may play (SONGFOR_, audio/musicplayerdata.h). At first 0x0F: everywhere, and not yet played
    bool           rumble[4];           // 0x2C per pad (front end's padRumble; copied to
                                        //      g_game.input.rumbleOn by ApplySound)
    signed char    screenX;             // 0x30 screen position adjust (* 0.0075)
    signed char    screenY;             // 0x31 (* -0.0075)
    char           m_pad32;
    char           m_33;                // 0x33 no reader found
    signed char    sfxVolume;         // 0x34 0..100 (default 90)
    signed char    musicVolume;           // 0x35 0..100 (default 90)
    char           unusedVolume;        // 0x36 probably a third volume (default 90), no reader found
    char           songNumber;                // 0x37 the number of the song that plays (CMusicPlayer::ChooseNextSong); no reader found
    char           m_38;                // 0x38 no reader found
    bool           djOn;                // 0x39 the DJ talks; off sets g_djOff: the songs follow each other without a break
    bool           playAtRandom;        // 0x3A the songs at random, else in order
    bool           takedownCamera;      // 0x3B show the car that the player has taken down
    char           autoImpactTime;      // 0x3C Impact Time (the slow motion of a crash) comes on by itself, without the button
    bool           chaseView1;          // 0x3D the camera of player 1: behind the car, else on the bumper
    bool           chaseView2;          // 0x3E the same for player 2
    char           autosave;            // 0x3F on or off

    void Reset();                       // 0x00020760 (this=ESI)
    void Apply();                       // 0x00020800 (this=EAX, copied to EDI)
    void ApplySound();                  // 0x00020860 (this=EDI)
};

// Globals the options set.
extern bool  g_pal50Hz;                 // 0x0045B9C0 PAL-I console without the 60 Hz flag
extern char  g_progressiveScan;                  // 0x0045B9B8
extern int   g_language;                // 0x0045B9BC (many headers declare it again)
    // The console's language (cg1/timer/datetime.cpp): 0 English, 1 American English, 2 Japanese, 3 German, 4 French,
    // 5 Spanish, 6 Italian, 7 Korean, 8 traditional Chinese, 9 Portuguese; the locale tables go on with 10 Dutch, 11 Swedish.
#include "core/inobject.h"
#define g_viewModePlayer1 IN_OBJECT(g_game, 0x295bc, int *)  // 0x004D075C player 1's camera: 2 CAMVIEW_BEHIND or 5 CAMVIEW_BUMPER (race/playerflow.h)
#define g_viewModePlayer2 IN_OBJECT(g_game, 0x2a20c, int *)  // 0x004D13AC player 2's

// The same for the sound: fields of the sound manager (audio/soundmgr.h).
#define g_musicPlayerVolume IN_OBJECT(g_soundMgr, 0x62d8, float *)  // 0x004115E8
#define g_musicStreamVolume IN_OBJECT(g_soundMgr, 0x62e4, float *)  // 0x004115F4
#define g_djLineVolume IN_OBJECT(g_soundMgr, 0x68f8, float *)  // 0x00411C08 = g_djVolumeScale * volume
#define g_identVolume IN_OBJECT(g_soundMgr, 0x6900, float *)  // 0x00411C10 = g_identVolumeScale * volume
extern float g_djVolumeScale;               // 0x003EC928 (1.0)
extern float g_identVolumeScale;               // 0x003EC92C (0.85)
#define g_djOff IN_OBJECT(g_soundMgr, 0x6904, bool *)  // 0x00411C14 CMusicPlayer::m_djOff
#define g_musicUsesStreamObj IN_OBJECT(g_soundMgr, 0x6810, bool *)  // 0x00411B20 CMusicPlayer::m_useStream
#define g_musicSongFlags IN_OBJECT(g_soundMgr, 0x683c, unsigned char *)  // 0x00411B4C CMusicPlayer::m_songFlags, 2 = SONGF_GO_ON
#define g_musicStreamFlags IN_OBJECT(g_soundMgr, 0x63a4, unsigned int *)  // 0x004116B4 CMusicStream::m_flags, 8 = MUSICF_GO_ON, 0x10 = MUSICF_HELD

// ApplySound sets the volume through audio/soundmgr.h's CSoundMgr::SetSfxVolume (0x00135740:
// this=ESI, the volume on the stack, ret 4).
#include "audio/soundmgr.h"

int  GetGameLanguage();                 // 0x001B5C60
void UpdateNumberSeparators();          // 0x000173D0

#endif
