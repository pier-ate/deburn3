// CB3BackgroundComponent::BeginOpen, for the screens that open the background themselves. In a header of its own, and not in
// widgetmgr.h, because its definition changes the code of files that only include that one.
#ifndef FRONTEND_BACKGROUNDSTART_H
#define FRONTEND_BACKGROUNDSTART_H

#include "frontend/widgetmgr.h"

// What Open (0xB9620) does first in every style: opens the widget with nothing in it yet. The screens where the game
// expanded Open begin with it and go on with the part of their style.
// The layers must be read from g_widgetMgr and the rest written through `w`: the compiler orders the loads differently
// otherwise. __forceinline: with plain inline it stays a call in CB3MoviePage::Update and CB3EventFinishedPage::ShowResult.
__forceinline void CB3BackgroundComponent::BeginOpen(char style)
{
    CB3BackgroundComponent *w = this;
    w->CFeWidget::Prepare();
    int borderLayer = g_widgetMgr.m_background.m_layer + 1;
    int patternLayer = g_widgetMgr.m_background.m_layer + 2;
    w->m_style = style;
    w->m_loadingShown = g_frontEndShared.m_loading;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[patternLayer].mode = 16;     // textures repeat
    g_frontEndShared.m_spritePool.m_layers[borderLayer].mode = 8;       // no filter
}

#endif
