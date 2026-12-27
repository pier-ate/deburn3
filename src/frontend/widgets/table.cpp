// CB3TableComponent: a table: one text of several lines over a panel or over one bar per line. Also the callbacks for
// pictures inside a text (a row of small icons, a car's picture): each has a function that draws it and one that gives
// its size (0xED530 and 0xED680, 0xED280 and 0xED6A0). The text layout (0x1C4BF2) calls them.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krTextLineCount = 3.0f;
const float krRowIconHeight = 12.0f;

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
#include "frontend/feicons.h"
#include "frontend/fedraw.h"

#include "core/conv.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"
#include "frontend/feheap.h"
#include "frontend/febar.h"
#include "frontend/fecommon.h"
#include "frontend/fetextfit.h"
#include "cg1/fenode.h"
#include "cg1/wstring.h"
#include "audio/sfxplayer.h"
#include "frontend/loadscreen.h"       // g_frontEndRequest, FindGoalSlot
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"
#include "track/texdict.h"
#include "cg1/cgsid.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "frontend/fetitle.h"           // g_feTexture46468C
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"           // g_carIds
#include "frontend/fetext.h"            // FormatTime, FormatDistance
#include "assets/vehicledb.h"           // FindCrashEventIndex
#include "assets/events.h"              // FindTrackIndex
#include "game/savegame.h"              // g_progress
#include "profile/records.h"            // SRecords (BuildPage's record tables)
#include "core/rdataconst.h"            // g_k3A1248 (pi/180)
#include "render/graphicsmgr.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
#include "core/startvalue.h"

// The file's own constants, in the game's order.
const float krRowIconGap  = 2.0f;
const float krFrameBorder = 3.0f;
const float krArrowGap    = 5.0f;

const CVec2 kUpArrowPivot(0.0f, 0.0f);                                  // 0x004A34C0
const CVec2 kDownArrowPivot(0.0f, 1.0f);                                // 0x004085A0
const CVec2 kArrowSize(24.0f, 12.0f);                                   // 0x004085A8
const CVec2 kUpArrowUV0(0.0f, 0.0f);                                    // 0x004A34C8
const CVec2 kDownArrowUV1(0.3125f, 0.0f);                               // 0x004085B0
const CVec2 kDownArrowUV0(0.0f, 0.34375f);                              // 0x004085B8
const CVec2 kUpArrowUV1(0.3125f, 0.34375f);                             // 0x004085C0

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants320(float r) { return r * krTextLineCount + r * krFrameBorder; }

#define FLU_ALLOC(n)                                                    \
    w->Raw<int>(0x58) = (n);                                            \
    for (int k = 0; k < w->Raw<int>(0x58); k++)                         \
        (&w->Raw<CFeSpriteDef *>(0x4C))[k] = g_feFade.m_texDict.Alloc(root, w->m_layer);
#undef FLU_ALLOC

// FUNCTION: 0x000eca20 ?PrepareSplitBackground@CB3TableComponent@@QAE_NPBX000@Z
// Opens the table with a panel behind the lines from 1 on and a strip behind line 0 (the headings).
// a = anchor, b = pivot, c = size, d = the text.
bool CB3TableComponent::PrepareSplitBackground(const void *a, const void *b, const void *c, const void *d)
{
    const CVec2 *anchor = (const CVec2 *)a;
    const CVec2 *size = (const CVec2 *)c;
    m_active = true;
    m_0B = false;
    unsigned long root = g_feFade.m_texDict.m_textureId;
    m_flags = 5;
    Raw<int>(0x1C) = 0;
    int layer = m_layer + 1;
    m_text = g_feFade.m_texDict.Alloc(root, layer);
    ((CFeSpriteDef *)m_text)->SetupAnchoredRect(d, anchor, &g_feFade.m_black, (const CVec2 *)b, size);
    CVec2 cs;
    CVec2 back;
    {
        CVec2 head;
        head.x = anchor->x;
        CVec2 pos;
        head.y = FeTextCharPos((CFeSpriteDef *)m_text, &pos, 1)->y;
        back = *size;
        back.y = back.y - (head.y - anchor->y);
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
        m_panel = (int)panel;
        pos.x = 0.0f;
        pos.y = 0.0f;
        panel->SetupPanelEx(&head, &pos, &back, 0x1E, 0);
    }
    {
        back = *size;
        CVec2 *r = FeTextCharSize((CFeSpriteDef *)m_text, &cs, 0);
        back.y = r->y;
        CFeSpriteSetup *strip = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
        Raw<CFeSpriteSetup *>(0x14) = strip;
        CVec2 zero(0.0f, 0.0f);
        strip->SetupPanelEx(anchor, &zero, &back, 0x1D, 0);
    }
    return true;
}

