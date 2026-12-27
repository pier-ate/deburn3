# Matching notes: include/audio/vehiclesoundpool.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The vehicle sound-set pool inside g_vehicleAudioMgr (manager+0xC68 = 0x40ED88): the wave-dictionary
bank and the five sound slots. The game addresses both from this base (esc85): the free-slot search of
0x1357E0 / 0x135F40 rebuilds the found entry as `lea eax,[i*0xD0+0x40ED88]; mov byte [eax+0x12D],1;
add eax,0xD0` (slot) and `lea eax,[i*0xC8+0x40ED88]; mov byte [eax+0x65],1; add eax,8` (bank), i.e.
&pool->m_slots[i] with the pool, not the array, as the folded constant. Indexing
g_vehicleAudioMgr.m_slots directly folds the array start (0x40EE58) instead.
Overlay only (private header, RULES p534b): CVehicleAudioMgr keeps m_bank / m_slots as members.
