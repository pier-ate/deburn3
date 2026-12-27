// CB3OnScreenKeyboardComponent (g_widgetMgr+0xF40): the on-screen keyboard for names, passwords and messages. Rows of
// character keys with special keys beside them (shift, caps lock, accents, symbols, done), and a line with the text.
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
#include "core/consts/highlightfade.h"
#include "frontend/onscreenkeyboard.h"
#include "frontend/femisc.h"
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fedraw.h"
#include "cg1/wstring.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "net/fesprites.h"
#include "frontend/fecommon.h"          // g_feTextureId
#include "frontend/feheap.h"
#include "core/textbank.h"             // g_textBank
#include "net/netsession_min.h"          // g_menuFlow.m_current
#include "audio/musicplayerdata.h"       // g_language
#include "frontend/online/boardinput.h"            // g_feFade.m_strings.m_next
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krCaretBlinkTime   = 0.5f;
const float krKeySize          = 29.0f;
const float krSmallKeyTextSize = 25.0f;
const float krKeyGap           = 4.0f;
const float krKeyGroupGap      = 9.0f;
const float krEntryMargin      = 5.0f;

const float krKeysAnchorX = krTilePixels * 3.0f;                        // 0x00570E28 48
const float krPanelStartY = krSmallKeyTextSize * 8.0f;                  // 0x00570E6C 200
const float krRaisedPanelY = krTilePixels * 12.0f;                      // 0x00570DE4 192
const float krInputKeysExtentX = krKeySize * 19.0f + 10.0f;             // 0x00570DF8 561
const float krKeysSizeY = krKeySize * 6.0f + 10.0f;                     // 0x00570E5C 184
const float krBarInsetX = krKeysAnchorX + krKeyGap;                     // 0x00570E08 52
const float krInputBarTopY = krPanelStartY + 7.0f;                      // 0x00570DFC 207
const float krRaisedBarBaseY = krRaisedPanelY + 7.0f;                   // 0x00570E14 199
const float krBarWidth = krTilePixels * 32.0f;                          // 0x00570DEC 512
const float krBarRise = krKeySize * 5.0f + krEntryMargin;               // 0x00570E58 150
const float krTextEndX = krBarWidth - 10.0f;                            // 0x00570E18 502

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants306(float r) { return r * krKeyGroupGap + r * krPopupWidth; }

void MeasureSpriteGrid(CFeSpriteDef *spr);        // 0x1C4A60 (sprites.cpp)

// These three must stay wrappers: direct calls change the registers of Prepare (0xCDAD0), MoveCursorRight (0xCFDE0) and
// MoveCursorLeft (0xCFCC0).
static __forceinline bool KbOpenPanel(CB3OnScreenKeyboardComponent *k, char arg)
{
    return k->Prepare(arg);
}
static __forceinline void KbCursorRight(CB3OnScreenKeyboardComponent *k)
{
    k->MoveCursorRight();
}
static __forceinline void KbCursorLeft(CB3OnScreenKeyboardComponent *k)
{
    k->MoveCursorLeft();
}

// FUNCTION: 0x000cdcb0
// Per-frame update while the screen is idle: blinks the cursor flag every half second, then
// rebuilds the shown text (masked with '*' when the widget hides its input) and redraws it.
// `arg` is really a float, the frame time.
void CB3OnScreenKeyboardComponent::UpdateFrame(int arg)
{
    if (g_feFade.m_phase == 5) {
        float dt = *(float *)&arg;
        float t = Raw<float>(0x20) + dt;
        Raw<float>(0x20) = t;
        if (t > krCaretBlinkTime) {
            Raw<bool>(0x1E) = !Raw<bool>(0x1E);
            t -= krCaretBlinkTime;
            Raw<float>(0x20) = t;
        }
        int n = (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1;
        if (n > 0) {
            WStrNCpy(Raw<UTF16 *>(0x30D8), Raw<UTF16 *>(0x30CC), n);
            if (Raw<bool>(0x1C)) {
                int i = 0;
                while (i < (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC))) {
                    Raw<UTF16 *>(0x30D8)[i] = '*';
                    i++;
                }
                Raw<UTF16 *>(0x30D8)[i] = 0;
            }
        } else {
            *Raw<UTF16 *>(0x30D8) = 0;
        }
        PlaceTextCursor();
    }
}

// FUNCTION: 0x000cdd80
// Slot 1: closes the keyboard: frees its two sprites. The flag 0x411C18 is false while the keyboard is open.
void CB3OnScreenKeyboardComponent::Release()
{
    m_active = false;
    if (m_panel)
        g_feFade.m_texDict.Free(m_layer, m_panel);
    if (m_tableSprite)
        g_feFade.m_texDict.Free(m_layer + 1, m_tableSprite);
    m_panel = 0;
    m_tableSprite = 0;
    g_keyboardClosed = true;
}

// FUNCTION: 0x000cddd0 ?Show@CB3OnScreenKeyboardComponent@@QAEX_NH@Z
// Shows the keyboard, with the cursor on Done and the keyboard's own button prompts, or hides it and puts the prompts
// back that were there before (saved at +0x3210). `pageArg` != 0 puts it a little higher on the screen.
void CB3OnScreenKeyboardComponent::Show(bool show, int pageArg)
{
    g_keyboardClosed = !show;
    if (show) {
        if (m_active)
            Release();
        KbOpenPanel(this, pageArg);
        if (g_feFade.m_screen == &g_screenMgr.m_onlineLobby) {
            Raw<void *>(0x35C) = 0;
            Raw<bool>(0x1FA1) = false;
        } else {
            Raw<void *>(0x35C) = (void *)DrawFeIcon;
            Raw<bool>(0x1FA1) = true;
        }
        MeasureSpriteGrid(m_tableSprite);
        CFeIdPair pageId = kFeKeyDone;
        m_page = pageId;
        HighlightKey(true, pageId);
        if (g_widgetMgr.m_prompts.m_active) {
            Raw<int>(0x3210) = g_widgetMgr.m_prompts.Raw<int>(0x10);
            Raw<int>(0x3214) = g_widgetMgr.m_prompts.Raw<int>(0x14);
            Raw<int>(0x3218) = g_widgetMgr.m_prompts.Raw<int>(0x18);
            if (g_widgetMgr.m_prompts.m_active) {
                CFeWidget *prompt = &g_widgetMgr.m_prompts;
                prompt->Release();
            }
            g_widgetMgr.m_prompts.Prepare(0x40000104, 0xF);
        } else {
            Raw<int>(0x3210) = 0;
            Raw<int>(0x3214) = 0;
            Raw<int>(0x3218) = 0;
            g_widgetMgr.m_prompts.Prepare(0x40000104, 0xF);
        }
    } else {
        HighlightKey(false, m_page);
        if (m_active)
            Release();
        if (g_feFade.m_phase == 5) {
            if (Raw<unsigned __int64>(0x3210) != 0 || Raw<int>(0x3218) != 0) {
                unsigned __int64 savedFlags = Raw<unsigned __int64>(0x3210);
                int savedStyle = Raw<int>(0x3218);
                if (g_widgetMgr.m_prompts.m_active) {
                    CFeWidget *prompt = &g_widgetMgr.m_prompts;
                    prompt->Release();
                }
                g_widgetMgr.m_prompts.Prepare(savedFlags, savedStyle);
            } else if (g_widgetMgr.m_prompts.m_active) {
                g_widgetMgr.m_prompts.Release();
            }
        }
    }
}

