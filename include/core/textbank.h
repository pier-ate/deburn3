// The language text bank loaded from Data/Global??.bin (by CB3Game::LoadStep 0x15F10 at the start, and by the language
// screen, frontend/screens/languageselect.cpp): one UTF-16 string per text id. g_textBank (0x4D532C, CB3Game+0x2E18C) is shared by the front end and the HUD.
#ifndef CORE_TEXTBANK_H
#define CORE_TEXTBANK_H

#include "core/textids.h"

// All texts of the game in one language: at the start always American English (GlobalUs.bin, CB3Game::SetUsLanguage), another one if
// the language screen has loaded it. A text id (TEXT_ in core/textids.h) is an index into `strings`.
struct CTextBank
{
    char                    pad[8];
    int                     count;      // +0x08 of the strings
    const unsigned short  **strings;    // +0x0C (UTF-16)
};
#include "core/inobject.h"
#ifndef OWN_g_textBank
#define g_textBank IN_OBJECT(g_game, 0x2e18c, CTextBank **)  // 0x004D532C
#else
extern CTextBank *g_textBank;  // 0x004D532C
#endif

// Relocate a text bank loaded as one block (+0x08 string count, +0x0C offsets made into pointers)
// and store it in *out. 0x00020930 (data=EAX, out=ECX; src/app/splitscreenstage.cpp), called by the
// game object for g_textBank and the bank after it (0x1609C, 0x160AD).
bool LoadTextBank(CTextBank *data, CTextBank **out);

#endif
