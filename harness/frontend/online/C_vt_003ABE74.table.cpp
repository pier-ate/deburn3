// Globals read by 0xAAD00 (OnlineInitTable, p414_fron): the table's colours and the small font.
#include "frontend/online/screens_C_vt_003ABE74.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

int g_fe_557740[4];
void *volatile g_tableEsc[] = { &g_feFade.m_text, g_fe_557740, &g_graphicsManager.m_fontSmall, g_feArrowTexture };