// FUNCTION: 0x000cd780
// Are the two vectors equal? Assembly in the original too: the compiler never emits `cmovne` (0xCD7B6).
extern inline __declspec(noinline) bool FeVec4Equal(const CVec4 &b, const CVec4 &a)
{
#if defined(_M_IX86)
    CVec4 d;
    d.v = _mm_sub_ps(b.v, a.v);
    const CVec4 *pd = &d;
    int one = 1;
    bool differs;
    __asm {
        mov     esi, pd
        xorps   xmm0, xmm0
        cmpneqps xmm0, [esi]
        movmskps eax, xmm0
        cmp     eax, 0
        cmovne  eax, one
        mov     differs, al
    }
    if (!differs)
        return true;
    return false;
#else
    __m128 d = _mm_sub_ps(b.v, a.v);
    return _mm_movemask_ps(_mm_cmpneq_ps(_mm_setzero_ps(), d)) == 0;
#endif
}

// FUNCTION: 0x000cd7d0
bool CFeIdPair::Is(CFeIdPair o) const
{   // `o` must be passed by value
    return type == o.type && index == o.index;
}

// The pictures on four of the keys: where they lie in their texture, in pixels, per language (0x407960), their sizes
// (0x407A00) and the sizes of the textures. Defined at the end of the file.
struct SFeGlyphUv { CVec2 min, max; };
extern CVec2 g_feGlyphOrigins[5][4];
extern CVec2 g_feGlyphSize[4];
extern CVec2 g_feAtlasSize[4];
SFeGlyphUv g_feGlyphUv[4];              // 0x570E80 the same as texture coordinates

// One glyph's UV rect: its pixel rect (x, y) + (w, h) over the atlas size. The corners must be copied as two pairs.
static __forceinline void GlyphUv(SFeGlyphUv &dst, float x, float y, float w, float h, float atlasW, float atlasH)
{
    SFeGlyphUv uv;
    float iw = 1.0f / atlasW;
    uv.min.x = iw * x;
    float ih = 1.0f / atlasH;
    uv.min.y = ih * y;
    uv.max.x = (w + x) * iw;
    uv.max.y = (h + y) * ih;
    dst.min = uv.min;
    dst.max = uv.max;
}

// FUNCTION: 0x000cd7f0 ?Func_CD7F0@CB3OnScreenKeyboardComponent@@QAE_NXZ
// Builds the keyboard glyph UV rects for the current language and carves the widget's text
// buffers (two 64-char strings and 5 x 15 short key labels) out of the front-end text heap.
// The last glyph must stay outside the loop.
bool CB3OnScreenKeyboardComponent::Func_CD7F0()
{
    const CVec2 *o;
    switch (g_language) {
    case 5 :
        o = g_feGlyphOrigins[2];
        break;
    case 11 :
        o = g_feGlyphOrigins[1];
        break;
    case 4 :
        o = g_feGlyphOrigins[3];
        break;
    case 6 :
        o = g_feGlyphOrigins[4];
        break;
    default :
        o = g_feGlyphOrigins[0];
        break;
    }
    for (int i = 0; i < 3; i++)
        GlyphUv(g_feGlyphUv[i], o[i].x, o[i].y, g_feGlyphSize[i].x, g_feGlyphSize[i].y, g_feAtlasSize[i].x, g_feAtlasSize[i].y);
    GlyphUv(g_feGlyphUv[3], o[3].x, o[3].y, g_feGlyphSize[3].x, g_feGlyphSize[3].y, g_feAtlasSize[3].x, g_feAtlasSize[3].y);
    UTF16 *p = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    Raw < UTF16 * > (0x30D4) = p;
    p = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    Raw < UTF16 * > (0x30D8) = p;
    {
        UTF16 **label = &Raw < UTF16 * > (0x30DC);
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 15; col++) {
                p = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 2;
                *label++ = p;
            }
        }
    }
    return true;
}

// FUNCTION: 0x000cdf80
void CB3OnScreenKeyboardComponent::SelectShift()
{
    PressKey(kFeKeyShift);
    if (m_page.type != 1 || m_page.index != 1)
        HighlightKey(false, kFeKeyShift);
}

// FUNCTION: 0x000cdfc0
void CB3OnScreenKeyboardComponent::SelectCapsLock()
{
    PressKey(kFeKeyCapsLock);
    if (m_page.type != 2 || m_page.index != 1)
        HighlightKey(false, kFeKeyCapsLock);
}

// FUNCTION: 0x000ce000
void CB3OnScreenKeyboardComponent::SelectSymbols()
{
    PressKey(kFeKeySymbols);
    if (m_page.type != 3 || m_page.index != 1)
        HighlightKey(false, kFeKeySymbols);
}

// FUNCTION: 0x000ce040
void CB3OnScreenKeyboardComponent::SelectAccents()
{
    PressKey(kFeKeyAccents);
    if (m_page.type != 4 || m_page.index != 1)
        HighlightKey(false, kFeKeyAccents);
}

// Shows (or hides) the key at (type, index): HighlightKey with the id put together from its two words.
static __forceinline void ShowAt(CB3OnScreenKeyboardComponent *k, bool on, int type, int index)
{
    CFeIdPair key;
    key.type = type;
    key.index = index;
    k->HighlightKey(on, key);
}

// FUNCTION: 0x000ce080 ?SelectNextLeft@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one key back along its row (m_page: type = row, index = key). In rows 3 and 4 a wide key covers
// several indices and is left in one step; row 2 has no key 0xB. All arms must share the call at the end.
void CB3OnScreenKeyboardComponent::SelectNextLeft()
{
    HighlightKey(false, m_page);
    if (m_page.type == 3 && m_page.index >= 9 && m_page.index < 12) {
        m_page.index = 8;
    } else if (m_page.type == 4 && m_page.index >= 8 && m_page.index < 12) {
        m_page.index = 7;
    } else if (m_page.type == 4 && m_page.index >= 2 && m_page.index < 8) {
        m_page.index = 1;
    } else {
        CFeIdPair *p = &m_page;         // must go through a pointer
        --m_page.index;
        if (p->type == 2 && p->index == 0xB)
            --m_page.index;
        if (m_page.index < 1)
            m_page.index = 0xE;
    }
    HighlightKey(true, m_page);
}

// FUNCTION: 0x000ce140 ?SelectNextRight@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one key forward along its row, the counterpart of SelectNextLeft.
void CB3OnScreenKeyboardComponent::SelectNextRight()
{
    HighlightKey(false, m_page);
    if (m_page.type == 3 && m_page.index >= 9 && m_page.index < 12) {
        m_page.index = 12;
    } else if (m_page.type == 4 && m_page.index >= 8 && m_page.index < 12) {
        m_page.index = 12;
    } else if (m_page.type == 4 && m_page.index >= 2 && m_page.index < 8) {
        m_page.index = 8;
    } else {
        CFeIdPair *p = &m_page;         // must go through a pointer
        m_page.index = (m_page.index + 1) % 15;
        if (p->type == 2 && p->index == 0xB)
            m_page.index = (m_page.index + 1) % 15;
        if (m_page.index == 0)
            m_page.index = 1;
    }
    HighlightKey(true, m_page);
}