extern float g_hudGridBottom;            // 0x0054F374
extern float g_hudGridTop;             // 0x0054F394
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx);        // 0x48430

extern int  g_feArrowsEnabled;                // 0x004A1D70 (the `a` of the last PrepareRowBackgrounds: arrows wanted)

// FUNCTION: 0x000ecb60 ?PrepareRowBackgrounds@CB3TableComponent@@QAE_NPAX0H0_NPBX2@Z
// Opens the table with one bar per line, from line 1 when `flag` is clear, and with `a` two arrows at its right, at the
// top and at the bottom, which say that the list can be scrolled. c = anchor, b = size, d = pivot, e = the text,
// f = room for the bars' sprites. The locals of the loop and the two blocks must stay.
bool CB3TableComponent::PrepareRowBackgrounds(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS();
    CONV_STACK(c);
    CONV_STACK(d);
    CONV_STACK(flag);
    CONV_STACK(e);
    CONV_STACK(f);
    const CVec2 *size = (const CVec2 *)b;
    const CVec2 *anchor = (const CVec2 *)c;
    const CVec2 *pivot = (const CVec2 *)d;
    g_feArrowsEnabled = a;
    m_active = true;
    m_0B = false;
    int first = 1;
    int root = g_feFade.m_texDict.m_textureId;
    m_flags = 9;
    if (flag) {
        first = 0;
        m_flags = 0x19;
    }
    Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_text = text;
    text->SetupAnchoredRect(e, anchor, &g_feFade.m_black, pivot, size);
    m_bars = (CFeSpriteDef **)f;
    int i = first;
    m_table = (void *)e;
    if (i < *(int *)((char *)m_table + 8)) {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
        float kx = k * 38.0f;
        do {
            CVec2 head;
            head.x = anchor->x;
            CVec2 pos;
            head.y = FeTextCharPos((CFeSpriteDef *)m_text, &pos, i)->y;
            CVec2 sz = *size;
            CVec2 cs;
            sz.y = FeTextCharSize((CFeSpriteDef *)m_text, &cs, i)->y;
            CFeSpriteDef *s = g_feFade.m_texDict.Alloc(root, m_layer);
            m_bars[i] = s;
            s = m_bars[i];
            float inv = 1.0f / sz.x;
            float ky = k * 19.0f;           // must stand in the loop
            CVec2 *invSize = &s->invSize;   // must be a pointer
            invSize->x = (inv * kx) * sz.y;
            invSize->y = (ky * inv) * sz.y;
            CVec2 pv(0.0f, 0.0f);
            s->pos = head - pv * sz;
            s->size = sz;
            s->colour = white;
            s->draw = (PFN_FeSpriteDraw)DrawSplitBar;
            i++;
        } while (i < *(int *)((char *)m_table + 8));
    }
    if (g_feArrowsEnabled) {
        CTexture *arrow = g_feTextures->Find("CarArrow");
        m_arrow0 = 0;
        m_arrow1 = 0;
        m_arrow0 = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        m_arrow1 = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        {
            CVec2 at;
            at.x = m_bars[0]->size.x + m_bars[0]->pos.x + krArrowGap;
            at.y = ((CFeSpriteDef *)m_text)->pos.y;
            ((CFeSprite *)m_arrow0)->SetImage(&at, &kUpArrowPivot, &kArrowSize, &g_feFade.m_white,
                                              arrow, &kUpArrowUV0, &kUpArrowUV1, 0);
        }
        {
            CVec2 at;
            const CFeSpriteDef *label = (CFeSpriteDef *)m_text;
            at.x = m_bars[0]->size.x + m_bars[0]->pos.x + krArrowGap;
            at.y = label->size.y + label->pos.y;
            ((CFeSprite *)m_arrow1)->SetImage(&at, &kDownArrowPivot, &kArrowSize, &g_feFade.m_white,
                                              arrow, &kDownArrowUV0, &kDownArrowUV1, 0);
        }
    }
    return true;
}

