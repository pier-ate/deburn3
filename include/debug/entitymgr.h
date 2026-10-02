// The entity manager at 0x0060EA00 (constructed by 0x1A9930 from .CRT$XCU segment 498;
// src/debug/entitymgr.cpp, config/tu_split.csv tu 517): the entity hierarchy and its controllers
// (docs/research/classes.md sections 4.1 and F10). Only the clock members are declared; they are
// addressed absolutely by their users. Names are placeholders.
#ifndef DEBUG_ENTITYMGR_H
#define DEBUG_ENTITYMGR_H

extern float g_frameTime;               // 0x0060EA1C (+0x1C) frame time, seconds
extern float g_worldTime;               // 0x0060EA20 (+0x20) world clock

#endif