// FUNCTION: 0x000ce200 ?SelectNextUp@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one row up (row 2 has no key 0xB), from the first to the fourth.
// The skip test must go through a pointer.
void CB3OnScreenKeyboardComponent::SelectNextUp()
{
    HighlightKey(false, m_page);
    m_page.type--;
    CFeIdPair *p = &m_page;
    if (p->type == 2 && p->index == 0xb)
        m_page.type--;
    if (m_page.type < 1)
        m_page.type = 4;
    HighlightKey(true, m_page);
}

// FUNCTION: 0x000ce250 ?SelectNextDown@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one row down, from the fourth to the first. The skip test must go through a pointer.
void CB3OnScreenKeyboardComponent::SelectNextDown()
{
    HighlightKey(false, m_page);
    m_page.type = (m_page.type + 1) % 5;
    CFeIdPair *p = &m_page;
    if (p->type == 2 && p->index == 0xb)
        m_page.type = (m_page.type + 1) % 5;
    if (m_page.type == 0)
        m_page.type = 1;
    HighlightKey(true, m_page);
}

// FUNCTION: 0x000d0020
// Convert a UTF-8 string to UTF-16 (64 characters at most) and set it as the text.
void CB3OnScreenKeyboardComponent::SetTextUtf8(const char *text, bool flag)
{
    UTF16 buf[64];
    Utf8ToUnicode(text, buf, 64);
    SetText(buf, flag);
}

// WStrNCpy (0x1B2E20), inline.
static __forceinline UTF16 *CopyText(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

// FUNCTION: 0x000d0060 ?SetText@CB3OnScreenKeyboardComponent@@QAEXPBG_N@Z
// Sets the text of the entry (63 characters at most) and moves the cursor to its end, or to the length limit. With `flag`
// the cursor stays, and the first key pressed replaces the whole text (+0x1D).
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CopyText(Raw<UTF16 *>(0x30D4), text, 64);
    Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4) + WStrLen(Raw<UTF16 *>(0x30D4));
    for (;;) {
        if (Raw<int>(0x0C) == WStrLen(Raw<UTF16 *>(0x30D4)))
            break;
        if (Raw<int>(0x0C) < Raw<int>(0x320C)) {
            if (flag) {
                Raw<bool>(0x1D) = flag;
                return;
            }
            KbCursorRight(this);
            continue;
        }
        Raw<bool>(0x1D) = flag;
        return;
    }
    Raw<bool>(0x1D) = flag;
}

// FUNCTION: 0x000d0120
// Sets which characters may be typed: the id of a text that holds them all. The other keys turn grey.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int value)
{
    m_allowedTextId = value;
    SetupKeys(m_capsLock ^ m_shift, m_symbols, m_accents);
}

// FUNCTION: 0x000cf640 ?FeDrawScaledText@@
// Lays the text out at pos + scale * pivot (SetupText), then calls the sprite's draw callback with a rectangle
// whose position, size and colour have the style's offset/scale/colour applied (colour clamped to 1).
void FeDrawScaledText(const CVec2 *pos, const SFeTextStyle *style, const CVec2 *scale, const SFeScaledText *text)
{
    CVec4 maxColour;
    maxColour.x = 1.0f;
    maxColour.y = 1.0f;
    maxColour.z = 1.0f;
    maxColour.w = 1.0f;
    CFeSpriteDef sprite;
    const CVec2 *pivot = &text->pivot;
    CVec2 anchor = *pos + *scale * *pivot;
    sprite.SetupText(&anchor, pivot, &text->size, 1, 0.0f);
    SFeIconRect rect;
    rect.pos = sprite.pos;
    rect.size = sprite.size;
    rect.colour = sprite.colour;
    rect.pos = style->offset + style->scale * rect.pos;
    rect.size = rect.size * style->scale;
    CVec4 tinted = rect.colour * style->colour;
    rect.colour = Vec4Min(tinted, maxColour);
    ((void (*)(SFeIconRect *, void *))sprite.draw)(&rect, (char *)&sprite + 0x20);
}

#include "core/vec4init.h"
extern CVec4F g_textCellColour;              // 0x004A33A0 (the "text cell" marker colour)
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);  // 0x1C7C90

// FUNCTION: 0x000cf820
// Draw callback of a key with an arrow: draws the key, then the small triangle on it.
void FeDrawArrowCell(const CVec2 *pos, const CVec2 *size, int unused, const CFeIconXform *xf,
                     const CFeArrowCell *cell)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    if (!cell->visible)
        return;
    if (FeVec4Equal(cell->colour, g_textCellColour))
        FeDrawScaledText(pos, (const SFeTextStyle *)xf, size, (const SFeScaledText *)cell);
    else
        DrawFeIconAnchored(xf, (const CFeImageBox *)cell, pos, size);
    SFeIconRect rect;
    rect.pos = xf->offset + *pos * xf->scale;
    rect.colour = Vec4Min(cell->tint * xf->tint, one);
    {
        CVec2 tip = rect.pos;
        tip += cell->arrowScale * cell->size;
        CVec2 pts[3];
        bool right = cell->pointsRight;
        if (right) {                    // both arms must set the three points
            pts[2] = pts[1] = pts[0] = tip;
            pts[0].x -= 4.0f;
            pts[1].x += 4.0f;
            pts[1].y -= 8.0f;
            pts[2].x += 4.0f;
            pts[2].y += 8.0f;
        } else {
            pts[2] = pts[1] = pts[0] = tip;
            pts[0].x += 4.0f;
            pts[1].x -= 4.0f;
            pts[1].y -= 8.0f;
            pts[2].x -= 4.0f;
            pts[2].y += 8.0f;
        }
        CVec2 zero(0.0f, 0.0f);
        Draw2DStrip(&rect.colour, &zero, pts, 3);
    }
}

// The entry text from the cursor on (text +0x30D4, cursor +0x0C).
static __forceinline UTF16 *KeyboardCursorText(CB3OnScreenKeyboardComponent *k)
{
    return k->Raw<UTF16 *>(0x30D4) + k->Raw<int>(0x0C);
}

