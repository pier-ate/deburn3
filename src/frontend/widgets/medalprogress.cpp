// The panel "MEDALS AWARDED" of the PROGRESS screen. Over a picture stand three blocks, one for each region (US, Europe, Far
// East): a pile of medals before a dark field between two lines, and the number of medals won and of events ("12/36"). The
// menu beside it chooses what is counted (m_current): 0 all events, 1 the race events, 2 the crash events.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"         // CFeSprite
#include "frontend/medalprogress.h"
#include "frontend/barsprites.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "frontend/feicons.h"           // g_graphicsManager.m_font, CFeSpriteDef::SetupFontText
#include "frontend/febar.h"             // CFeBarSprite::Setup
#include "hud/takedownswidget.h"        // g_hudFontTextDraw
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
#include "core/vec2.h"
const float krMeterInset      = 11.0f;
const float krSettingsWidth   = 600.0f;
const UTF16 kSlashText[] = L"/"; // in front of the number of events
const float krMeterWidth      = 95.0f;
const float krMeterLineHeight = 2.0f;
const float krMeterDrop       = 8.0f;
const float krSettingsMargin  = 24.0f;
const float krTitleTextSize   = 26.0f;

const float krPanelX = krSettingsMargin * 10.0f;                        // 0x0057119C 240: left edge of the picture
const float krBoxY = krSettingsMargin * 4.0f;                           // 0x00571170 96: its upper edge
const float krSettingsExtentX = krMeterDrop * 46.0f;                    // 0x00571154 368: its width
const float krPanelRise = krSettingsMargin * 10.0f;                     // 0x00571130 240: its height
const float krValueMidX = krMeterWidth * 0.5f;                          // 0x00571174 47.5
const float krPanelPositionX = krSettingsExtentX * 0.5f + krPanelX;     // 0x00571194 424
const float krMeterBoxLastY = krBoxY + krPanelRise;                     // 0x00571160 336
const CVec4F kMeterEndColour(0.25882354f, 0.37254903f, 0.5568628f, 1.0f); // 0x00407D30 66, 95, 142
const CVec4F kMeterMiddleColour(0.36862746f, 0.53333336f, 0.7921569f, 1.0f); // 0x00407D40 94, 136, 202
const CVec4F kMeterShadowColour(0.0f, 0.0f, 0.0f, 0.6f);                // 0x00407D50
// Of each block: left and upper edge, 80 below that (no reader known), and left and upper edge of its pile of medals.
const float krBarStartX[3] = { krPanelX + 40.0f, krPanelX + 144.0f, krPanelX + 256.0f }; // 0x00571214 280 384 496
const float krMeterAnchorY[3] = { krBoxY + 64.0f, krBoxY + 48.0f, krBoxY + 59.2f }; // 0x00571220 160 144 155.2
const float krTextTopEdge[3] = { krMeterAnchorY[0] + 80.0f, krMeterAnchorY[1] + 80.0f, krMeterAnchorY[2] + 80.0f }; // 0x0057122C 240 224 235.2
const float krDeltaLeft[3] = { krBarStartX[0] + krValueMidX -krMeterInset * 3.0f, krValueMidX + krBarStartX[1] - krMeterInset * 3.0f, krValueMidX + krBarStartX[2] -krMeterInset * 3.0f }; // 0x00571208 294.5 398.5 510.5
const float krNumberLineY[3] = { krMeterAnchorY[0] + krMeterDrop, krMeterAnchorY[1] + krMeterDrop, krMeterAnchorY[2] + krMeterDrop }; // 0x005711FC 168 152 163.2
const float krRowLabelCharSize = krMeterDrop * 4.5f;                    // 0x00571164 36: height of the number of medals won
const CVec2 kTitleOrigin(krMenuPageRightEdge, 76.0f);                   // 0x00407D60 610

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants310(float r) { return r * krMeterInset + r * krSettingsWidth; }

struct CTexture;
#define g_feSettingsTexture IN_OBJECT(g_carSlots, 0x5e8, struct CTexture **)  // 0x00464600


#include "profile/calculateddata.h"
#include "game/savegame.h"              // PROFILEMEDAL_
#include "assets/idlist.h"              // REGION_

