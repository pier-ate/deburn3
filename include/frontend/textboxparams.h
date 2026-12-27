// CFeTextBoxParams: how a text of several lines is set; CFeSpriteDef::SetupTextBox (0x1C2790) keeps a pointer to it.
#ifndef FRONTEND_TEXTBOXPARAMS_H
#define FRONTEND_TEXTBOXPARAMS_H

#include "core/vec2.h"

struct CFont;

struct CFeTextBoxParams
{
    CVec2  offset;                      // +0x00
    float  size;                        // +0x08 height of the text
    float  scale;                       // +0x0C 1.0
    CFont *font;                        // +0x10
    short  a;                           // +0x14 -1
    short  b;                           // +0x16 -1
};

#endif
