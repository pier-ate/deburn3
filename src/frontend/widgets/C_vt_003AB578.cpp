// Front-end widget C_vt_003AB578 (config/tu_split.csv, 0xBEB10-0xC0xxx, g_widgetMgr+0x6428):
// two grid-cursor sprites that ease towards a size taken from the lobby state. (W4D)
// 0xBEB10 is not a member of the widget: it reads the lobby object at 0x5560F0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/rdataconst.h"
#include "core/maths.h"
#include "frontend/C_vt_003AB578.h"
#include "frontend/felobby.h"
#include "frontend/widgetmgr.h"         // g_widgetMgr.m_w60C0 (the lobby cursor, busy flag, pairs; esc71)
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feScreenPhase

// FUNCTION: 0x000beb10
int CFeLobby::SlotIndex(int slot)
{
    if (m_state != 3 && m_state != 4) {
        CFeLobbyRow *e = (CFeLobbyRow *)((char *)this + slot * 12);
        int n = 0;
        if (e->player)
            n = e->player->count;
        return e->index % Max(n, 1);
    }
    return 0;
}

// Where the two stat-label cursors sit in the scaled box (Init writes 0.481 / 0.789 with y 0; Open reads
// them). .data 0x00570088, NOT g_feTune+0x58 (that is 0x406A88, the arrow colour in .rdata: with the old
// store the labels sat at 0 and the arrows were purple; mvploop89).
extern CVec2 g_carCursorPos[2];         // 0x00570088

// FUNCTION: 0x000beb80
void C_vt_003AB578::Init()
{
    Register(3);
    m_cur[0] = g_k3A69C4;
    m_target[0] = g_k3A69C4;
    m_cur[1] = g_k3A69C4;
    m_target[1] = g_k3A69C4;
    m_a[0] = 0;
    m_sprites[0] = 0;
    m_b[0] = 0;
    m_a[1] = 0;
    m_sprites[1] = 0;
    m_b[1] = 0;
    g_carCursorPos[0].x = 0.481f;       // movss [0x570088] ...: the stat labels' positions, not g_feTune
    g_carCursorPos[0].y = 0.0f;
    g_carCursorPos[1].x = 0.789f;
    g_carCursorPos[1].y = 0.0f;
}

// FUNCTION: 0x000bf4c0
void C_vt_003AB578::RefreshTargets()
{
    int cur = g_widgetMgr.m_w60C0.m_slotB;
    unsigned char flag;
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        flag = g_feLobby.m_entries[g_feLobby.m_selected + 20].flag;
    else
        flag = g_feLobby.m_entries[g_feLobby.m_selected].flag;
    m_want = (flag == 0);
    if (cur > -1 && g_widgetMgr.m_w60C0.m_a4 != 1) {
        m_target[0] = ClampF((g_widgetMgr.m_w60C0.m_phys[cur][1] - g_k395D54) * (1.0f / 65.0f), g_k3A69C4, 1.0f);
        m_target[1] = ClampF((g_widgetMgr.m_w60C0.m_phys[cur][0] - g_k3A2808) * 0.0005f, g_k3A69C4, 1.0f);
    } else {
        m_target[0] = g_k3A69C4;
        m_target[1] = g_k3A69C4;
    }
}

// FUNCTION: 0x000bf5f0
void C_vt_003AB578::Update(float dt)
{
    if (m_target[0] > m_cur[0]) {
        m_cur[0] = dt * 3.0f + m_cur[0];
        if (m_cur[0] > m_target[0])
            m_cur[0] = m_target[0];
    } else if (m_cur[0] > m_target[0]) {
        m_cur[0] = m_cur[0] - dt * 3.0f;
        if (m_cur[0] < 0.1f)
            m_cur[0] = 0.1f;
    }
    if (m_target[1] > m_cur[1]) {
        m_cur[1] = dt * 3.0f + m_cur[1];
        if (m_cur[1] > m_target[1])
            m_cur[1] = m_target[1];
    } else if (m_cur[1] > m_target[1]) {
        m_cur[1] = m_cur[1] - dt * 3.0f;
        if (m_cur[1] < 0.1f)
            m_cur[1] = 0.1f;
    }
    for (int i = 0; i < 2; i++) {
        CFeSpriteDef *s = m_sprites[i];
        float v = (float)(int)((m_cur[i] + 0.0001f) * 10.0f) * 0.1f;
        CVec2 sz(g_feTune[0x40 / 4] * g_feTune[0x00 / 4] * v, g_feTune[0x44 / 4] * g_feTune[0x04 / 4]);   // esc62: operand order = the game's loads
        CVec2 uv((g_feTune[0x28 / 4] - g_feTune[0x20 / 4]) * v + g_feTune[0x20 / 4], g_feTune[0x2C / 4]);
        s->size = sz;
        s = m_sprites[i];
        CVec2 *p = &s->invSize;
        p[0] = *(CVec2 *)&g_feTune[0x20 / 4];
        p[1] = uv;
    }
    if (g_feLobby.m_state == 0 && m_want != m_shown) {
        bool hide;
        if (!m_want || m_3e)
            hide = true;
        else
            hide = false;
        int mode = !hide;
        g_feTexDict.m_layers[m_layer].mode = mode;
        g_feTexDict.m_layers[m_layer + 1].mode = mode;
        g_feTexDict.m_layers[m_layer + 2].mode = mode;
        m_shown = m_want;
    }
}

