// A message from another player in the online menus (g_widgetMgr+0x5A80): two short lines, the sender and the date,
// and below them the text in a panel.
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
#include "frontend/barsprites.h"
#include "frontend/online/terms.h"                      // CFeTextBoxParams
#include "render/graphicsmgr.h"

#include "core/vec2init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krMessageTextSize = 24.0f;

const float krMessageBoxWidth = krMenuCentreX;                      // 0x0056FF78 320: width of the whole
const float krMessageBoxHeight = krTilePixels * 17.0f;                             // 0x0056FF00 272: its height
extern SVec2Init g_readMailPositionData;  // 0x00406850 the upper left corner (288, 112)
#define g_readMailPosition ((CVec2 &)g_readMailPositionData)
extern CFeTextBoxParams g_readMailTextParams;    // 0x0056FF58 how the text is set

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
// Shows the message: `sender` behind the label "From:" (up to 15 characters), `date` behind the label "Date Sent:" (up to
// 10), and the message itself. Empty ones become "Unknown" and "Message is empty"; the calls must be written out in both
// arms of these tests. The only caller (0xAF946) ignores the result.
bool CB3BuddyReadMailComponent::Prepare(const char *sender, const char *date, const char *message)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *parent = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    float width = krMessageBoxWidth;
    // room for the three texts
    unsigned short *senderText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x10;
    m_sender = senderText;
    unsigned short *dateText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0xB;
    m_date = dateText;
    unsigned short *messageText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 200;
    m_message = messageText;
    m_position = g_readMailPosition;
    m_pivot = CVec2(0.0f, 0.0f);
    m_size = CVec2(width, krMessageBoxHeight);
    m_root = (CFeSpriteDef *)FeAddChildInline(parent);
    m_root->pos = m_position;
    m_panel = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
    m_items[0] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
    m_items[1] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
    m_items[2] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
    m_items[3] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
    m_items[4] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
    float height = krMessageTextSize;
    // the two labels
    CFeSpriteDef *fromLabel = m_items[0];
    {
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(3.0f, 25.0f);
        fromLabel->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.colour, g_textBank->strings[TEXT_MAIL_FROM], g_2dTextDrawB[1]);
        SetTextScale(fromLabel);
    }
    CFeSpriteDef *dateLabel = m_items[1];
    {
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(3.0f, 0.0f);
        dateLabel->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.colour, g_textBank->strings[TEXT_MAIL_DATE_SENT], g_2dTextDrawB[1]);
        SetTextScale(dateLabel);
    }
    // the name and the date, each behind its label
    if (*sender)
        Utf8ToUnicodeChecked(sender, m_sender, 0x10);
    else
        Utf8ToUnicodeChecked("Unknown", m_sender, 0x10);
    CFeSpriteDef *senderSprite = m_items[2];
    {
        CFeSpriteDef *label = m_items[0];
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(label->size.x + label->pos.x + 5.0f, label->pos.y);
        senderSprite->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_selected, m_sender, g_2dTextDrawB[1]);
        SetTextScale(senderSprite);
    }
    if (*date)
        Utf8ToUnicodeChecked(date, m_date, 0xB);
    else
        Utf8ToUnicodeChecked("Unknown", m_date, 0xB);
    CFeSpriteDef *dateSprite = m_items[3];
    {
        CFeSpriteDef *label = m_items[1];
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(label->size.x + label->pos.x + 5.0f, label->pos.y);
        dateSprite->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_selected, m_date, g_2dTextDrawB[1]);
        SetTextScale(dateSprite);
    }
    // the message in a box below them
    g_readMailTextParams.offset = CVec2(0.0f, 0.0f);
    g_readMailTextParams.lineGap = 1.0f;
    g_readMailTextParams.font = g_graphicsManager.m_fontSmall;
    g_readMailTextParams.size = krMessageTextSize;
    g_readMailTextParams.firstLine = -1;
    g_readMailTextParams.lastLine = -1;
    if (*message)
        Utf8ToUnicodeChecked(message, m_message, 200);
    else
        Utf8ToUnicodeChecked("Message is empty", m_message, 200);
    CFeSpriteDef *messageSprite = m_items[4];
    {
        CVec2 pivot(0.0f, 0.0f);
        CVec2 pos(16.0f, m_items[0]->pos.y + 25.0f);
        messageSprite->SetupTextBox(krMessageBoxWidth - 32.0f, &pos, &pivot, &g_frontEndShared, m_message, &g_readMailTextParams, 0x65, 0);
    }
    {
        CFeSpriteDef *box = m_items[4];
        CVec2 size(m_size.x, m_size.y - box->pos.y);
        CVec2 anchor(0.0f, box->pos.y);
        ((CFeSpriteSetup *)m_panel)->SetupPanelEx(&anchor, &m_pivot, &size, FEPANEL_SMALL_BOX, 0);
    }
    return true;
}

// FUNCTION: 0x000bc9c0
void CB3BuddyReadMailComponent::Release()
{
    m_active = false;
    if (m_panel)
        g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
    if (m_items[0])
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_items[0]);
    if (m_items[1])
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_items[1]);
    if (m_items[2])
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_items[2]);
    if (m_items[3])
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_items[3]);
    if (m_items[4])
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_items[4]);
    m_panel = 0;
    m_items[0] = 0;
    m_items[1] = 0;
    m_items[2] = 0;
    m_items[3] = 0;
    m_items[4] = 0;
    FeFreeNode(m_root);
    m_root = 0;
}

#include "core/startvalue.h"
#include "core/vec2init.h"
SVec2Init g_readMailPositionData(288.0f, 112.0f);       // 0x00406850
CFeTextBoxParams g_readMailTextParams;                            // 0x0056FF58
