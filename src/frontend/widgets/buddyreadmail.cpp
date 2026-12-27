// A message from another player in the online menus (g_widgetMgr+0x5A80): two short lines with a label and a name, and below
// them the text in a panel.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include "core/textbank.h"
#include "net/fesprites.h"
#include "frontend/online/terms.h"                      // CFeTextBoxParams
#include "render/graphicsmgr.h"

#include "core/vec2init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krMessageTextSize = 24.0f;

const float krHintTextCentreLineX = krMenuCentreX;                      // 0x0056FF78 320
const float krHintY = krTilePixels * 17.0f;                             // 0x0056FF00 272
extern SVec2Init g_readMailPositionData;  // 0x00406850 the upper left corner (288, 112)
#define g_readMailPosition ((CVec2 &)g_readMailPositionData)
extern CFeTextBoxParams g_fe_56FF58;    // 0x0056FF58 how the text is set

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

static __forceinline void SetTextScale(CFeSpriteDef *s)
{
    *(CVec2 *)&s->textScale = CVec2(2.0f, 2.0f) / s->size;
}

// FUNCTION: 0x000bc4f0 ?Prepare@CB3BuddyReadMailComponent@@QAE_NPBD00@Z
// Shows the message: `a` behind the label text 0x30 (up to 15 characters, probably the sender), `b` behind the label text
// 0x31 (up to 10, probably the date), `c` the message itself. Empty ones become "Unknown" and "Message is empty"; the calls
// must be written out in both arms of these tests. The only caller (0xAF946) ignores the result.
bool CB3BuddyReadMailComponent::Prepare(const char *a, const char *b, const char *c)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    float w = krHintTextCentreLineX;
    unsigned short *p0 = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    Raw<unsigned short *>(0xC) = p0;
    unsigned short *p1 = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0xB;
    Raw<unsigned short *>(0x10) = p1;
    unsigned short *p2 = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 200;
    Raw<unsigned short *>(0x14) = p2;
    Raw<CVec2>(0x18) = g_readMailPosition;
    Raw<CVec2>(0x20) = CVec2(0.0f, 0.0f);   // the panel's pivot
    Raw<CVec2>(0x28) = CVec2(w, krHintY);
    m_root = (CFeSpriteDef *)FeAddChildInline(parent);
    m_root->pos = *(CVec2 *)&Raw<CVec2>(0x18);
    m_30 = g_feFade.m_texDict.Alloc((int)m_root, m_layer);
    m_items[0] = g_feFade.m_texDict.Alloc((int)m_root, m_layer + 1);
    m_items[1] = g_feFade.m_texDict.Alloc((int)m_root, m_layer + 1);
    m_items[2] = g_feFade.m_texDict.Alloc((int)m_root, m_layer + 1);
    m_items[3] = g_feFade.m_texDict.Alloc((int)m_root, m_layer + 1);
    m_items[4] = g_feFade.m_texDict.Alloc((int)m_root, m_layer + 1);
    float height = krMessageTextSize;
    CFeSpriteDef *s0 = m_items[0];
    {
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(3.0f, 25.0f);
        s0->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.colour, g_textBank->strings[0x30], g_2dTextDrawB[1]);
        SetTextScale(s0);
    }
    CFeSpriteDef *s1 = m_items[1];
    {
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(3.0f, 0.0f);
        s1->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.colour, g_textBank->strings[0x31], g_2dTextDrawB[1]);
        SetTextScale(s1);
    }
    if (*a)
        Utf8ToUnicodeChecked(a, Raw<unsigned short *>(0xC), 0x10);
    else
        Utf8ToUnicodeChecked("Unknown", Raw<unsigned short *>(0xC), 0x10);
    CFeSpriteDef *s2 = m_items[2];
    {
        CFeSpriteDef *r = m_items[0];
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(r->size.x + r->pos.x + 5.0f, r->pos.y);
        s2->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_selected, Raw<unsigned short *>(0xC), g_2dTextDrawB[1]);
        SetTextScale(s2);
    }
    if (*b)
        Utf8ToUnicodeChecked(b, Raw<unsigned short *>(0x10), 0xB);
    else
        Utf8ToUnicodeChecked("Unknown", Raw<unsigned short *>(0x10), 0xB);
    CFeSpriteDef *s3 = m_items[3];
    {
        CFeSpriteDef *r = m_items[1];
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(r->size.x + r->pos.x + 5.0f, r->pos.y);
        s3->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_selected, Raw<unsigned short *>(0x10), g_2dTextDrawB[1]);
        SetTextScale(s3);
    }
    g_fe_56FF58.offset = CVec2(0.0f, 0.0f);
    g_fe_56FF58.scale = 1.0f;
    g_fe_56FF58.font = g_graphicsManager.m_fontSmall;
    g_fe_56FF58.size = krMessageTextSize;
    g_fe_56FF58.a = -1;
    g_fe_56FF58.b = -1;
    if (*c)
        Utf8ToUnicodeChecked(c, Raw<unsigned short *>(0x14), 200);
    else
        Utf8ToUnicodeChecked("Message is empty", Raw<unsigned short *>(0x14), 200);
    CFeSpriteDef *s4 = m_items[4];
    {
        CVec2 pivot(0.0f, 0.0f);
        CVec2 pos(16.0f, m_items[0]->pos.y + 25.0f);
        s4->SetupTextBox(krHintTextCentreLineX - 32.0f, &pos, &pivot, &g_feFade, Raw<unsigned short *>(0x14), &g_fe_56FF58, 0x65, 0);
    }
    {
        CFeSpriteDef *box = m_items[4];
        CVec2 size(Raw<CVec2>(0x28).x, Raw<CVec2>(0x28).y - box->pos.y);
        CVec2 anchor(0.0f, box->pos.y);
        ((CFeSpriteSetup *)m_30)->SetupPanelEx(&anchor, &Raw<CVec2>(0x20), &size, 0x1f, 0);
    }
    return true;
}

// FUNCTION: 0x000bc9c0
void CB3BuddyReadMailComponent::Release()
{
    m_active = false;
    if (m_30)
        g_feFade.m_texDict.Free(m_layer, m_30);
    if (m_items[0])
        g_feFade.m_texDict.Free(m_layer + 1, m_items[0]);
    if (m_items[1])
        g_feFade.m_texDict.Free(m_layer + 1, m_items[1]);
    if (m_items[2])
        g_feFade.m_texDict.Free(m_layer + 1, m_items[2]);
    if (m_items[3])
        g_feFade.m_texDict.Free(m_layer + 1, m_items[3]);
    if (m_items[4])
        g_feFade.m_texDict.Free(m_layer + 1, m_items[4]);
    m_30 = 0;
    m_items[0] = 0;
    m_items[1] = 0;
    m_items[2] = 0;
    m_items[3] = 0;
    m_items[4] = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}

#include "core/startvalue.h"
#include "core/vec2init.h"
SVec2Init g_readMailPositionData(288.0f, 112.0f);       // 0x00406850
CFeTextBoxParams g_fe_56FF58;                            // 0x0056FF58