// FUNCTION: 0x000cfa90 ?AddCharToString@CB3OnScreenKeyboardComponent@@QAEXG@Z
// One key press of the text entry: a fresh entry (flag +0x1D) is cleared by any key but
// Enter; Enter (10) reports the event and empties the text, Backspace (8) deletes the character
// before the cursor, a printable key is inserted at the cursor while there is room.
void CB3OnScreenKeyboardComponent::AddCharToString(unsigned short key)
{
    UTF16 buf[64];
    if (Raw<bool>(0x1D)) {
        if (key != 10) {
            Raw<bool>(0x1D) = false;
            memset(Raw<UTF16 *>(0x30D4), 0, 0x40);
            Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
            Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
            Raw<int>(0x0C) = 0;
        }
    }
    switch (key) {
    case 7:
    case 9:
    case 11:
    case 12:
    case 13:
        return;
    case 10:
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x1B, 0);
        Raw<int>(0x0C) = *Raw<UTF16 *>(0x30D4) = 0;
        Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
        Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
        return;
    case 8: {
        if (Raw<int>(0x0C) <= 0)
            return;
        UTF16 *end = WStrNCpy(buf, Raw<UTF16 *>(0x30D4), Raw<int>(0x0C));
        WStrNCat(end, Raw<int>(0x320C), &Raw<UTF16 *>(0x30D4)[Raw<int>(0x0C)]);
        WStrNCpy(Raw<UTF16 *>(0x30D4), buf, Raw<int>(0x320C));
        --Raw<UTF16 *>(0x30D0);
        KbCursorLeft(this);
        Raw<bool>(0x1E) = true;
        Raw<float>(0x20) = 0.0f;
        return;
    }
    default: {
        if (WStrLen(Raw<UTF16 *>(0x30D4)) >= Raw<int>(0x320C) - 1)
            return;
        UTF16 *end = WStrNCpy(buf, Raw<UTF16 *>(0x30D4), Raw<int>(0x0C) + 1);
        while (*end != 0)
            end++;
        *end++ = key;
        *end = 0;
        WStrNCat(end, Raw<int>(0x320C), &Raw<UTF16 *>(0x30D4)[Raw<int>(0x0C)]);
        WStrNCpy(Raw<UTF16 *>(0x30D4), buf, Raw<int>(0x320C));
        Raw<UTF16 *>(0x30D0) += 1;
        KbCursorRight(this);
        return;
    }
    }
}