// FUNCTION: 0x000ece60 ?OpenHeadingAndBars@CB3TableComponent@@QAE_NPBXPBUCVec2@@11HPAPAUCFeSpriteDef@@@Z
// Opens the table with a panel behind line 0 (the headings) and one bar behind each line after it, each as high as the
// laid-out text. `list` = the text, `sprites` = room for the bars' sprites. ky and kx must stay locals.
bool CB3TableComponent::OpenHeadingAndBars(const void *list, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int rows, CFeSpriteDef **sprites)
{
    m_active = true;
    m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    m_flags = 0x19;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_text = text;
    text->SetupAnchoredRect(list, anchor, &g_feFade.m_black, pivot, size);
    m_bars = sprites;
    Raw<int>(0x1C) = rows;
    m_table = (void *)list;
    for (int i = 0; i < *(int *)((char *)m_table + 8); i++) {
        CVec2 head;
        head.x = anchor->x;
        CVec2 pos;
        head.y = FeTextCharPos((CFeSpriteDef *)m_text, &pos, i)->y;
        CVec2 sz = *size;
        CVec2 cs;
        sz.y = FeTextCharSize((CFeSpriteDef *)m_text, &cs, i)->y;
        if (i == 0) {
            CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
            Raw<CFeSpriteSetup *>(0x1C) = panel;
            CVec2 zero(0.0f, 0.0f);
            panel->SetupPanelEx(&head, &zero, &sz, 0x1B, 0);    // anchor, pivot, size
        } else {
            CFeSpriteDef *s = g_feFade.m_texDict.Alloc(root, m_layer);
            m_bars[i - 1] = s;
            s = m_bars[i - 1];
            float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
            float inv = 1.0f / sz.x;
            float ky = k * 19.0f;
            float kx = k * 38.0f;
            CVec2 *invSize = &s->invSize;   // must be a pointer
            invSize->x = kx * inv * sz.y;
            invSize->y = ky * inv * sz.y;
            CVec2 pv(0.0f, 0.0f);
            s->pos = head - pv * sz;
            s->size = sz;
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            s->colour = white;
            s->draw = (PFN_FeSpriteDraw)DrawSplitBar;
        }
    }
    return true;
}

// FUNCTION: 0x000ed090 ?Prepare@CB3TableComponent@@QAE_N_NPBUCVec2@@11PBX0@Z
// Opens the table as a plain text, and with `panel` with one panel behind all of it (the size of the text sprite
// when `panelBox`, else `size`).
bool CB3TableComponent::Prepare(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *data, bool panelBox)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(data);
    CONV_STACK(panelBox);
    CVec2 pad(1.0f, 2.0f);                 // ONLY-MATCHING: never read
    m_active = true;
    m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    m_flags = 0;
    if (panel)
        m_flags = 1;
    if (panelBox)
        m_flags |= 2;
    Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_text = text;
    text->SetupAnchoredRect(data, anchor, &g_feFade.m_black, pivot, size);
    if (m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
        m_panel = (int)back;
        if (m_flags & 2)
            back->SetupPanelEx(anchor, pivot, &((CFeSpriteDef *)m_text)->size, 0x1F, 0);
        else
            back->SetupPanelEx(anchor, pivot, size, 0x1F, 0);
    }
    return true;
}

