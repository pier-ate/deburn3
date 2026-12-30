// A text drawn with effects (src/hud/stylisedtext2d.cpp): what CHudSprite::SetPromptText puts into its sprite, and the functions
// that measure and draw it. Some front-end widgets have their own inlined copy of SetPromptText and need these too.
#ifndef HUD_PROMPTTEXT_H
#define HUD_PROMPTTEXT_H

#include <stddef.h>                     // wchar_t
#include "core/vec2.h"

struct CFont;
struct CHudSprite;

// The text of such a sprite. It lies in the sprite itself, from CHudSprite +0x20 on, where other sprites keep u, v and
// textScale. The names are ours.
struct CPromptTextView
{
    CFont         *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 the text's height over its width
    float          progress;            // +0x0C type 1: the angle, radians; types 2 and 3: how much of it is there, 1 = plain text
    unsigned char  colourStyle;         // +0x10 PROMPTSTYLE_ (hud/hudwidget.h)
    char           type;                // +0x11 PROMPTTYPE_, selects the draw callback
    unsigned char  whiteness;           // +0x12 0 = the style's colours, 255 = white
    unsigned char  ignoreSizeCodes;     // +0x13 1 = a backslash is an ordinary letter
    float          letterWidth;          // +0x14 how much the letters are widened: krPromptSizeTable[index], less if the text had to fit a width
};

extern const float krPromptSizeTable[3];                            // 0x0054FE20 1 1.25 1.5

// 0x5DFD0: lays the text out in g_2dCorners and returns the number of corners (0 for none). The text's width is read from the
// last of them.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);

// The draw callback of types 0 and 1.
void PromptDrawPlain(CHudSprite *spr, void *ctx);                       // 0x5AC20

#endif