// FUNCTION: 0x000cfde0 ?MoveCursorRight@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one character to the right (scrolling the window on by up to ten when the
// cursor sat at its end), then shortens the start of the window until the line fits the limit.
// The loop must use the pointer `w`.
struct SKeyboardTextWindow
{
    char   pad[0x30CC];
    UTF16 *windowStart;                 // +0x30CC first visible character
    UTF16 *windowEnd;                   // +0x30D0 last visible character
    UTF16 *text;                        // +0x30D4
};
void CB3OnScreenKeyboardComponent::MoveCursorRight()
{
    UTF16 buf[64];
    UTF16 *start = Raw<UTF16 *>(0x30D4);
    int len = WStrLen(Raw<UTF16 *>(0x30D4));
    int n = Raw<int>(0x0C);
    if (n >= len)
        return;
    int next = n + 1;
    Raw<int>(0x0C) = next;
    if (start + next - 1 == Raw<UTF16 *>(0x30D0)) {
        if (next < WStrLen(Raw<UTF16 *>(0x30D4)) - 11)
            Raw<UTF16 *>(0x30D0) = start + next + 10;
        else
            Raw<UTF16 *>(0x30D0) = start + WStrLen(Raw<UTF16 *>(0x30D4));
    }
    if (*Raw<UTF16 *>(0x30CC) == 0)
        return;
    WStrNCpy(buf, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
    float limit = krTextEndX - krEntryMargin;
    float width = HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f;
    SKeyboardTextWindow *w = (SKeyboardTextWindow *)this;
    while (width > limit) {
        w->windowStart++;
        if (w->windowEnd == w->windowStart)
            break;
        CopyText(buf, w->windowStart, (int)(w->windowEnd - w->windowStart) + 1);
        width = HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f;
    }
}

// FUNCTION: 0x000cfcc0
// Moves the cursor one character to the left, scrolls the visible window back (by up to ten) when the
// cursor sat at its start, then trims the window end until the text fits the field width.
void CB3OnScreenKeyboardComponent::MoveCursorLeft()
{
    UTF16 visibleText[64];
    int length = Raw<int>(0x0C);
    if (length == 0)
        return;
    UTF16 *textStart = Raw<UTF16 *>(0x30D4);
    length--;
    UTF16 *windowStart = Raw<UTF16 *>(0x30CC);
    Raw<int>(0x0C) = length;
    if (textStart + length + 1 == windowStart) {
        if (length > 10)
            Raw<UTF16 *>(0x30CC) = textStart + length - 10;
        else
            Raw<UTF16 *>(0x30CC) = textStart;
    }
    if (*Raw<UTF16 *>(0x30CC) == 0)
        return;
    WStrNCpy(visibleText, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
    float maxWidth = krTextEndX - krEntryMargin;
    float textWidth = HudFontTextWidth(g_graphicsManager.m_fontSmall, visibleText) * 29.0f;
    while (textWidth > maxWidth) {
        Raw<UTF16 *>(0x30D0)--;
        if (Raw<UTF16 *>(0x30D0) == Raw<UTF16 *>(0x30CC))
            break;
        CopyText(visibleText, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
        textWidth = HudFontTextWidth(g_graphicsManager.m_fontSmall, visibleText) * 29.0f;
    }
}

// FUNCTION: 0x000cff40 ?PlaceTextCursor@CB3OnScreenKeyboardComponent@@QAEXXZ
// Places the text cursor behind the shown text up to it (width, -2), or at (-1, -1) in the dark half of its blinking.
void CB3OnScreenKeyboardComponent::PlaceTextCursor()
{
    UTF16 buf[64];
    CopyText(buf, Raw<UTF16 *>(0x30D8), Raw<int>(0x0C) - (int)(Raw<UTF16 *>(0x30CC) - Raw<UTF16 *>(0x30D4)) + 1);
    float width = buf[0] != 0 ? HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f : 0.0f;
    CVec2 pos(width, -2.0f);
    Raw<CVec2>(0x6D8) = pos;
    if (!Raw<bool>(0x1E)) {
        CVec2 none(-1.0f, -1.0f);
        Raw<CVec2>(0x6D8) = none;
    }
}

// FUNCTION: 0x000cdad0 ?Prepare@CB3OnScreenKeyboardComponent@@QAE_ND@Z
// Opens the keyboard: a panel of 561 x 184 at (48, 200), or a little higher with `arg`, and on it the table of the keys;
// then empties the text and builds the keys.
bool CB3OnScreenKeyboardComponent::Prepare(char arg)
{
    float y = krPanelStartY;
    int root = g_feFade.m_texDict.m_textureId;
    m_active = true;
    m_0B = false;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
    m_panel = panel;
    if (arg)
        y = krRaisedPanelY;
    {
        CVec2 size(krInputKeysExtentX, krKeysSizeY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krKeysAnchorX, y);
        panel->SetupPanelEx(&anchor, &pivot, &size, 0x11F, 0);
    }
    CFeSpriteDef *bar = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_tableSprite = bar;
    {
        float y = krInputBarTopY;
        if (arg)
            y = krRaisedBarBaseY;
        CVec4 colour;
        CVec2 anchor, size, pivot;
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f;
        size.x = krBarWidth;
        size.y = krBarRise;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = krBarInsetX;
        anchor.y = y;
        bar->SetupAnchoredRect(&Raw<char>(0x28), &anchor, &colour, &pivot, &size);
    }
    UTF16 *text = Raw<UTF16 *>(0x30D4);
    Raw<bool>(0x1E) = true;
    m_allowedTextId = 0x27E;                     // ONLY-MATCHING: it is set again below
    Raw<float>(0x20) = 0.0f;
    m_shift = false;
    m_capsLock = false;
    m_symbols = false;
    m_accents = false;
    Raw<bool>(0x1C) = false;
    Raw<bool>(0x1D) = false;
    Raw<int>(0x320C) = 0x40;
    m_allowedTextId = 0x27E;
    Raw<int>(0x0C) = 0;
    memset(text, 0, 0x40);
    Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
    Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
    for (int i = 0; i < 0x4B; i++)
        (&Raw<char>(0x3080))[i] = 1;
    SetupTable();
    SetupKeys(m_capsLock ^ m_shift, m_symbols, m_accents);
    return true;
}

// Is `c` one of the characters of the NUL-terminated `row`?
static __forceinline bool FeRowHasChar(const UTF16 *row, UTF16 c)
{
    for (; *row; row++)
        if (*row == c)
            return true;
    return false;
}

// FUNCTION: 0x000ced80 ?SetupKeys@CB3OnScreenKeyboardComponent@@QAEXE_N0@Z
// Puts the characters on the keys: letters, capitals, symbols or accents, from one text of the language that holds them
// all, and the punctuation on the right. A key that may not be typed (m_allowedTextId) is grey (0.25). The symbols and accents
// keys say "Alphabet" while their set is shown.
void CB3OnScreenKeyboardComponent::SetupKeys(unsigned char shifted, bool symbols, bool accents)
{
    int layoutRow = 0x27e;
    if (m_allowedTextId == 0x282)
        layoutRow = 0x27f;
    int charIdx;
    if (symbols)
        charIdx = 0x34;
    else if (accents)
        charIdx = (shifted ? 0x1a : 0) + 0x4e;
    else
        charIdx = shifted ? 0x1a : 0;
    for (int keyRow = 1; keyRow < 4; keyRow++) {
        int keyCount = (keyRow == 1) ? 0xc : (keyRow == 2) ? 0xb : 9;
        for (int col = 2; col < keyCount; col++, charIdx++) {
            UTF16 **caption = &Raw<UTF16 *>(0x30E4 + keyRow * 0x3C + (col - 2) * 4);
            **caption = g_textBank->strings[layoutRow][charIdx];
            (*caption)[1] = 0;
            bool *enabled = &Raw<bool>(0x3080 + keyRow * 0xF + col);
            float *alpha = &Raw<float>(0x71C + keyRow * 0x870 + (col - 2) * 0x90);
            if (FeRowHasChar(g_textBank->strings[m_allowedTextId], **caption)) {
                *enabled = true;
                *alpha = 1.0f;
            } else {
                *enabled = false;
                *alpha = 0.25f;
            }
        }
    }
    int sideIdx = 0x82;
    for (int keyRow = 1; keyRow < 4; keyRow++) {
        for (int col = 12; col < 15; col++, sideIdx++) {
            UTF16 **caption = &Raw<UTF16 *>(0x30E4 + keyRow * 0x3C + (col - 2) * 4);
            **caption = g_textBank->strings[layoutRow][sideIdx];
            (*caption)[1] = 0;
            bool *enabled = &Raw<bool>(0x3080 + keyRow * 0xF + col);
            float *alpha = &Raw<float>(0x71C + keyRow * 0x870 + (col - 2) * 0x90);
            if (FeRowHasChar(g_textBank->strings[m_allowedTextId], **caption)) {
                *enabled = true;
                *alpha = 1.0f;
            } else {
                *enabled = false;
                *alpha = 0.25f;
            }
        }
    }
    *Raw<UTF16 *>(0x3200) = g_textBank->strings[layoutRow][sideIdx];
    Raw<UTF16 *>(0x3200)[1] = 0;
    if (FeRowHasChar(g_textBank->strings[m_allowedTextId], *Raw<UTF16 *>(0x3200))) {
        Raw<bool>(0x30C9) = true;
        Raw<float>(0x2F0C) = 1.0f;
    } else {
        Raw<bool>(0x30C9) = false;
        Raw<float>(0x2F0C) = 0.25f;
    }
    if (symbols)
        Raw<const UTF16 *>(0x1FF8) = g_textBank->strings[0x276];
    else
        Raw<const UTF16 *>(0x1FF8) = g_textBank->strings[0x278];
    if (accents)
        Raw<const UTF16 *>(0x2868) = g_textBank->strings[0x276];
    else
        Raw<const UTF16 *>(0x2868) = g_textBank->strings[0x277];
}

// After a typed key: shift (m_shift) goes off again, unless the symbols are shown (m_symbols).
static __forceinline void DropOneShotShift(CB3OnScreenKeyboardComponent *kb)
{
    if (!kb->m_symbols) {
        if (kb->m_shift) {
            kb->m_shift = false;
            kb->HighlightKey(false, kFeKeyShift);
        }
    }
}

// The keys show their shifted characters: shift and caps lock cancel each other.
static __forceinline unsigned char KbShifted(const CB3OnScreenKeyboardComponent *kb)
{
    return kb->m_shift ^ kb->m_capsLock;
}

// The shift key's new state. Must be an int from two returns.
static __forceinline int Toggled(bool on)
{
    if (on)
        return 0;
    return 1;
}

// FUNCTION: 0x000cf2e0 ?PressKey@CB3OnScreenKeyboardComponent@@QAEXUCFeIdPair@@@Z
// The key `page` (type = row, index = key) was pressed. Shift, caps lock, symbols and accents switch their state, the
// two arrows move the cursor, any other key types its character (AddCharToString). The characters on the keys are set again
// when a state changed, and the key is lit. `page` must be one pair passed by value.
void CB3OnScreenKeyboardComponent::PressKey(CFeIdPair page)
{
    unsigned char shiftState = KbShifted(this);
    bool altState = m_symbols;
    bool symState = m_accents;
    if (Raw<bool>(0x3080 + page.type * 15 + page.index) == false)
        return;
    if (page.type == 1 && page.index == 1) {
        m_shift = Toggled(m_shift);
    } else if (page.type == 2 && page.index == 1) {
        m_capsLock = !m_capsLock;
    } else if (page.type == 3 && page.index == 1) {
        m_symbols = !altState;
        m_accents = false;
    } else if (page.Is(kFeKeyAccents)) {
        m_accents = !symState;
        m_symbols = false;
    } else if (page.Is(kFeKeyLeft)) {
        if (Raw<int>(0x0C) > 0) {
            KbCursorLeft(this);
            Raw<bool>(0x1E) = true;
            Raw<float>(0x20) = 0.0f;
        }
    } else if (page.Is(kFeKeyRight)) {
        if (Raw<int>(0x0C) < WStrLen(Raw<UTF16 *>(0x30D4))) {
            KbCursorRight(this);
            Raw<bool>(0x1E) = true;
            Raw<float>(0x20) = 0.0f;
        }
    } else {
        // First the key is typed, then the shift goes off; each arm must do both.
        if (page.type == 3 && page.index >= 9 && page.index < 12) {
            AddCharToString(8);
            DropOneShotShift(this);
        } else if (page.type == 4 && page.index >= 2 && page.index < 8) {
            AddCharToString(0x20);
            DropOneShotShift(this);
        } else if (page.type == 4 && page.index >= 8 && page.index < 12) {
            AddCharToString(0xA);
            DropOneShotShift(this);
        } else {
            AddCharToString(*Raw<UTF16 *>(0x30DC + (page.type * 15 + page.index) * 4));
            DropOneShotShift(this);
        }
    }
    if (shiftState != KbShifted(this) || altState != m_symbols || symState != m_accents)
        SetupKeys(KbShifted(this), m_symbols, m_accents);
    ShowAt(this, true, page.type, page.index);
}

#include "frontend/fetextrecord.h"
#include "frontend/fesprite.h"                  // g_feTextures
#include "track/texdict.h"

// The table of the keys (this+0x28, given to SetupAnchoredRect): 5 rows x 15 columns of cells, each with a draw
// callback, a measure callback and its data.
struct SFeKbMetric { float offset, extent; bool flexible; };
struct SFeKbCell
{
    void *draw;                                 // +0x00 (pos, size, arg, xf, data)
    void (*measure)(CVec2 *out, int arg, void *data);   // +0x04
    void *data;                                 // +0x08
};
struct SFeKbGrid
{
    CVec2        maxSize;                       // +0x00 (-1 = unlimited)
    int          rows, cols;                    // +0x08
    SFeKbMetric *rowv;                          // +0x10
    SFeKbMetric *colv;                          // +0x14
    SFeKbCell   *cells;                         // +0x18
    int          arg;                           // +0x1C
};
// One key cell (0x90 bytes at this+0x5D0 + index * 0x90): the key's text record, its background
// box (CFeImageBox; a zero colour = text only), the text offset, an optional second string (the
// '|' cursor) offset, a fixed-size flag and the enabled flag.
struct SFeKeyCell
{
    CFeTextRecord text;                         // +0x00 (+0x20 colour, +0x30 pivot, +0x40 height, +0x44 font, +0x48 string)
    CFeImageBox   box;                          // +0x50 (+0x68 size)
    CVec2         offset;                       // +0x70
    CVec2         cursorOffset;                 // +0x78 (-1 = no cursor)
    bool          fixedSize;                    // +0x80 measure as (0, size.y) / draw with box.size
    bool          enabled;                      // +0x81
    char          m_82[0x90 - 0x82];
};
typedef char CheckSize_SFeKeyCell[sizeof(SFeKeyCell) == 0x90 ? 1 : -1];

struct CFeStyledCell;
// 0x1C3750 (render2d/sprites): draws a styled cell's text fitted to limit->x.
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);

#include "core/vec4init.h"
extern SVec4Init g_feKeyHighlightData;  // 0x00407930 (the selected key's background: 100,18,26)
#define g_feKeyHighlight ((CVec4 &)g_feKeyHighlightData)
extern SVec4Init g_feKbIconColourData;  // 0x00407950 (white)
#define g_feKbIconColour ((CVec4 &)g_feKbIconColourData)
#include "core/vec2init.h"
extern SVec2Init g_feKbIconSizeData[];  // 0x00407A40 (21x23.8, 21x23.8, 21x21, 21x21)
#define g_feKbIconSize ((CVec2 *)g_feKbIconSizeData)

static __forceinline SFeKeyCell &KeyCell(CB3OnScreenKeyboardComponent *w, int i)
{
    return ((SFeKeyCell *)((char *)w + 0x5D0))[i];
}

// FUNCTION: 0x000cfc70
// Measure callback of a key cell: its box size (width 0 for the fixed-size cells).
void FeKeyCellMeasure(CVec2 *out, int arg, void *data)
{
    SFeKeyCell *cell = (SFeKeyCell *)data;
    if (cell->fixedSize)
        *out = CVec2(0.0f, cell->box.size.y);
    else
        *out = cell->box.size;
}

// FUNCTION: 0x000cf510
// Draw callback of a key cell: the background box (or, for a text-only cell, the scaled text
// record), then the key's label and the blinking cursor string.
// FeVec4Equal (0xCD780) must stay `extern inline`, and the order of its parameters and of DrawFeIconAnchored's
// (0x1C4510) must stay.
void FeKeyCellDraw(CVec2 *pos, CVec2 *size, int arg, CFeIconXform *xf, void *data)
{
    SFeKeyCell *cell = (SFeKeyCell *)data;
    if (!cell->enabled)
        return;
    CFeImageBox *box = &cell->box;
    if (FeVec4Equal(box->colour, g_textCellColour))
        FeDrawScaledText(pos, (const SFeTextStyle *)xf, size, (const SFeScaledText *)&cell->box);
    else
        DrawFeIconAnchored(xf, box, pos, size);
    CVec2 p = *pos;
    p.x = cell->offset.x + p.x;
    p.y = cell->offset.y + p.y;
    if (cell->fixedSize)
        DrawFeCellFitB(&p, &cell->box.size, (unsigned short *)arg, xf, (CFeStyledCell *)cell);
    else
        DrawFeCellFitB(&p, size, (unsigned short *)arg, xf, (CFeStyledCell *)cell);
    float cx = cell->cursorOffset.x;
    if (cx != -1.0f) {
        p.x = cx + p.x;
        p.y = cell->cursorOffset.y + p.y;
        CFeTextRecord rec;
        rec = cell->text;
        UTF16 cursor[2];
        rec.m_text = (const char *)cursor;
        Utf8ToUnicode("|", cursor, 2);                  // 0x003AC6C8
        DrawFeCellFitB(&p, size, (unsigned short *)arg, xf, (CFeStyledCell *)&rec);
    }
}

// FUNCTION: 0x000cf0d0 ?HighlightKey@CB3OnScreenKeyboardComponent@@QAEX_NUCFeIdPair@@@Z
// Highlights (highlight) or un-highlights the key at key.type / key.index (row, column): the key's background takes the
// selected colour and its text the selected text colour. The wide keys map to their first cell; the
// arrows (4,12)/(4,14) have their own cells; Shift/Caps Lock keep a faint highlight while latched
// (m_shift/m_capsLock); keys that are greyed out (flag table +0x3080) keep a quarter alpha.
void CB3OnScreenKeyboardComponent::HighlightKey(bool highlight, CFeIdPair key)
{
    // the pair's fields must be used in place, without local copies
    CONV_STACK(key);
    if (key.type == 3) {
        if (key.index >= 9 && key.index < 12)
            key.index = 9;
    } else if (key.type == 4) {
        if (key.index >= 8 && key.index < 12)
            key.index = 8;
        else if (key.index >= 2 && key.index < 8)
            key.index = 2;
    }
    if (highlight) {
        if (key.type == 4 && key.index == 12) {
            Raw<CFeArrowCell>(0x3000).colour = g_feKeyHighlight;
            Raw<CFeArrowCell>(0x3000).tint = g_feFade.m_selected;
        } else if (key.type == 4 && key.index == 14) {
            Raw<CFeArrowCell>(0x3040).colour = g_feKeyHighlight;
            Raw<CFeArrowCell>(0x3040).tint = g_feFade.m_selected;
        } else {
            KeyCell(this, key.type * 15 + key.index).box.colour = g_feKeyHighlight;
            KeyCell(this, key.type * 15 + key.index).text.m_colour = g_feFade.m_selected;
        }
    } else if (key.type == 1 && key.index == 1 && m_shift) {
        KeyCell(this, 16).box.colour = g_feKeyHighlight;
        KeyCell(this, 16).box.colour.w = 0.25f;
        KeyCell(this, 16).text.m_colour = g_feFade.m_selected;
        KeyCell(this, 16).text.m_colour.w = 0.5f;
    } else if (key.type == 2 && key.index == 1 && m_capsLock) {
        KeyCell(this, 31).box.colour = g_feKeyHighlight;
        KeyCell(this, 31).box.colour.w = 0.25f;
        KeyCell(this, 31).text.m_colour = g_feFade.m_selected;
        KeyCell(this, 31).text.m_colour.w = 0.5f;
    } else if (key.type == 4 && key.index == 12) {
        Raw<CFeArrowCell>(0x3000).colour = g_textCellColour;
        Raw<CFeArrowCell>(0x3000).tint = g_feFade.colour;
    } else if (key.type == 4 && key.index == 14) {
        Raw<CFeArrowCell>(0x3040).colour = g_textCellColour;
        Raw<CFeArrowCell>(0x3040).tint = g_feFade.colour;
    } else {
        KeyCell(this, key.type * 15 + key.index).box.colour = g_textCellColour;
        KeyCell(this, key.type * 15 + key.index).text.m_colour = g_feFade.colour;
    }
    if (!Raw<char>(0x3080 + key.type * 15 + key.index))
        KeyCell(this, key.type * 15 + key.index).text.m_colour.w = 0.25f;
}

// The keyboard's arrays. SetupTable must use them as members, not through Raw<T>().
struct SKbLayout
{
    char         m_00[0x28];
    SFeKbGrid    grid;                          // +0x28
    char         m_48[0x50 - 0x48];
    SFeKbMetric  rows[5];                       // +0x50
    SFeKbMetric  cols[15];                      // +0x8C
    SFeKbCell    cells[75];                     // +0x140
    char         m_4C4[0x4D0 - 0x4C4];
    CFeIconData  icons[4];                      // +0x4D0 the button icons in column 0
    SFeKeyCell   keys[75];                      // +0x5D0
    CFeArrowCell arrows[2];                     // +0x3000 cursor left / right
    char         m_3080[0x30D8 - 0x3080];
    UTF16       *shown;                         // +0x30D8 the entered text as it is drawn
    UTF16       *labels[75];                    // +0x30DC
};
typedef char CheckOffs_SKbLayout[offsetof(SKbLayout, keys) == 0x5D0 && offsetof(SKbLayout, labels) == 0x30DC ? 1 : -1];

// The cells of the button icons and the special keys (row, key). They must be named pairs, not plain numbers.
static const CFeIdPair kKbShiftIcon = { 1, 0 };
static const CFeIdPair kKbCapsLockIcon = { 2, 0 };
static const CFeIdPair kKbSymbolsIcon = { 3, 0 };
static const CFeIdPair kKbAccentsIcon = { 4, 0 };
extern const CFeIdPair kFeKeyShift = { 1, 1 };           // 0x003973C4
extern const CFeIdPair kFeKeyCapsLock = { 2, 1 };
extern const CFeIdPair kFeKeySymbols = { 3, 1 };
extern const CFeIdPair kFeKeyAccents = { 4, 1 };
extern const CFeIdPair kFeKeyBackspace = { 3, 9 };
extern const CFeIdPair kFeKeySpace = { 4, 2 };
extern const CFeIdPair kFeKeyDone = { 4, 8 };
extern const CFeIdPair kFeKeyLeft = { 4, 12 };
extern const CFeIdPair kFeKeyRight = { 4, 14 };
extern const CFeIdPair kFeKey2_11 = { 2, 11 };
extern const char kKbIconTexture[4][9] = { "TButton", "TButton", "Buttons", "Buttons" };     // 0x00397414

static __forceinline int KeyIndex(const CFeIdPair &key) { return key.type * 15 + key.index; }
static __forceinline bool KeyIs(const CFeIdPair &key, CFeIdPair o) { return key.type == o.type && key.index == o.index; }

// A cursor key (4,12) / (4,14): a text-style cell with a left or right arrow.
static __forceinline void KbInitArrow(SKbLayout &k, int n, bool right)
{
    k.arrows[n].colour = g_textCellColour;
    k.arrows[n].size = CVec2(29.0f, 29.0f);
    k.arrows[n].m_38 = 0;
    k.arrows[n].visible = true;
    k.arrows[n].pointsRight = right;
    k.arrows[n].tint = g_feFade.colour;
    k.arrows[n].arrowScale = CVec2(0.5f, 0.5f);
}

// A button icon in column 0: drawn by DrawFeIcon from the glyph's texture and UVs. Must be a macro: an inline function
// loads the dictionary too early.
#define KbInitIcon(n_, dict_)                                          \
    do {                                                               \
        k.cells[KeyIndex(key)].draw = (void *)DrawFeIcon;              \
        k.cells[KeyIndex(key)].data = &k.icons[n_];                    \
        k.icons[n_].size = g_feKbIconSize[n_];                         \
        k.icons[n_].colour = g_feKbIconColour;                         \
        k.icons[n_].texture = (dict_)->Find(kKbIconTexture[n_]);       \
        k.icons[n_].uv0 = g_feGlyphUv[n_].min;                         \
        k.icons[n_].uv1 = g_feGlyphUv[n_].max;                         \
        k.icons[n_].pivot = CVec2(0.5f, 0.5f);                         \
    } while (0)

// FUNCTION: 0x000ce2b0 ?SetupTable@CB3OnScreenKeyboardComponent@@QAEXXZ
// Lays the keyboard out: the 5 x 15 grid (row/column metrics, per-cell callbacks), the four button-icon cells of column 0
// (L / R / black / white), the arrow cells (4,12) / (4,14) and every key cell's defaults; row 0 is the text field
// (cell (0,1), 516 wide, with the cursor). KeyIndex(key) must be written out everywhere, not kept in a variable.
void CB3OnScreenKeyboardComponent::SetupTable()
{
    SKbLayout &k = *(SKbLayout *)this;
    k.grid.rows = 5;
    k.grid.cols = 15;
    k.grid.rowv = k.rows;
    k.grid.colv = k.cols;
    k.grid.cells = k.cells;
    k.grid.arg = 0;
    k.grid.maxSize = CVec2(-1.0f, -1.0f);
    k.rows[0].offset = 0.0f; k.rows[0].extent = 29.0f; k.rows[0].flexible = false;
    k.rows[1].offset = 9.0f; k.rows[1].extent = 29.0f; k.rows[1].flexible = false;
    k.rows[2].offset = 4.0f; k.rows[2].extent = 29.0f; k.rows[2].flexible = false;
    k.rows[3].offset = 4.0f; k.rows[3].extent = 29.0f; k.rows[3].flexible = false;
    k.rows[4].offset = 4.0f; k.rows[4].extent = 29.0f; k.rows[4].flexible = false;
    k.cols[0].offset = 0.0f; k.cols[0].extent = 29.0f; k.cols[0].flexible = false;
    k.cols[1].offset = 2.0f; k.cols[1].extent = 76.0f; k.cols[1].flexible = false;
    CFeIdPair key;                              // type = row, index = column
    for (key.index = 2; key.index < 15; key.index++) {
        if (key.index == 1 || key.index == 12)
            k.cols[key.index].offset = 9.0f;
        else
            k.cols[key.index].offset = 4.0f;
        k.cols[key.index].extent = 29.0f;
        k.cols[key.index].flexible = false;
    }
    for (key.type = 0; key.type < 5; key.type++) {
        for (key.index = 0; key.index < 15; key.index++) {
            // Row 0 is the text field alone, in cell (0,1); the wide keys leave the cells behind them unused.
            if (key.type == 0 && key.index != 1)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 3 && key.index > 9 && key.index < 12)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 4 && key.index > 2 && key.index < 8)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 4 && key.index > 8 && key.index < 12)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.type == 2 && key.index == 11)
                k.keys[KeyIndex(key)].enabled = false;
            else if (key.index > 0)
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbShiftIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbCapsLockIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbSymbolsIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbAccentsIcon))
                k.keys[KeyIndex(key)].enabled = true;
            else
                k.keys[KeyIndex(key)].enabled = false;

            if (KeyIs(key, kFeKeyLeft) || KeyIs(key, kFeKeyRight)) {
                k.cells[KeyIndex(key)].draw = (void *)FeDrawArrowCell;
                if (key.index == 12) {
                    k.cells[KeyIndex(key)].data = &k.arrows[0];
                    KbInitArrow(k, 0, true);
                } else {
                    k.cells[KeyIndex(key)].data = &k.arrows[1];
                    KbInitArrow(k, 1, false);
                }
            } else if (KeyIs(key, kKbShiftIcon)) {          // L and R come from the front end's dictionary ..
                KbInitIcon(0, g_feTextures);
            } else if (KeyIs(key, kKbCapsLockIcon)) {
                KbInitIcon(1, g_feTextures);
            } else if (KeyIs(key, kKbSymbolsIcon)) {        // .. black and white from the HUD's
                KbInitIcon(2, g_hudTextures);
            } else if (KeyIs(key, kKbAccentsIcon)) {
                KbInitIcon(3, g_hudTextures);
            } else {
                k.cells[KeyIndex(key)].draw = (void *)FeKeyCellDraw;
                k.cells[KeyIndex(key)].data = &k.keys[KeyIndex(key)];
            }

            k.cells[KeyIndex(key)].measure = FeKeyCellMeasure;
            k.keys[KeyIndex(key)].cursorOffset = CVec2(-1.0f, -1.0f);
            k.keys[KeyIndex(key)].fixedSize = false;
            k.keys[KeyIndex(key)].offset = CVec2(0.0f, 0.0f);
            k.keys[KeyIndex(key)].box.colour = g_textCellColour;
            k.keys[KeyIndex(key)].text.m_colour = g_feFade.colour;
            *(CVec2 *)&k.keys[KeyIndex(key)].text.m_pivotX = CVec2(0.5f, 0.5f);
            *(float *)&k.keys[KeyIndex(key)].text.m_height = 25.0f;
            k.keys[KeyIndex(key)].text.m_font = (int)g_graphicsManager.m_fontSmall;
            k.keys[KeyIndex(key)].text.m_style = 0;
            k.keys[KeyIndex(key)].text.m_text = (const char *)k.labels[KeyIndex(key)];
            if (key.index == 1) {
                if (key.type == 0) {
                    // the text field
                    *(float *)&k.keys[KeyIndex(key)].text.m_height = 29.0f;
                    *(CVec2 *)&k.keys[KeyIndex(key)].text.m_pivotX = CVec2(0.0f, 0.5f);
                    k.keys[KeyIndex(key)].box.size = CVec2(516.0f, 29.0f);
                    k.keys[KeyIndex(key)].fixedSize = true;
                    k.keys[KeyIndex(key)].offset = CVec2(5.0f, -1.0f);
                    k.keys[KeyIndex(key)].text.m_text = (const char *)k.shown;
                } else {
                    k.keys[KeyIndex(key)].box.size = CVec2(76.0f, 29.0f);
                }
            } else if (KeyIs(key, kFeKeySpace)) {
                k.keys[KeyIndex(key)].box.size = CVec2(194.0f, 29.0f);
                k.keys[KeyIndex(key)].fixedSize = true;
            } else if (KeyIs(key, kFeKeyDone)) {
                k.keys[KeyIndex(key)].box.size = CVec2(128.0f, 29.0f);
                k.keys[KeyIndex(key)].fixedSize = true;
            } else if (KeyIs(key, kFeKeyBackspace)) {
                k.keys[KeyIndex(key)].box.size = CVec2(95.0f, 29.0f);
                k.keys[KeyIndex(key)].fixedSize = true;
            } else {
                k.keys[KeyIndex(key)].box.size = CVec2(29.0f, 29.0f);
            }
        }
    }
    k.keys[1 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9D0 / 4];      // Shift
    k.keys[2 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9D4 / 4];      // Caps Lock
    k.keys[3 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9E0 / 4];      // Symbols
    k.keys[4 * 15 + 1].text.m_text = (const char *)g_textBank->strings[0x9DC / 4];      // Accents
    k.keys[3 * 15 + 9].text.m_text = (const char *)g_textBank->strings[0x9F0 / 4];      // Backspace
    k.keys[4 * 15 + 2].text.m_text = (const char *)g_textBank->strings[0x9EC / 4];      // Space
    k.keys[4 * 15 + 8].text.m_text = (const char *)g_textBank->strings[0x9F4 / 4];      // Done
}

