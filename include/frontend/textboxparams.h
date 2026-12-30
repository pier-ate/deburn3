// CFeTextBoxParams: how a text of several lines is set; CFeSpriteDef::SetupTextBox (0x1C2790) keeps a pointer to it.
#ifndef FRONTEND_TEXTBOXPARAMS_H
#define FRONTEND_TEXTBOXPARAMS_H

#include "core/vec2.h"

struct CFont;

struct CFeTextBoxParams
{
    CVec2  offset;                      // +0x00 of the shadow or the outline
    float  size;                        // +0x08 height of the text
    float  lineGap;                       // +0x0C room between two lines, added to `size`; not a scale
    CFont *font;                        // +0x10
    // Which lines are drawn: firstLine to firstLine + lastLine, all when both are -1. With only one of them -1 the draw
    // callbacks differ: the plain box draws all lines when lastLine is -1; the box with a shadow draws all when firstLine is
    // -1, and none when only lastLine is. The outlined box always draws all.
    short  firstLine;                   // +0x14
    short  lastLine;                    // +0x16 counted from firstLine
};

#endif
