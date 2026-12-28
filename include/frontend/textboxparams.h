// CFeTextBoxParams: how a text of several lines is set; CFeSpriteDef::SetupTextBox (0x1C2790) keeps a pointer to it.
#ifndef FRONTEND_TEXTBOXPARAMS_H
#define FRONTEND_TEXTBOXPARAMS_H

#include "core/vec2.h"

struct CFont;

struct CFeTextBoxParams
{
    CVec2  offset;                      // +0x00 of the shadow
    float  size;                        // +0x08 height of the text
    float  lineGap;                       // +0x0C room between two lines, added to `size`; not a scale
    CFont *font;                        // +0x10
    short  firstLine;                   // +0x14 the first line drawn
    short  lastLine;                    // +0x16 the last one, counted from firstLine (-1 = no limit)
};

#endif
