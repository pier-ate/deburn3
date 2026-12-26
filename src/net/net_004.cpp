// A front-end panel sprite with two parameters (config/tu_split.csv tu 347, 0xFAD30-0xFB810).
// Front-end 2D code filed under net/ (see include/net/fesprites.h). The draw callback 0xFAE00 is in
// src/net/net_004_panelex.cpp: 22 harness drivers include this file next to their own DrawFePanelEx stand-in.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krPanelWideLine = 1.9f;                                     // the frame line of the wide style

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "net/fesprites.h"
#include "frontend/fefade.h"

// The file's own constants, in the game's order (row 342 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
#include "render/texrect.h"
const float krPanelThinLine = 2.0f;                                     // of the other: DrawFePanelEx has it as a number

const CVec4F kPanelColourA(1.0f, 1.0f, 1.0f, 0.498039216f);             // 0x004097C0 the four colours: no reader found
const CVec4F kPanelColourB(1.0f, 1.0f, 1.0f, 0.960784316f);             // 0x004097D0
const CVec4F kPanelColourC(1.0f, 1.0f, 1.0f, 0.568627477f);             // 0x004097E0
const CVec4F kPanelColourD(1.0f, 1.0f, 1.0f, 1.0f);                     // 0x004097F0
extern const CVec2 kPanelCorner[2] = { CVec2(32.0f, 32.0f), CVec2(16.0f, 16.0f) }; // 0x00409800 corner textures in pixels: large, small
extern const float krPanelRim = krUnitScale;                            // 0x00572814 1
extern const float krPanelLine = krPanelWideLine;                       // 0x00572808 1.9
extern const CTexRect kPanelRect(CVec2(31.0f, 31.0f), CVec2(32.0f, 32.0f), kPanelCorner[0]); // 0x005727F8 ? ? ? ? the last pixel of the corner texture: a plain area
extern const CTexRect kOpenUVs(CVec2(0.0f, 0.0f), kPanelCorner[0], kPanelCorner[0]); // 0x005727E0 ? ? ? ? the whole texture
extern const CTexRect kFrameClosedUVs(kPanelCorner[0], CVec2(0.0f, 0.0f), kPanelCorner[0]); // 0x00572838 ? ? ? ? turned by 180 degrees

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants342(float r) { return r * krPanelThinLine; }

// FUNCTION: 0x000fad30 ?SetupPanelEx@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanelEx(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                                  int b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    *(int *)&m_2C = b;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feFade.m_white;
    draw = DrawFePanelEx;
}