// FUNCTION: 0x000ed140 ?DoRelease@CB3TableComponent@@
// Slot 1, Release: closes the table: frees the text sprite and the panel, then the sprites that go by the bits of
// m_flags (4: the strip of the headings, 8: the bars), then the two arrows if there are any.
void CB3TableComponent::DoRelease()
{
    m_active = false;
    g_feFade.m_texDict.Free(m_layer + 1, m_text);
    m_text = 0;
    if (m_panel)
        g_feFade.m_texDict.Free(m_layer, (void *)m_panel);
    m_panel = 0;
    if (m_flags & 4) {
        if (Raw<void *>(0x14))
            g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x14));
        Raw<void *>(0x14) = 0;
    }
    unsigned flags = m_flags;
    if (flags & 8) {
        if (Raw<void *>(0x1C)) {
            g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x1C));
            for (int i = 0; i < ((int *)m_table)[2] - 1; i++) {
                if (m_bars[i])
                    g_feFade.m_texDict.Free(m_layer, m_bars[i]);
                m_bars[i] = 0;
            }
        } else {
            // must be an if / else
            int first;
            if (flags & 0x10)
                first = 0;
            else
                first = 1;
            for (int i = first; i < ((int *)m_table)[2]; i++) {
                if (m_bars[i])
                    g_feFade.m_texDict.Free(m_layer, m_bars[i]);
                m_bars[i] = 0;
            }
        }
    }
    if (g_feArrowsEnabled) {
        if (m_arrow0) {
            g_feFade.m_texDict.Free(m_layer + 1, m_arrow0);
            m_arrow0 = 0;
        }
        if (m_arrow1) {
            g_feFade.m_texDict.Free(m_layer + 1, m_arrow1);
            m_arrow1 = 0;
        }
        g_feArrowsEnabled = 0;
    }
}

// The picture inside a text (see fedraw.h CFeIconBox): a vehicle-image name, the
// frame index inside it and the placement.
struct CFeIconBoxData
{
    CgsID id;                           // +0x00 name of the image (CgsID text, trailing spaces cut)
    int   index;                        // +0x08 frame number, wraps over the image's frame count
    int   m_0c;
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};

// The point `pos + pivot * size`.
static __forceinline void PlaceAt(CVec2 &at, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size)
{
    CVec2 off = pivot * size;
    at = pos + off;
}

// Moves a sprite's rectangle by an icon transform.
static __forceinline void XformRect(CVec2 &pos, CVec2 &size, const CFeIconXform &xf)
{
    CVec2 scaledPos = pos * xf.scale;
    pos = scaledPos + xf.offset;
    CVec2 scaledSize = xf.scale * size;
    size = scaledSize;
}

// FUNCTION: 0x000ed280 ?DrawFeIconBox@@YAXPBUCVec2@@0HHPAUCFeIconBox@@@Z
// Draws one picture inside a text (a draw callback with the arguments of DrawFeIcon, 0x1C4320):
// looks the image up by name (falling back to COMPCAR1), places the sprite at pos + size * pivot and
// draws it transformed by `b` like DrawFeIcon. The helpers and the blocks must stay.
void DrawFeIconBox(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconBox *boxView)
{
    const CFeIconBoxData *box = (const CFeIconBoxData *)boxView;
    const CFeIconXform *xf = (const CFeIconXform *)b;
    CFeSprite spr;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    char name[13];                      // 12 characters and the terminator, as CgsIDToString writes them
    {
        CVec2 at;
        PlaceAt(at, *pos, box->pivot, *size);
        CgsIDToString(box->id, name);
        char *end = name + 11;
        while (*end == ' ' && end >= name)
            *end-- = 0;
        CTexture *tex = g_feTextures->Find(name);
        if (!tex)
            tex = g_feTextures->Find("COMPCAR1");
        int frame = box->index % *((unsigned char *)tex + 0x69);
        {
            CVec2 uv1(1.0f, 1.0f);
            CVec2 uv0(0.0f, 0.0f);
            spr.SetImage(&at, &box->pivot, &box->size, &g_feFade.m_white, tex, &uv0, &uv1, frame);
        }
    }
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    XformRect(out.pos, out.size, *xf);
    out.colour = Vec4Min(out.colour * xf->tint, white);
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, spr.m_20);
}

// A size / position pair, which must be 16-aligned.
struct __declspec(align(16)) SFeIconBounds
{
    CVec2 size;
    CVec2 pos;
};

// FUNCTION: 0x000ed530
// Draws a row of `row->count` small icons inside a text, from right to left.
// ONLY-MATCHING: the two pairs, of which `work.size` is never used, and `* one`, which changes nothing.
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    SFeIconBounds cur, work;
    work.pos = *pos;
    float one = 1.0f;
    const CVec2 &scale = row->scale;
    cur.size.x = (scale.x * one) * size->x;
    cur.size.y = scale.y * size->y;
    cur.pos = cur.size;
    CVec2 right(cur.pos.x + work.pos.x, work.pos.y + cur.pos.y);
    work.pos.x = row->scale.x * 18.0f;
    work.pos.y = row->scale.y * krRowIconHeight;
    cur.pos = work.pos;
    work.pos.x = right.x - cur.pos.x;
    work.pos.y = right.y - cur.pos.y;
    cur.pos = work.pos;
    cur.pos.x = cur.pos.x + 18.0f - 1.0f - row->spacing;
    cur.pos.y = cur.pos.y + 1.0f;
    for (int i = 0; i < row->count; i++) {
        DrawFeIcon(&cur.pos, size, a, b, row);
        cur.pos.x = cur.pos.x - row->spacing - krRowIconGap;
    }
}
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);        // 0x1C4A60