// Link-only (RULES p572, esc227): the harness escapes both; in the final link Slot0 scheduled its CVec2
// copy's first load ahead of the g_fe_557A60 read (game: after it). /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeFe578[] = { &g_fe_557A60, &g_feScreenPhase };

// FUNCTION: 0x000bf7f0
void C_vt_003AB578::Slot0(int arg)
{
    if (g_feScreenPhase == 2 || g_feScreenPhase == 3) {
        CVec2 p(g_feTune[0x48 / 4], (1.0f - g_fe_557A60) * g_feTune[0x54 / 4]);
        m_rootPos->pos = p;
    }
    RefreshTargets();
    Update(*(float *)&arg);
}

// FUNCTION: 0x000bf860 (NONMATCHING two register swaps in the tail of each inlined root-free (4 lines; ecx/edx order); tried: 4 spellings of the tail, shared list helper, harness FeListFree `if (f = block->next = ..)` tail; suspect: the inlined root-free is another header-inline helper, see ltcg-matching.md esc87 free-list push tie; best score 8)
void C_vt_003AB578::Release()
{
    m_active = false;
    for (int i = 0; i < 2; i++) {
        if (m_b[i]) {
            g_feTexDict.Free(m_layer, m_b[i]);
            m_b[i] = 0;
        }
        if (m_a[i]) {
            g_feTexDict.Free(m_layer + 1, m_a[i]);
            m_a[i] = 0;
        }
        if (m_sprites[i]) {
            g_feTexDict.Free(m_layer + 2, m_sprites[i]);
            m_sprites[i] = 0;
        }
    }
    g_feTexDict.m_layers[m_layer].m_0C = 0;
    g_feTexDict.m_layers[m_layer + 1].m_0C = 0;
    g_feTexDict.m_layers[m_layer + 2].m_0C = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
    FeFreeRootSprite(m_rootPos);
    m_rootPos = 0;
}

#include "cg1/fenode.h"                // CFeNode, HudFontTextWidth
#include "core/textbank.h"
#include "track/texdict.h"
extern CFont *g_fontSmall;              // 0x004D6188
extern CVec4 g_feItemColour;            // 0x00557880 (g_feFade+0: the normal item colour)
extern CVec2 g_carCursorTextPivot;      // 0x00406A20 (0.5 0)
extern CVec2 g_carCursorArrowPivot;     // 0x00406A28 (0.5 0.5)
extern CVec2 g_carCursorArrowSize;      // 0x00406A30 (0.25 0.4, times the scale)
extern CVec2 g_carCursorArrowUV0;       // 0x00406A50
extern CVec2 g_carCursorArrowUV1;       // 0x00406A58
extern CVec2 g_carCursorTextOffset;     // 0x00406A60 (256 384)
extern CVec2 g_carCursorArrowOffset;    // 0x00406A68 (256 408)
extern CVec2 g_carCursorScale;          // 0x00406A70 (384 32)
extern CVec2 g_carCursorRootPos;        // 0x00406A78 (0 384)
extern CVec2 g_carCursorRootSize;       // 0x00406A80 (640 32)
extern CVec4 g_carCursorArrowColourB;   // 0x00406A90 (1 1 1 1)
extern CVec4 g_carCursorArrowColourA;   // 0x00406AA0 (0.3 0.3 0.3 1)

// A root node taken from the front end's root (g_feTextureId) child pool (CGt2dFrame::AddChild inlined).
static inline CGt2dFrame *OpenRootNode()
{
    CGt2dFrame *root = (CGt2dFrame *)g_feTexDict.m_textureId;
    CGt2dFrame *node = root->AddChild();
    node->pos = CVec2(0.0f, 0.0f);
    node->size = CVec2(1.0f, 1.0f);
    node->colour.x = node->colour.y = node->colour.z = node->colour.w = 1.0f;
    return node;
}

