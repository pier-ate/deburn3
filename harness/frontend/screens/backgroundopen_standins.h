// What include/frontend/screens/backgroundopen.h (CB3BackgroundComponent::Open 0xB9620, expanded) refers to (h17d).
// A call with a constant mode leaves one case of it, so most of these only have to link. Include it in the driver after
// its own stand-ins and define BGO_NO_<X> for what the driver already has.
#ifndef HARNESS_BACKGROUNDOPEN_STANDINS_H
#define HARNESS_BACKGROUNDOPEN_STANDINS_H
#include "frontend/screens/backgroundopen.h"

#ifndef BGO_NO_SCREENW
float g_fe_56FD58;
#endif
float     g_fe_56FDE8;
#ifndef BGO_NO_4D4248
int       g_fe_4D4248;
#endif
#ifndef BGO_NO_4D4244
int       g_fe_4D4244;
#endif
#ifndef BGO_NO_LISTCOLOUR
CVec4     g_feListColour;
#endif
#ifndef BGO_NO_UNITUV
CVec2     g_feUnitUV5576B0[2];
#endif
#ifndef BGO_NO_464718
CTexture *g_feTexture464718;
#endif
#ifndef BGO_NO_ARROW
CTexture *g_feArrowTexture[32];
#endif
#ifndef BGO_NO_CAMERA
CFeCamera g_feCamera;
#endif
#ifndef BGO_NO_CAMERATARGET
char      g_feCameraTarget[0x40];
#endif

// The callees of the cases that fold away: they only have to link.
void (*volatile g_bgoOpaque)();
#ifndef BGO_NO_FRONTEND
CB3FrontEnd g_frontEnd;
void CB3FrontEnd::Func_154A0() { g_bgoOpaque(); }
#endif
#ifndef BGO_NO_WIDGET
void CB3BackgroundComponent::FadeTo(float) { g_bgoOpaque(); }
void CB3BackgroundComponent::Update() { g_bgoOpaque(); }
void CB3BackgroundComponent::Start(int) { g_bgoOpaque(); }
void CB3BackgroundComponent::Func_BA1C0(float) { g_bgoOpaque(); }
#endif
#ifndef BGO_NO_CAMERASETUP
void __stdcall FeCameraSetup(CFeSpriteDef *, const CVec2 *, const CVec4 *, const CVec2 *, const CVec2 *, const CFeCamera *)
{
    g_bgoOpaque();
}
#endif
#ifndef BGO_NO_SETIMAGE
void CFeSprite::SetImage(const CVec2 *, const CVec2 *, const CVec2 *, const CVec4 *, CTexture *, const CVec2 *,
                         const CVec2 *, int)
{
    g_bgoOpaque();
}
#endif
#ifndef BGO_NO_ALLOC
void *(*volatile g_bgoAlloc)();
CFeSpriteDef *CFeTexDict::Alloc(int, int) { return (CFeSpriteDef *)g_bgoAlloc(); }
#endif
#ifndef BGO_NO_SETUPRECT
void CFeSpriteDef::SetupRect(const CVec2 *, const CVec2 *, const CVec2 *, const CVec4 *) { g_bgoOpaque(); }
#endif
#endif
