// Globals read by 0xAAD00 (OnlineInitTable, p414_fron): the table's colours and the small font.
#include "frontend/online/gamebrowser.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

#include "frontend/feiconuvs.h"
CFeUVRect g_iconRects[21];
void *volatile g_tableEsc[] = { &g_frontEndShared.m_text, g_iconRects,&g_graphicsManager.m_fontSmall, g_feSharedIconTextures };
