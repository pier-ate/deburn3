// The soundtrack table the music player and the custom-soundtrack screen work from
// (0x003EC870, 0x58 bytes, .data): a header with the entry count and a pointer to the 0x18-byte
// entries at 0x3EC450. The screen copies the whole struct onto its stack to read it
// (0x84A00, 0x84B10, 0x84BA0, 0x84CF0 and 0x84DD0).
#ifndef AUDIO_MUSICPRESET_H
#define AUDIO_MUSICPRESET_H

// One song of a soundtrack: what the EA Trax panel shows of it, and where the player allows it (EA Trax screen).
struct CMusicEntry                      // a song, 0x18 bytes
{
    int      songId;
    int      length;
    int      titleId;                   // +0x08 text id of the song title
    int      albumNameId;                  // +0x0C
    int      artistNameId;                   // +0x10
    unsigned flags;                     // +0x14 may play in 1 a race, 2 a crash event, 4 the menus; 8 is cleared once it has played
};

// A soundtrack to choose: the 44 songs that come with the game, or one that the player copied to the console's hard disk.
struct CMusicPreset                     // the soundtrack, 0x58 bytes
{
    int          id;
    unsigned     count;                 // +0x04 number of entries (0x2C = 44)
    char         m_length[4];            // +0x08 the length of all songs together (CSoundtrackInfo::m_length, audio/musicstream.h)
    wchar_t      name[0x20];            // +0x0C
    CMusicEntry *entries;               // +0x4C
    int          index;                 // +0x50 0 = EA Trax, else 1 + the number of the soundtrack on the console
    int          isBuiltIn;             // +0x54 1 for EA Trax; only its first byte is used
};
extern CMusicPreset g_musicPreset;      // 0x003EC870
typedef char CheckSize_CMusicPreset[sizeof(CMusicPreset) == 0x58 ? 1 : -1];

#endif
