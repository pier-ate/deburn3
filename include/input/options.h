// The player-adjustable game options at g_race+0x7000 (0x004AE1A0, 0x40 bytes), and the
// functions that reset and apply them (input_001, 0x20760-0x2092F). Field names are placeholders
// unless evidence is noted.
//
// MERGE ITEM (include/game/raceobj.h, not owned): CRaceObj's `padSwitch[0x40]` at +0x702C is this
// object's `rumble[4]` (+0x2C); the object itself starts at +0x7000. 0x20800 is called with
// `lea ebx,[ebp+0x7000]` (0x16552) and with the constant 0x4AE1A0 (0x69567).
#ifndef INPUT_OPTIONS_H
#define INPUT_OPTIONS_H

struct CGameOptions
{
    unsigned char  m_00[0x2C];          // 0x00 reset to 0x0F (eleven dwords, rep stosd)
    bool           rumble[4];           // 0x2C per pad (front end's padSwitch; copied to
                                        //      g_race.input.rumbleOn by ApplySound)
    signed char    screenX;             // 0x30 screen position adjust (* 0.0075)
    signed char    screenY;             // 0x31 (* -0.0075)
    char           m_32;
    char           m_33;
    signed char    musicVolume;         // 0x34 0..100 (default 90)
    signed char    sfxVolume;           // 0x35 0..100 (default 90)
    char           m_36;                // 0x36 (default 90)
    char           m_37;
    char           m_38;
    bool           stereo;              // 0x39 0 = mono (sets the mono flag 0x411C14)
    bool           m_3a;
    bool           m_3b;
    char           m_3c;
    bool           m_3d;                // 0x3D picks 2 or 5 for 0x4D075C
    bool           m_3e;                // 0x3E picks 2 or 5 for 0x4D13AC
    char           m_3f;

    void Reset();                       // 0x00020760 (this=ESI)
    void Apply();                       // 0x00020800 (this=EAX, copied to EDI)
    void ApplySound();                  // 0x00020860 (this=EDI)
};

// Globals the options feed (owners not decompiled yet; placeholder names).
extern bool  g_pal50Hz;                 // 0x0045B9C0 PAL-I console without the 60 Hz flag
extern char  g_45B9B8;                  // 0x0045B9B8
extern int   g_language;                // 0x0045B9BC (also declared in hud/hudwidget.h)
extern int   g_4D075C;                  // 0x004D075C 2 or 5
extern int   g_4D13AC;                  // 0x004D13AC 2 or 5
extern float g_screenOffsetX;           // 0x004D6198 screen position adjust
extern float g_screenOffsetY;           // 0x004D619C

// Audio-side globals (inside the 0x411560 sound-effect block; MERGE ITEM: audio/sfxplayer.h).
extern float g_sfxVolume;               // 0x004115E8
extern float g_sfxVolume2;              // 0x004115F4
extern float g_sfxLevelA;               // 0x00411C08 = g_sfxScaleA * volume
extern float g_sfxLevelB;               // 0x00411C10 = g_sfxScaleB * volume
extern float g_sfxScaleA;               // 0x003EC928 (1.0)
extern float g_sfxScaleB;               // 0x003EC92C (0.85)
extern bool  g_soundMono;               // 0x00411C14
extern bool  g_sfxAltMixer;             // 0x00411B20
extern unsigned char g_sfxMixFlagsB;    // 0x00411B4C bit 1 = mono
extern unsigned int  g_sfxMixFlagsA;    // 0x004116B4 bit 3 = mono

// CSoundMgr::SetMusicVolume (0x00135740: this=ESI, the volume on the stack, ret 4). MERGE ITEM:
// a member of audio/soundmgr.h's CSoundMgr; declared here as a __stdcall free function with the
// same call-site shape until that header gains it.
class CSoundMgr;
extern CSoundMgr g_soundMgr;            // 0x0040B310
void __stdcall SoundMgrSetMusicVolume(CSoundMgr *mgr, float volume);

int  GetGameLanguage();                 // 0x001B5C60
void UpdateNumberSeparators();          // 0x000173D0

#endif