// Sprite fields as Open fills them (text: font, string, 1/width; image: uvs, texture).
struct SCursorSprite
{
    CVec2            pos;               // +0x00
    CVec2            size;              // +0x08
    CVec4            colour;            // +0x10
    union {
        struct { const CFont *font; const unsigned short *text; float invWidth; } t;   // +0x20
        struct { float uv0[2]; float uv1[2]; CTexture *texture; int zero; } i;    // +0x20
    };
    char             m_38[0x3C - 0x38];
    void            *draw;              // +0x3C
};

static void OpenCursorText(SCursorSprite *s, const unsigned short *text, const CVec2 &at)
{
    CVec2 base(g_carCursorTextOffset.x + g_carCursorScale.x * at.x,
               g_carCursorTextOffset.y + g_carCursorScale.y * at.y);
    float w = HudFontTextWidth(g_fontSmall, text);
    float width = w * 20.0f;
    s->t.font = g_fontSmall;
    s->t.text = text;
    s->t.invWidth = 1.0f / w;
    s->pos.x = base.x - width * g_carCursorTextPivot.x;
    s->pos.y = base.y - 20.0f * g_carCursorTextPivot.y;
    s->size.x = width;
    s->size.y = 20.0f;
    s->colour = g_feItemColour;
    s->draw = (void *)Draw2DTextA;
}

static void OpenCursorArrow(SCursorSprite *s, const CVec2 &at, const CVec4 &colour)
{
    CTexture *tex = g_feTextures->Find("CarArrow");
    CVec2 size(g_carCursorArrowSize.x * g_carCursorScale.x, g_carCursorArrowSize.y * g_carCursorScale.y);
    CVec2 pos(at.x * g_carCursorScale.x + g_carCursorArrowOffset.x,
              at.y * g_carCursorScale.y + g_carCursorArrowOffset.y);
    s->i.texture = tex;
    s->i.zero = 0;
    s->i.uv0[0] = g_carCursorArrowUV0.x;
    s->i.uv0[1] = g_carCursorArrowUV0.y;
    s->i.uv1[0] = g_carCursorArrowUV1.x;
    s->i.uv1[1] = g_carCursorArrowUV1.y;
    s->pos.x = pos.x - size.x * g_carCursorArrowPivot.x;
    s->pos.y = pos.y - size.y * g_carCursorArrowPivot.y;
    s->size = size;
    s->colour = colour;
    s->draw = (void *)Draw2DImage;
}

// FUNCTION: 0x000bec10 ?Open@C_vt_003AB578@@ (NONMATCHING p567 harness build (was an MVP draft, mvploop12); returns true in AL, which OpenCarShow ignores)
// Opens the widget: two root nodes (+0x34 the sprites' parent, +0x38 the clip of the three layers at
// (0,384) 640x32), per player a name text (strings 0x16E/0x170) on layer +0 and two "CarArrow" images
// (dim on layer +1, white on layer +2) at g_carCursorPos.
void C_vt_003AB578::Open(bool b)
{
    m_active = true;
    m_0B = false;
    m_rootPos = (CFeSpriteDef *)OpenRootNode();
    m_3e = b;
    for (int i = 0; i < 2; i++) {
        m_b[i] = g_feTexDict.Alloc((int)m_rootPos, m_layer);
        m_a[i] = g_feTexDict.Alloc((int)m_rootPos, m_layer + 1);
        m_sprites[i] = g_feTexDict.Alloc((int)m_rootPos, m_layer + 2);
    }
    CGt2dFrame *clip = OpenRootNode();
    m_root = (CFeSpriteDef *)clip;
    clip->pos = g_carCursorRootPos;
    clip->size = g_carCursorRootSize;
    g_feTexDict.m_layers[m_layer].m_0C = (int)m_root;
    g_feTexDict.m_layers[m_layer + 1].m_0C = (int)m_root;
    g_feTexDict.m_layers[m_layer + 2].m_0C = (int)m_root;
    OpenCursorText((SCursorSprite *)m_b[0], g_textBank->strings[0x16E], g_carCursorPos[0]);
    OpenCursorText((SCursorSprite *)m_b[1], g_textBank->strings[0x170], g_carCursorPos[1]);
    for (int i = 0; i < 2; i++) {
        OpenCursorArrow((SCursorSprite *)m_a[i], g_carCursorPos[i], g_carCursorArrowColourA);
        OpenCursorArrow((SCursorSprite *)m_sprites[i], g_carCursorPos[i], g_carCursorArrowColourB);
    }
    m_want = false;
    m_shown = false;
}