#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
SVec4Init g_feKeyHighlightData(0.39215687f, 0.07058824f, 0.101960786f, 1.0f); // 0x00407930
CVec2 g_unread407940(29.0f, 29.0f);                      // 0x00407940 a key size; nothing reads it
SVec4Init g_feKbIconColourData(1.0f, 1.0f, 1.0f, 1.0f);  // 0x00407950
CVec2 g_feGlyphOrigins[5][4] = {                         // 0x00407960
    { CVec2(0.0f, 0.0f), CVec2(0.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(15.0f, 0.0f), CVec2(15.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(30.0f, 0.0f), CVec2(30.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(45.0f, 0.0f), CVec2(45.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
    { CVec2(60.0f, 0.0f), CVec2(60.0f, 16.0f), CVec2(31.0f, 33.0f), CVec2(1.0f, 33.0f) },
};
CVec2 g_feGlyphSize[4] = { CVec2(13.0f, 15.0f), CVec2(13.0f, 15.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f) };          // 0x00407A00
CVec2 g_feAtlasSize[4] = { CVec2(128.0f, 32.0f), CVec2(128.0f, 32.0f), CVec2(128.0f, 64.0f), CVec2(128.0f, 64.0f) };      // 0x00407A20
SVec2Init g_feKbIconSizeData[4] = {                      // 0x00407A40
    SVec2Init(21.0f, 23.8f), SVec2Init(21.0f, 23.8f), SVec2Init(21.0f, 21.0f), SVec2Init(21.0f, 21.0f),
};
CVec4F g_textCellColour(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A33A0
