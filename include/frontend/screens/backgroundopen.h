// CB3BackgroundComponent::Open (0xB9620) as the game expands it at a call with a constant mode. The whole body
// must stay here, not only the case that runs: the unused cases change the caller's stack frame.
// Keep it the same as src/frontend/widgets/background.cpp.
#ifndef FRONTEND_SCREENS_BACKGROUNDOPEN_H
#define FRONTEND_SCREENS_BACKGROUNDOPEN_H

#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "frontend/femisc.h"
#include "frontend/fetextures.h"
#include "app/feloader.h"

extern const float krBackgroundMenuExtentY;     // 0x0056FDE8 (background.cpp's copy of the screen height)
#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240)
#include "frontend/scrollbar.h"         // g_iconRects 0x005576B0: [0] is the unit rectangle
#define g_stillPictureTexture IN_OBJECT(g_carSlots, 0x700, CTexture **)  // 0x00464718

static __forceinline bool OpenBackground(CB3BackgroundComponent *w, int mode)
{
    CVec4 &tint = w->m_movieColour;
    int layer = w->m_layer;
    int l1 = w->m_layer + 1;
    int l2 = w->m_layer + 2;
    w->m_active = true;
    w->m_0B = false;
    int texId = g_feFade.m_texDict.m_textureId;
    w->m_style = (char)mode;
    w->m_loadingShown = g_feFade.m_loading;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[l2].mode = 16;
    g_feFade.m_texDict.m_layers[l1].mode = 8;
    switch (mode) {
    case 3:
    case 6: {
        w->m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        CVec2 size(g_feBackgroundWidth, krBackgroundMenuExtentY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 0.0f);
        ((CFeSpriteDef *)w->m_handle)->SetupRect(&anchor, &pivot, &size, &g_feFade.m_black);
        return true;
    }
    case 1: {
        w->m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        g_movieNumber = 0x1A;
        tint = g_feFade.m_white;
        if (g_movieState == 0x17) {
            CVec2 size(g_feBackgroundWidth, 352.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            FeCameraSetup((CFeSpriteDef *)w->m_handle, &anchor, &tint, &pivot, &size, &g_feCamera);
        } else {
            w->m_movieStarted = false;
            w->m_movieLoaded = false;
            w->m_movieBoxPending = true;
            CVec2 size(g_feBackgroundWidth, 352.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            ((CFeSpriteDef *)w->m_handle)->SetupRect(&anchor, &pivot, &size, &g_feFade.m_black);
        }
        w->FadeTo(-1.0f);
        w->LayPattern();
        return true;
    }
    case 0: {
        w->m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        if (g_movieNumber != 0x1A) {
            g_frontEnd.CloseMovie();
            g_movieNumber = 0x1A;
        }
        tint = g_feFade.m_white;
        if (g_movieState == 0x17) {
            CVec2 size(g_feBackgroundWidth, 352.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            FeCameraSetup((CFeSpriteDef *)w->m_handle, &anchor, &tint, &pivot, &size, &g_feCamera);
        } else {
            w->m_movieStarted = false;
            w->m_movieLoaded = false;
            w->m_movieBoxPending = true;
            CVec2 size(g_feBackgroundWidth, 352.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            ((CFeSpriteDef *)w->m_handle)->SetupRect(&anchor, &pivot, &size, &g_feFade.m_black);
        }
        w->FadeTo(0.8f);
        w->LayPattern();
        return true;
    }
    case 10: {
        w->m_movieStarted = true;
        w->m_movieLoaded = true;
        w->m_fade = 0.0f;
        w->m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        CVec2 size(g_feBackgroundWidth, 352.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        FeCameraSetup((CFeSpriteDef *)w->m_handle, &anchor, &g_feFade.m_white, &pivot, &size, &g_feCamera);
        w->FadeTo(-1.0f);
        w->LayPattern();
        return true;
    }
    case 2: {
        w->m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        {
            CVec2 size(g_feBackgroundWidth, 480.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 0.0f);
            FeCameraSetup((CFeSpriteDef *)w->m_handle, &anchor, &g_feFade.m_white, &pivot, &size,
                          &g_feCamera);
        }
        CFeSprite *mark = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, l2);
        w->m_pattern[0] = (CFeSpriteDef *)mark;
        {
            CVec4 colour;
            colour.x = 0.0f;
            colour.y = 0.0f;
            colour.z = 0.0f;
            colour.w = 0.0f;
            CVec2 size(10.0f, 10.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 0.0f);
            mark->SetImage(&anchor, &pivot, &size, &colour, g_backdropTexture, &g_iconRects[0].uv0,
                           &g_iconRects[0].uv1, 0);
        }
        return true;
    }
    case 5: {
        CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, layer);
        w->m_handle = (int)spr;
        CVec2 size(g_feBackgroundWidth, 384.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        spr->SetImage(&anchor, &pivot, &size, &g_feFade.m_white, g_stillPictureTexture, &g_iconRects[0].uv0,
                      &g_iconRects[0].uv1, 0);
        break;
    }
    case 8:
        if (!w->m_loadingShown)
            return true;
        // fall through
    case 4:
    default:
        w->Start(0);
        w->LayPattern();
        return true;
    case 7:
        return true;
    case 9:
        if (w->m_loadingShown) {
            w->FadeTo(1.0f);
            w->LayPattern();
            return true;
        }
        w->FadeTo(0.8f);
        w->LayPattern();
        return true;
    case 11:
        w->m_handle = 0;
        tint = g_feFade.m_white;
        break;
    }
    w->FadeTo(-1.0f);
    w->FadePatternTo(-1.0f);
    return true;
}

#endif