// The numbers of a cell; row = region, col = what is counted (see the top): events with a bronze medal (A), a silver one
// (B), a gold one (C), all events (D), and those without a medal (REST). The two nested switches must stay.
#define SEL_A(cell) (cell).byLevel[PROFILEMEDAL_BRONZE]
#define SEL_B(cell) (cell).byLevel[PROFILEMEDAL_SILVER]
#define SEL_C(cell) (cell).byLevel[PROFILEMEDAL_GOLD]
#define SEL_D(cell) (cell).total
#define SEL_REST(cell) ((cell).total - SEL_A(cell) - SEL_B(cell) - SEL_C(cell))
// `crash` must be passed by value (0xD2D50).
#define DEFINE_CELL_GETTER_ROW(NAME, SEL) \
static __forceinline int NAME##Row(const SRegionCount &race, SRegionCount crash, const SRegionCount &all, int col) \
{ \
    int count; \
    switch (col) { \
    case CB3ProgressComponent::MEDALS_RACE:  count = SEL(race); break; \
    case CB3ProgressComponent::MEDALS_CRASH: count = SEL(crash); break; \
    default:                                 count = SEL(all); break; \
    } \
    return count; \
} \
static __forceinline int NAME(int row, int col) \
{ \
    int count; \
    switch (row) { \
    case REGION_US: count = NAME##Row(g_calculatedData.m_medalsByKind[MEDALKIND_US_RACE], g_calculatedData.m_medalsByKind[MEDALKIND_US_CRASH], g_calculatedData.m_medals[REGION_US], col); break; \
    case REGION_EU: count = NAME##Row(g_calculatedData.m_medalsByKind[MEDALKIND_EU_RACE], g_calculatedData.m_medalsByKind[MEDALKIND_EU_CRASH], g_calculatedData.m_medals[REGION_EU], col); break; \
    case REGION_AS: count = NAME##Row(g_calculatedData.m_medalsByKind[MEDALKIND_AS_RACE], g_calculatedData.m_medalsByKind[MEDALKIND_AS_CRASH], g_calculatedData.m_medals[REGION_AS], col); break; \
    default: count = 0; break; \
    } \
    return count; \
}
DEFINE_CELL_GETTER_ROW(CellAm, SEL_A)
DEFINE_CELL_GETTER_ROW(CellBm, SEL_B)
DEFINE_CELL_GETTER_ROW(CellCm, SEL_C)
DEFINE_CELL_GETTER_ROW(CellDm, SEL_D)
DEFINE_CELL_GETTER_ROW(CellRestm, SEL_REST)


// Appends src to dst (WStrCat, inline) and returns the end of the text.
static __forceinline UTF16 *CatEnd(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
    return dst;
}

// Takes room for `units` characters from the memory for the screen's texts.
static __forceinline UTF16 *AllocText(int units)
{
    UTF16 *r = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += units;
    return r;
}

// Writes a number, with a minus sign in front if it is negative.
static __forceinline void WriteSigned(UTF16 *p, int v)
{
    if (v < 0) {
        *p++ = g_minusSign;
        v = -v;
    }
    IntToWStr(p, v, 1, 0);
}
// The same; Open needs the two statements in this order.
static __forceinline void WriteSignedN(UTF16 *p, int v)
{
    if (v < 0) {
        v = -v;
        *p++ = g_minusSign;
    }
    IntToWStr(p, v, 1, 0);
}

#include "core/vec4init.h"

// FUNCTION: 0x000d2c40
// Makes the picture behind the blocks and the title "MEDALS AWARDED" (text 0x9AB) above it.
void CB3ProgressComponent::BuildPanel()
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    CTexture *texture = g_feSettingsTexture;
    CFeSprite *panel = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer);
    m_panel = panel;
    {
    CVec2 size(krSettingsExtentX, krPanelRise);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(krPanelX, krBoxY);
    panel->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white, texture, &uv0, &uv1, 0);
    }
    CFeSprite *title = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 2);
    m_title = title;
    {
    CVec2 titlePivot(1.0f, 0.0f);
    title->SetText(&kTitleOrigin, &titlePivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, krTitleTextSize, 1.5f, g_textBank->strings[TEXT_MEDALS_AWARDED], FETEXT_OUTLINE | FETEXT_NARROW, 3.4028235e38f);
    }
}

// Must stay a wrapper: a direct call from LayoutMeters changes the registers of SetupMedalPile (0xFA4E0).
static __forceinline void MeterSetup(CFeSpriteSetup *pile, const CVec2 *anchor, const CVec2 *pivot, int gold, int silver,
                                     int bronze, int missing)
{
    pile->SetupMedalPile(anchor, pivot, gold, silver, bronze, missing);
}

