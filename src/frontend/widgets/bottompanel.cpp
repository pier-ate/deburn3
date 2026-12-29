// The panel along the bottom of the menus (g_widgetMgr+0xA7C), behind the button prompts and the help text. While the help
// bar (g_widgetMgr+0xD08) is shown, a second panel stands 32 pixels higher.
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
#include "frontend/barsprites.h"
#include "vehicle/snapshotbuffer.h"
#include "app/feloader.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krPromptRaise     = 32.0f;
const float krPromptBarHeight = 64.0f;
const float krPromptWidth     = 600.0f;
const float krSlideUp   = -96.0f;

const float krPromptY = krLayoutSizeY + krPromptRaise;                  // 0x00571288 512: lower edge of the upper panel
const float krPromptsHomeX = krPromptRaise + krPromptBarHeight;         // 0x005712A0 96: its height
const float krPromptBarSlideOverhang = krPromptRaise + krPromptBarHeight; // 0x005712DC 96: how far below everything starts

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants311(float r) { return r * krPromptWidth; }


void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst);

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
static __forceinline void FeResetRect(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}
static __forceinline void FeSetPos(CFeSpriteDef *n, float x, float y)
{
    CVec2 p(x, y);
    n->pos = p;
}

// FUNCTION: 0x000d3af0
// Opens the two panels. Outside the menus (g_session is not g_frontEnd) a copy of the upper one lies on the layer above. In
// PHASE_START everything starts below the screen.
bool CB3PromptBarComponent::Refresh()
{
    int panelLayer = m_layer;
    m_active = true;
    m_0B = false;
    CGt2dFrame *rootFrame = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    int frontLayer = panelLayer + 1;
    m_root = (CFeSpriteDef *)FeAddChildInline(rootFrame);
    FeResetRect(m_root);
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_START)
        FeSetPos(m_root, 0.0f, krPromptBarSlideOverhang);
    m_upperPanel = g_frontEndShared.m_spritePool.Alloc((int)m_root, panelLayer);
    m_lowerPanel = g_frontEndShared.m_spritePool.Alloc((int)m_root, frontLayer);
    {
        CVec2 upperSize(krMenuTotalWidth, krPromptsHomeX);
        CVec2 upperPivot(0.0f, 1.0f);
        CVec2 upperAnchor(0.0f, krPromptY);
        ((CFeSpriteSetup *)m_upperPanel)->SetupPanel(&upperAnchor, &upperPivot, &upperSize);
    }
    {
        CVec2 lowerSize(krMenuTotalWidth, krPromptBarHeight);
        CVec2 lowerPivot(0.0f, 1.0f);
        CVec2 lowerAnchor(0.0f, krLayoutSizeY);
        ((CFeSpriteSetup *)m_lowerPanel)->SetupPanel(&lowerAnchor, &lowerPivot, &lowerSize);
    }
    if (g_session != &g_frontEnd) {
        m_upperPanelCopy = g_frontEndShared.m_spritePool.Alloc((int)m_root, frontLayer);
        FeCopySprite(m_upperPanel, m_upperPanelCopy);
    }
    return true;
}

// FUNCTION: 0x000d3cb0
// Copies a sprite. Must be `extern inline`: its callers (0xE5570) depend on it.
extern inline __declspec(noinline) void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst)
{
    // Must be copied like this, not with `*dst = *src`.
    const int *s = (const int *)src;
    int *d = (int *)dst;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
    dst->colour = src->colour;
    for (int i = 8; i < 16; i++)
        d[i] = s[i];
}

// FUNCTION: 0x000d3d00 ?UpdateFrame@CB3PromptBarComponent@@
// Slot 0: while the help bar is shown, raises the upper panel over the lower one (it slides while a screen comes or
// goes), else keeps both in one place. In PHASE_START and PHASE_END it slides everything in from below and out again.
void CB3PromptBarComponent::UpdateFrame(int arg)
{
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN:
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK:
        if (g_widgetMgr.m_helpBar.m_active) {
            float off = g_frontEndShared.m_progress * krPromptRaise;
            CVec2 p = m_lowerPanel->pos;
            p -= CVec2(0.0f, off);      // must be -= with a vector
            m_upperPanel->pos = p;
        }
        break;
    case CFrontEndShared::PHASE_SHOWN:
        if (g_widgetMgr.m_helpBar.m_active)
            FeSetPos(m_upperPanel, m_upperPanel->pos.x, m_lowerPanel->pos.y - krPromptRaise);
        else if (m_upperPanel->pos.y != m_lowerPanel->pos.y)
            FeSetPos(m_upperPanel, m_upperPanel->pos.x, m_lowerPanel->pos.y);
        // fall through
    case CFrontEndShared::PHASE_START:
    case CFrontEndShared::PHASE_END: {
        float off = g_frontEndShared.m_progress * krSlideUp;
        FeSetPos(m_root, 0.0f, off + krPromptBarSlideOverhang);
        break;
    }
    }
    if (m_upperPanelCopy)
        FeCopySprite(m_upperPanel, m_upperPanelCopy);
}

// FUNCTION: 0x000d3e40
void CB3PromptBarComponent::Release()
{
    int layer = m_layer;
    int frontLayer = layer + 1;
    m_active = false;
    g_frontEndShared.m_spritePool.Free(layer, m_upperPanel);
    m_upperPanel = 0;
    g_frontEndShared.m_spritePool.Free(frontLayer, m_lowerPanel);
    m_lowerPanel = 0;
    if (m_upperPanelCopy) {
        g_frontEndShared.m_spritePool.Free(frontLayer, m_upperPanelCopy);
        m_upperPanelCopy = 0;
    }
    FeFreeRootSprite(m_root);
    m_root = 0;
}
