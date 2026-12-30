// What include/frontend/screens/backgroundopen.h (CB3BackgroundComponent::Open 0xB9620, expanded) refers to (h17d).
// A call with a constant mode leaves one case of it, so most of these only have to link. Include it in the driver after
// its own stand-ins and define BGO_NO_<X> for what the driver already has.
#ifndef HARNESS_BACKGROUNDOPEN_STANDINS_H
#define HARNESS_BACKGROUNDOPEN_STANDINS_H
#include "frontend/screens/backgroundopen.h"

#ifndef BGO_NO_SCREENW
float g_feBackgroundWidth;
#endif
static volatile float s_krBackgroundMenuExtentY[1]; extern const float krBackgroundMenuExtentY = s_krBackgroundMenuExtentY[0];
#ifndef BGO_NO_4D4248
#endif
#ifndef BGO_NO_4D4244
#endif
#ifndef BGO_NO_LISTCOLOUR
#endif
#ifndef BGO_NO_UNITUV
CFeUVRect g_iconRects[1];               // 0x005576B0 (q3x)
#endif
#ifndef BGO_NO_464718
#endif
#ifndef BGO_NO_ARROW
#ifdef OWN_g_feSharedIconTextures
CGtTexture *g_feSharedIconTextures[32];
#endif
#endif
#ifndef BGO_NO_CAMERA
#endif
#ifndef BGO_NO_CAMERATARGET
#endif

// The callees of the cases that fold away: they only have to link.
void (*volatile g_bgoOpaque)();
#ifndef BGO_NO_FRONTEND
void CB3FrontEnd::CloseMovie() { g_bgoOpaque(); }
#endif
#ifndef BGO_NO_WIDGET
void CB3BackgroundComponent::FadeTo(float) { g_bgoOpaque(); }
void CB3BackgroundComponent::LayPattern() { g_bgoOpaque(); }
void CB3BackgroundComponent::Start(int) { g_bgoOpaque(); }
void CB3BackgroundComponent::FadePatternTo(float) { g_bgoOpaque(); }
#endif
#ifndef BGO_NO_CAMERASETUP
void __stdcall SetupMovieSprite(CFeSpriteDef *, const CVec2 *, const CVec4 *, const CVec2 *, const CVec2 *, const CXmvMovie *)
{
    g_bgoOpaque();
}
#endif
#ifndef BGO_NO_SETIMAGE
void CFeSprite::SetImage(const CVec2 *, const CVec2 *, const CVec2 *, const CVec4 *, CGtTexture *, const CVec2 *,
                         const CVec2 *, int)
{
    g_bgoOpaque();
}
#endif
#ifndef BGO_NO_ALLOC
void *(*volatile g_bgoAlloc)();
CFeSpriteDef *CFeSpritePool::Alloc(int, int) { return (CFeSpriteDef *)g_bgoAlloc(); }
#endif
#ifndef BGO_NO_SETUPRECT
void CFeSpriteDef::SetupRect(const CVec2 *, const CVec2 *, const CVec2 *, const CVec4 *) { g_bgoOpaque(); }
#endif
#endif
