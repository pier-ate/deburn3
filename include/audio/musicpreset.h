// The soundtrack table the music player and the custom-soundtrack screen work from
// (0x003EC870, 0x58 bytes, .data): a header with the entry count and a pointer to the 0x18-byte
// entries at 0x3EC450. The screen copies the whole struct onto its stack to read it (a `rep movsd`
// of 0x16 dwords at 0x84A00, 0x84B10, 0x84BA0, 0x84CF0 and 0x84DD0). Names are placeholders.
#ifndef AUDIO_MUSICPRESET_H
#define AUDIO_MUSICPRESET_H

struct CMusicEntry                      // 0x18 bytes
{
    int      m_00;
    int      m_04;
    int      titleId;                   // +0x08 text id of the song title
    int      artistId;                  // +0x0C
    int      albumId;                   // +0x10
    unsigned flags;                     // +0x14 low nibble: 1/2/4 = may play in the menus / a race / by default
};

struct CMusicPreset                     // 0x58 bytes
{
    int          m_00;
    unsigned     count;                 // +0x04 number of entries (0x2C = 44)
    char         m_08[0x4C - 0x08];
    CMusicEntry *entries;               // +0x4C
    int          m_50;
    int          m_54;
};
extern CMusicPreset g_musicPreset;      // 0x003EC870
typedef char CheckSize_CMusicPreset[sizeof(CMusicPreset) == 0x58 ? 1 : -1];

#endif