// FUNCTION: 0x000d2d50
// Makes the pile of medals of each region: gold, silver, bronze and those still missing.
void CB3ProgressComponent::LayoutMeters()
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    int i = 0;                          // must stand before the pivot
    CVec2 pivot(0.0f, 0.0f);
    for (; i < 3; i++) {
        int gold = CellCm(i, m_current);
        int silver = CellBm(i, m_current);
        int bronze = CellAm(i, m_current);
        int missing = CellRestm(i, m_current);
        CFeSpriteSetup *pile = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 2);
        m_medalPiles[i] = (CFeSprite *)pile;
        CVec2 anchor(krDeltaLeft[i], krNumberLineY[i]);
        MeterSetup(pile, &anchor, &pivot, gold, silver, bronze, missing);
    }
}
extern CVec4F g_feBarOuterClear;  // 0x004A33F0 (all zero)

// FUNCTION: 0x000d3060
// Makes the block of each region: the medals, behind them a dark field between two thin lines, and below it the medals won
// (`label`) and the events (`value`). The two texts are set up twice: the second time side by side in the middle of the
// block, once their widths are known.
void CB3ProgressComponent::Layout()
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    LayoutMeters();
    CVec2 size1(krMeterWidth, krMeterLineHeight);
    CVec2 zero1(0.0f, 0.0f);
    CVec2 size2(krMeterWidth, krMeterLineHeight);
    CVec2 zero2(0.0f, 0.0f);
    CVec2 size3;
    size3.x = krMeterWidth;
    CVec2 zero3(0.0f, 0.0f);
    CVec2 pivot1(0.5f, 0.0f);
    CVec2 pivot2(0.5f, 0.0f);
    CVec2 pivot3(0.0f, 1.0f);
    CVec2 pivot4(0.0f, 1.0f);
    for (int row = 0; row < 3; row++) {
        // upper line, lower line, dark field, medals won, events
        m_topLines[row] = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_bottomLines[row] = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_darkFields[row] = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_medalsTexts[row] = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 2);
        m_eventsTexts[row] = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 2);
        CFeSprite *pile = m_medalPiles[row];
        float pileHeight = pile->size.y + pile->pos.y - pile->pos.y;
        float fieldHeight = pileHeight + 12.0f;
        fieldHeight += kThirty;
        {
            CVec2 pos(krBarStartX[row], krMeterAnchorY[row]);
            ((CFeBarSprite *)m_topLines[row])->Setup(&pos, &zero1, &size1, &kMeterMiddleColour, 0.0f, &kMeterEndColour);
        }
        {
            CVec2 pos(krBarStartX[row], krMeterAnchorY[row] + fieldHeight + krMeterLineHeight);
            ((CFeBarSprite *)m_bottomLines[row])->Setup(&pos, &zero2, &size2, &kMeterMiddleColour, 0.0f, &kMeterEndColour);
        }
        {
            size3.y = fieldHeight;
            CVec2 pos(krBarStartX[row], krMeterAnchorY[row] + krMeterLineHeight);
            ((CFeBarSprite *)m_darkFields[row])->Setup(&pos, &zero3, &size3, &kMeterShadowColour, 0.0f, &g_feBarOuterClear);
        }
        // `value` must stand before `label`.
        CFeSpriteDef *&value = (CFeSpriteDef *&)m_eventsTexts[row];
        CFeSpriteDef *&label = (CFeSpriteDef *&)m_medalsTexts[row];
        CFeSprite *&bar = m_bottomLines[row];
        {
            CFeSpriteDef *s = label;
            CVec2 pos(krValueMidX + krBarStartX[row], krMeterAnchorY[row] + pileHeight + 14.0f);
            s->SetupFontText(krRowLabelCharSize, g_graphicsManager.m_font, &pos, &pivot1, &g_frontEndShared.m_selected, m_medalsStrings[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;      // must go through a pointer
            *scale = inv;
        }
        {
            // At the end of the label, 0.4 of its height further right and down. The order of the statements must stay.
            CFeSpriteDef *l = label;
            CVec2 end;
            end.x = l->size.x + krValueMidX + krBarStartX[row];
            float indent = l->size.y * 0.4f;
            end.y = krMeterAnchorY[row] + pileHeight + 14.0f;
            CVec2 pos;
            pos = CVec2(indent + end.x, end.y + indent);
            CFeSpriteDef *s = value;
            s->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &pos, &pivot2, &g_frontEndShared.colour, m_eventsStrings[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;
            *scale = inv;
        }
        float left;                     // of both texts side by side
        {
            CFeSpriteDef *s = label;
            left = krValueMidX + krBarStartX[row] - (value->size.x + s->size.x + 6.0f) * 0.5f;
            CVec2 pos(left,bar->size.y + bar->pos.y - 4.0f);
            s->SetupFontText(krRowLabelCharSize, g_graphicsManager.m_font, &pos, &pivot3, &g_frontEndShared.m_selected, m_medalsStrings[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;
            *scale = inv;
        }
        {
            CVec2 pos(label->size.x + left + 3.0f, bar->size.y + bar->pos.y - 4.0f);
            CFeSpriteDef *s = value;
            s->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &pos, &pivot4, &g_frontEndShared.colour, m_eventsStrings[row * 3 + m_current], (PFN_FeSpriteDraw)g_hudFontTextDraw);
            CVec2 inv(2.0f / s->size.x, 2.0f / s->size.y);
            CVec2 *scale = (CVec2 *)&s->textScale;
            *scale = inv;
        }
    }
}

// FUNCTION: 0x000d3590 ?Open@CB3ProgressComponent@@
// Opens the panel with `currentEntry` (0 all, 1 race, 2 crash). Writes the texts for all three choices at once: the medals
// won, and "/" with the number of events.
bool CB3ProgressComponent::Open(int currentEntry)
{
    CONV_STACK_THIS();
    m_current = currentEntry;
    m_active = true;
    m_0B = false;
    UTF16 *text = AllocText(0x80);
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            int gold = CellCm(row, col);
            int silver = CellBm(row, col);
            int bronze = CellAm(row, col);
            WriteSignedN(text, bronze + silver + gold);
            m_medalsStrings[row * 3 + col] = text;
            text += WStrLen(text) + 1;
            WriteSignedN(CatEnd(text, kSlashText), CellDm(row, col));
            m_eventsStrings[row * 3 + col] = text;
            text += WStrLen(text) + 1;
        }
    }
    BuildPanel();
    Layout();
    return true;
}

