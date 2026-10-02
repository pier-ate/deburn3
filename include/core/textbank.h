// The language text bank loaded from Data/Global??.bin (0x3AC034 loader): one UTF-16 string per
// text id. g_textBank (0x4D532C, CRaceObj+0x2E18C) is shared by the front end and the HUD (was
// frontend/fecommon.h's CTextBank and hud/hudwidget.h's CTextDB/g_textDB).
#ifndef CORE_TEXTBANK_H
#define CORE_TEXTBANK_H

struct CTextBank
{
    char                    pad[0xc];
    const unsigned short  **strings;    // +0x0C (UTF-16)
};
extern CTextBank *g_textBank;           // 0x004D532C

// Relocate a text bank loaded as one block (+0x08 string count, +0x0C offsets made into pointers)
// and store it in *out. 0x00020930 (data=EAX, out=ECX; src/app/C_vt_003A939C.cpp), called by the
// game object for g_textBank and the bank after it (0x1609C, 0x160AD).
bool LoadTextBank(CTextBank *data, CTextBank **out);

#endif
