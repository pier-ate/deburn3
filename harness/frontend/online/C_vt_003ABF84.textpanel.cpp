// esc275: Refresh 0x97520 expands C_vt_003AB550::BuildText (frontend/textpanel.h) with mode=false,
// a10=1; the other two arms are dead there but still referenced: these satisfy the link only.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "frontend/feicons.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"

int g_esc275TpSink[4];
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_esc275TpSink[0] = (int)height + a + b;
}
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
    g_esc275TpSink[1] = (int)height;
}
PFN_FeSpriteDraw const g_2dTextDrawB[3] = { 0, 0, 0 };
CFeTextBoxParams g_feTextBoxParams;
