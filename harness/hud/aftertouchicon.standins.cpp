// src/hud/aftertouchicon.cpp needs no stand-ins any more (h7d): Draw2DTexturedStrip 0x1C7710, Set2DMode and Flush2D are the
// real bodies (aftertouchicon.r2d6.cpp). Including hud_standins.h here costs 0x4FCA0 52 -> 184: its call-free naked
// D3DDevice_SetPalette lets LTCG see that the 2D draws keep registers which the real D3D call does not.
