// Globals read by 0xAAD00 (OnlineInitTable, p414_fron): the table's colours and the small font.
#include "frontend/online/screens_C_vt_003ABE74.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"

CVec4 g_feTextColour;
int g_fe_557740[4];
CFont *g_fontSmall;
struct CTexture *g_feArrowTexture[32];
void *volatile g_tableEsc[] = { &g_feTextColour, g_fe_557740, &g_fontSmall, g_feArrowTexture };