// FUNCTION: 0x000d3860
// Takes the three blocks off the screen; the picture and the title stay.
void CB3ProgressComponent::FreeSprites()
{
    for (int row = 0; row < 3; row++) {
        if (m_darkFields[row]) {
            g_frontEndShared.m_spritePool.FreeInline(m_darkFields[row], m_layer + 1);
            m_darkFields[row] = 0;
        }
        if (m_topLines[row]) {
            g_frontEndShared.m_spritePool.FreeInline(m_topLines[row], m_layer + 1);
            m_topLines[row] = 0;
        }
        if (m_bottomLines[row]) {
            g_frontEndShared.m_spritePool.FreeInline(m_bottomLines[row], m_layer + 1);
            m_bottomLines[row] = 0;
        }
        if (m_medalPiles[row]) {
            g_frontEndShared.m_spritePool.FreeInline(m_medalPiles[row], m_layer + 2);
            m_medalPiles[row] = 0;
        }
        if (m_medalsTexts[row]) {
            g_frontEndShared.m_spritePool.FreeInline(m_medalsTexts[row], m_layer + 2);
            m_medalsTexts[row] = 0;
        }
        if (m_eventsTexts[row]) {
            g_frontEndShared.m_spritePool.FreeInline(m_eventsTexts[row], m_layer + 2);
            m_eventsTexts[row] = 0;
        }
    }
}

// FUNCTION: 0x000d3a80
void CB3ProgressComponent::Release()
{
    m_active = false;
    if (m_panel) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
        m_panel = 0;
    }
    if (m_title) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_title);
        m_title = 0;
    }
    FreeSprites();
}

// FUNCTION: 0x000d3ad0
// Changes what is counted (MEDALS_).
void CB3ProgressComponent::SetValue(int current)
{
    FreeSprites();
    m_current = current;
    Layout();
}

#include "core/startvalue.h"
#include "core/vec4init.h"
CVec4F g_feBarOuterClear(0.0f, 0.0f, 0.0f, 0.0f);           // 0x004A33F0