// FUNCTION: 0x000ed680
// The fixed size of one icon of a row (pairs with DrawFeIconRow 0xED530).
CVec2 SizeFeIconRow(void *text, CFeIconRow *row)
{
    return CVec2(18.0f, krRowIconHeight);
}

// FUNCTION: 0x000ed6a0
// The size stored in the record (pairs with the draw callback 0xED280).
CVec2 SizeFeIconBox(void *text, CFeIconBox *box)
{
    return CVec2(box->size.x, box->size.y);
}

// FUNCTION: 0x000ed6c0 ?FitToText@CB3TableComponent@@QAEXXZ
// Fits the table to its text after the text has changed: the panel takes the text sprite's rectangle
// (m_flags 2), or the bars (m_flags 8) are placed again, one behind each line.
// The locals of the loop and the way the products are split must stay.
void CB3TableComponent::FitToText()
{
    CONV_STACK_THIS();
    FeSpriteFunc_1C4A60((CFeSpriteDef *)m_text);
    unsigned flags = m_flags;
    if (flags & 1) {
        if (flags & 2) {
            CFeSpriteDef *text = (CFeSpriteDef *)m_text;
            CVec2 zero(0.0f, 0.0f);
            ((CFeSpriteSetup *)m_panel)->SetupPanelEx(&text->pos, &zero, &text->size, 0x1F, 0);
            return;
        }
        if (flags & 8) {
            int i;                          // must be an if / else
            if (flags & 0x10)
                i = 0;
            else
                i = 1;
            if (i < ((int *)m_table)[2]) {
                CVec2 pv(0.0f, 0.0f);
                CVec4 white;
                white.x = 1.0f;
                white.y = 1.0f;
                white.z = 1.0f;
                white.w = 1.0f;
                float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
                float kx = k * 38.0f;
                do {
                    float one = 1.0f;
                    float x = m_bars[i]->pos.x;
                    CVec2 at;
                    float y = FeTextCharPos((CFeSpriteDef *)m_text, &at, i)->y;
                    CVec2 sz = m_bars[i]->size;
                    CVec2 cs;
                    float h = FeTextCharSize((CFeSpriteDef *)m_text, &cs, i)->y;
                    CFeSpriteDef *spr = m_bars[i];
                    sz.y = h;
                    CVec2 anchor(x, y);
                    float inv = one / sz.x;
                    CVec2 *invSize = &spr->invSize;     // must be a pointer
                    float ix = inv * kx;
                    invSize->x = ix * h;
                    invSize->y = h * inv * (k * 19.0f);
                    ((CFeSprite *)spr)->Place(anchor, pv, sz, white, (PFN_FeSpriteFn)DrawSplitBar);
                    i++;
                } while (i < ((int *)m_table)[2]);
            }
        }
    }
}

// FUNCTION: 0x000ed8a0
// Shows which way the list can be scrolled: 0 = both arrows bright, 1 = only the upper one, 2 = only the lower one.
void CB3TableComponent::SetArrows(int which)
{
    CVec4 on;
    on.x = 1.0f;
    on.y = 1.0f;
    on.z = 1.0f;
    on.w = 1.0f;
    CVec4 dim;
    dim.x = 1.0f;
    dim.y = 1.0f;
    dim.z = 1.0f;
    dim.w = 0.5f;
    if (g_feArrowsEnabled) {
        switch (which) {
        case 0:
            m_arrow0->colour = on;
            m_arrow1->colour = on;
            break;
        case 1:
            m_arrow0->colour = on;
            m_arrow1->colour = dim;
            break;
        case 2:
            m_arrow0->colour = dim;
            m_arrow1->colour = on;
            break;
        }
    }
}
