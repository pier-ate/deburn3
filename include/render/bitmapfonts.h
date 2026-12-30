// The three bitmap fonts that are linked into the program (defined in render/carmeshdraw.cpp, one behind the other at 0x3E7B98).
// CGraphicsManager::Construct 0x3C8A0 copies the pictures of each into the graphics memory, InitViewsAndFonts 0x2EF90 hands the
// fonts to the manager and looks their textures up in the font's own dictionary.
// Must stay three objects, not a table, for the loads at 0x2F008-0x2F0AB; and no function may take the address of one of them, not
// even for a reference parameter of an inline function.
#ifndef RENDER_BITMAPFONTS_H
#define RENDER_BITMAPFONTS_H

struct CFont;
struct CTexDict;

// One built-in font with its pictures.
struct SBitmapFont
{
    CFont    *font;         // +0x0
    CTexDict *dict;         // +0x4 the font's pictures: a packed image (CPackedTable) of `size` bytes
    unsigned  size;         // +0x8
};

extern SBitmapFont g_fontGlobal;                // 0x003E7B98
extern SBitmapFont g_fontSmall;                 // 0x003E7BA4
extern SBitmapFont g_fontHead;                  // 0x003E7BB0

#endif
