// Front-end screen C_vt_003ABED4 (g_screenMgr+0x18F0), the custom-soundtrack selection screen
// (config/tu_split.csv tu 227, 0x83500-0x84E1F, .CRT$XCU segment 212..218: headers H1 H2 H3 H5 H4
// H6). The row's boundaries are wrong in places: 0x84320 and 0x84330 are the middle of Slot0
// (0x84260..0x8456F, 784 bytes), whose tail has the sound cues. Slot0's vtable entry is 0x84260,
// Slot1's 0x848A0. Not yet decompiled: Activate (0x83500), the layout (0x837F0, 2663 bytes),
// Slot0 and 0x84570.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "audio/musicplayer.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"

// FUNCTION: 0x000848a0  (NONMATCHING: the inlined SetMode keeps a zero in EDI so m_9B8 = 0 is a register store and the cleanup code differs; same SetMode allocation failure as flow_013 / C_vt_003ABEFC; tried: store after SetMode, pointer to g_musicPlayer; p64: the header SetMode has five identical StopTrack copies whose `m_state = 0` stores count toward the zero register (5 + m_9B8 + the final one); open-coding with shared labels gives the game's immediates but a range check (test/jle/cmp 5/jg) instead of the table, two copies (cases 1,2,3,5 / 4) keep the table but still get EDI; the original must have five bodies with fewer zero uses)
// Leaving the screen: stop the soundtrack preview and restore the normal music mode.
void C_vt_003ABED4::Slot1()
{
    m_9B8 = 0;
    g_musicPlayer.SetMode(1);
}

enum { SONG_FLAG_MASK = 0xF, CHOICE_ALL = 0, CHOICE_MENUS = 1, CHOICE_RACE = 2, CHOICE_NONE = 3 };

// FUNCTION: 0x000849d0 SongFlagsToChoice
// Which of the four settings a song's flags (bits 1, 2, 4) correspond to.
int SongFlagsToChoice(unsigned flags)
{
    switch (flags & 7) {
    case 1:
        return CHOICE_MENUS;
    case 4:
        return CHOICE_RACE;
    case 7:
        return CHOICE_ALL;
    }
    return CHOICE_NONE;
}

// FUNCTION: 0x00084a00 SetSongChoice
// Applies a setting to a song: the flags go to the song's entry and to the selection. A song
// whose bit 3 is set can't be turned off.
bool C_vt_003ABED4::SetSongChoice(int song, int choice)
{
    unsigned char flags = (unsigned char)m_95C;
    CMusicPreset preset = g_musicPreset;
    flags &= 0xF8;
    switch (choice) {
    case 0:
        flags |= 7;
        break;
    case 1:
        flags |= 1;
        break;
    case 2:
        flags |= 4;
        break;
    case 3:
        if (flags & 8)
            return false;
        break;
    }
    unsigned *entryFlags = &preset.entries[song].flags;
    *entryFlags = (*entryFlags & ~SONG_FLAG_MASK) | flags;
    m_95C = flags;
    return true;
}

// FUNCTION: 0x00084dd0 ApplySongOptions  (NONMATCHING: the game keeps the count in ESI and loads the saved byte before the entry; tried: count local, byte local first)
// Copies the saved per-song flags (the first bytes of the options block) into the table.
void ApplySongOptions()
{
    CMusicPreset preset = g_musicPreset;
    const unsigned char *saved = (const unsigned char *)&g_options;
    for (unsigned i = 0; i < preset.count; i++)
        preset.entries[i].flags = (preset.entries[i].flags & ~SONG_FLAG_MASK) | saved[i];
}
