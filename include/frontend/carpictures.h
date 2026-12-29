// g_carousel: the row of car pictures on SELECT CAR and on the screens of the REWARDS menu, g_widgetMgr.m_carousel, under the
// name by which most screens reach it.
#ifndef FRONTEND_CARPICTURES_H
#define FRONTEND_CARPICTURES_H

#include "frontend/carousel.h"
#include "core/inobject.h"
#define g_carousel IN_OBJECT(g_widgetMgr, 0x61c0, CB3CarouselComponent *)  // 0x005560F0

// The globals in front of it, 0x55609E, 0x556094 and 0x556000, are fields of the car's 3D view
// g_widgetMgr.m_carView (CB3CarViewComponent at 0x555FF0: m_visibleSlot +0xAE, m_loadStep +0xA4, m_phys +0x10).

#endif
