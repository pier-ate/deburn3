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
#include "frontend/barsprites.h"
#include "frontend/fecommon.h"          // g_feTextureId
#include "frontend/feheap.h"
#include "core/textbank.h"             // g_textBank
#include "net/netsession.h"              // g_menuFlow.m_current
#include "audio/musicplayerdata.h"       // g_language
#include "frontend/flow.h"               // LANGUAGE_
#include "frontend/online/boardinput.h"            // g_frontEndShared.m_strings.m_next
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// The "Bar" ones are about the whole table of the keys, 512 x 150 at (52, 207), or at y = 199 when the keyboard stands
// higher; "Rise" is its height, "TextEndX" how far the typed text may reach.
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

// These three must stay wrappers: direct calls change the registers of PrepareObjects (0xCDAD0), MoveCursorRight (0xCFDE0) and
// MoveCursorLeft (0xCFCC0).
static __forceinline bool KbOpenPanel(CB3OnScreenKeyboardComponent *k, char arg)
{
    return k->PrepareObjects(arg);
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
// Per-frame update, only while the screen is fully shown (not while it fades): blinks the cursor flag every half second, then
// rebuilds the shown text (masked with '*' when the widget hides its input) and redraws it.
// `arg` is really a float, the frame time.
void CB3OnScreenKeyboardComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        float dt = *(float *)&arg;
        float t = m_blinkTime + dt;
        m_blinkTime = t;
        if (t > krCaretBlinkTime) {
            m_cursorShown = !m_cursorShown;
            t -= krCaretBlinkTime;
            m_blinkTime = t;
        }
        int n = (int)(m_windowEnd - m_windowStart) + 1;
        if (n > 0) {
            WStrNCpy(m_shownText, m_windowStart, n);
            if (m_masked) {
                int i = 0;
                while (i < (int)(m_windowEnd - m_windowStart)) {
                    m_shownText[i] = '*';
                    i++;
                }
                m_shownText[i] = 0;
            }
        } else {
            *m_shownText = 0;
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
        g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
    if (m_tableSprite)
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_tableSprite);
    m_panel = 0;
    m_tableSprite = 0;
    g_keyboardClosed = true;
}

// FUNCTION: 0x000cddd0 ?Show@CB3OnScreenKeyboardComponent@@QAEX_NH@Z
// Shows the keyboard, with the cursor on Done and the keyboard's own button prompts, or hides it and puts the prompts
// back that were there before (m_savedPrompts). `pageArg` != 0 puts it a little higher on the screen.
void CB3OnScreenKeyboardComponent::Show(bool show, int pageArg)
{
    g_keyboardClosed = !show;
    if (show) {
        if (m_active)
            Release();
        KbOpenPanel(this, pageArg);
        if (g_frontEndShared.m_screen == &g_screenMgr.m_onlineLobby) {
            // no button icon in front of the symbols key
            m_cells[3 * COLUMNS].draw = 0;
            m_keys[3 * COLUMNS].enabled = false;
        } else {
            m_cells[3 * COLUMNS].draw = (void *)DrawFeIcon;
            m_keys[3 * COLUMNS].enabled = true;
        }
        MeasureSpriteGrid(m_tableSprite);
        CFeIdPair pageId = kFeKeyDone;
        m_selectedKey = pageId;
        HighlightKey(true, pageId);
        if (g_widgetMgr.m_prompts.m_active) {
            m_savedPrompts = g_widgetMgr.m_prompts.m_prompts;
            m_savedArrows = g_widgetMgr.m_prompts.m_flagBoxFlags;
            if (g_widgetMgr.m_prompts.m_active) {
                CFeWidget *prompt = &g_widgetMgr.m_prompts;
                prompt->Release();
            }
            g_widgetMgr.m_prompts.Prepare(HINT_CLOSE | HINT_CHANGE | HINT_SELECT, PADARROW_ALL);
        } else {
            m_savedPrompts = 0;
            m_savedArrows = 0;
            g_widgetMgr.m_prompts.Prepare(HINT_CLOSE | HINT_CHANGE | HINT_SELECT, PADARROW_ALL);
        }
    } else {
        HighlightKey(false, m_selectedKey);
        if (m_active)
            Release();
        if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
            if (m_savedPrompts != 0 || m_savedArrows != 0) {
                unsigned __int64 savedFlags = m_savedPrompts;
                int savedArrows = m_savedArrows;
                if (g_widgetMgr.m_prompts.m_active) {
                    CFeWidget *prompt = &g_widgetMgr.m_prompts;
                    prompt->Release();
                }
                g_widgetMgr.m_prompts.Prepare(savedFlags, savedArrows);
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

// The button icons in column 0: where they lie in their texture, in pixels, per language (0x407960), their sizes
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

// FUNCTION: 0x000cd7f0 ?Prepare@CB3OnScreenKeyboardComponent@@QAE_NXZ
// Works out the texture coordinates of the four button icons for the current language and takes the widget's texts
// (two of 64 characters and 5 x 15 key labels of one character) from the front end's text pool.
// The last glyph must stay outside the loop.
bool CB3OnScreenKeyboardComponent::Prepare()
{
    const CVec2 *origins;
    switch (g_language) {
    case LANGUAGE_SPANISH:
        origins = g_feGlyphOrigins[2];
        break;
    case LANGUAGE_SWEDISH:
        origins = g_feGlyphOrigins[1];
        break;
    case LANGUAGE_FRENCH:
        origins = g_feGlyphOrigins[3];
        break;
    case LANGUAGE_ITALIAN:
        origins = g_feGlyphOrigins[4];
        break;
    default :
        origins = g_feGlyphOrigins[0];
        break;
    }
    for (int i = 0; i < 3; i++)
        GlyphUv(g_feGlyphUv[i], origins[i].x, origins[i].y, g_feGlyphSize[i].x, g_feGlyphSize[i].y, g_feAtlasSize[i].x, g_feAtlasSize[i].y);
    GlyphUv(g_feGlyphUv[3], origins[3].x, origins[3].y, g_feGlyphSize[3].x, g_feGlyphSize[3].y, g_feAtlasSize[3].x, g_feAtlasSize[3].y);
    UTF16 *p = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x40;
    m_text = p;
    p = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x40;
    m_shownText = p;
    {
        UTF16 **label = m_labels;
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 15; col++) {
                p = g_frontEndShared.m_strings.m_next;
                g_frontEndShared.m_strings.m_next += 2;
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
    if (m_selectedKey.type != 1 || m_selectedKey.index != 1)
        HighlightKey(false, kFeKeyShift);
}

// FUNCTION: 0x000cdfc0
void CB3OnScreenKeyboardComponent::SelectCapsLock()
{
    PressKey(kFeKeyCapsLock);
    if (m_selectedKey.type != 2 || m_selectedKey.index != 1)
        HighlightKey(false, kFeKeyCapsLock);
}

// FUNCTION: 0x000ce000
void CB3OnScreenKeyboardComponent::SelectSymbols()
{
    PressKey(kFeKeySymbols);
    if (m_selectedKey.type != 3 || m_selectedKey.index != 1)
        HighlightKey(false, kFeKeySymbols);
}

// FUNCTION: 0x000ce040
void CB3OnScreenKeyboardComponent::SelectAccents()
{
    PressKey(kFeKeyAccents);
    if (m_selectedKey.type != 4 || m_selectedKey.index != 1)
        HighlightKey(false, kFeKeyAccents);
}

// Highlights the key at (type, index), or not: HighlightKey with the id put together from its two words.
static __forceinline void ShowAt(CB3OnScreenKeyboardComponent *k, bool on, int type, int index)
{
    CFeIdPair key;
    key.type = type;
    key.index = index;
    k->HighlightKey(on, key);
}

// FUNCTION: 0x000ce080 ?SelectNextLeft@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one key back along its row (m_selectedKey: type = row, index = key). In rows 3 and 4 a wide key covers
// several indices and is left in one step; row 2 has no key 0xB. All arms must share the call at the end.
void CB3OnScreenKeyboardComponent::SelectNextLeft()
{
    HighlightKey(false, m_selectedKey);
    if (m_selectedKey.type == 3 && m_selectedKey.index >= 9 && m_selectedKey.index < 12) {
        m_selectedKey.index = 8;
    } else if (m_selectedKey.type == 4 && m_selectedKey.index >= 8 && m_selectedKey.index < 12) {
        m_selectedKey.index = 7;
    } else if (m_selectedKey.type == 4 && m_selectedKey.index >= 2 && m_selectedKey.index < 8) {
        m_selectedKey.index = 1;
    } else {
        CFeIdPair *p = &m_selectedKey;         // must go through a pointer
        --m_selectedKey.index;
        if (p->type == 2 && p->index == 0xB)
            --m_selectedKey.index;
        if (m_selectedKey.index < 1)
            m_selectedKey.index = 0xE;
    }
    HighlightKey(true, m_selectedKey);
}

// FUNCTION: 0x000ce140 ?SelectNextRight@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one key forward along its row, the counterpart of SelectNextLeft.
void CB3OnScreenKeyboardComponent::SelectNextRight()
{
    HighlightKey(false, m_selectedKey);
    if (m_selectedKey.type == 3 && m_selectedKey.index >= 9 && m_selectedKey.index < 12) {
        m_selectedKey.index = 12;
    } else if (m_selectedKey.type == 4 && m_selectedKey.index >= 8 && m_selectedKey.index < 12) {
        m_selectedKey.index = 12;
    } else if (m_selectedKey.type == 4 && m_selectedKey.index >= 2 && m_selectedKey.index < 8) {
        m_selectedKey.index = 8;
    } else {
        CFeIdPair *p = &m_selectedKey;         // must go through a pointer
        m_selectedKey.index = (m_selectedKey.index + 1) % 15;
        if (p->type == 2 && p->index == 0xB)
            m_selectedKey.index = (m_selectedKey.index + 1) % 15;
        if (m_selectedKey.index == 0)
            m_selectedKey.index = 1;
    }
    HighlightKey(true, m_selectedKey);
}

// FUNCTION: 0x000ce200 ?SelectNextUp@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one row up (row 2 has no key 0xB), from the first to the fourth.
// The skip test must go through a pointer.
void CB3OnScreenKeyboardComponent::SelectNextUp()
{
    HighlightKey(false, m_selectedKey);
    m_selectedKey.type--;
    CFeIdPair *p = &m_selectedKey;
    if (p->type == 2 && p->index == 0xb)
        m_selectedKey.type--;
    if (m_selectedKey.type < 1)
        m_selectedKey.type = 4;
    HighlightKey(true, m_selectedKey);
}

// FUNCTION: 0x000ce250 ?SelectNextDown@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one row down, from the fourth to the first. The skip test must go through a pointer.
void CB3OnScreenKeyboardComponent::SelectNextDown()
{
    HighlightKey(false, m_selectedKey);
    m_selectedKey.type = (m_selectedKey.type + 1) % 5;
    CFeIdPair *p = &m_selectedKey;
    if (p->type == 2 && p->index == 0xb)
        m_selectedKey.type = (m_selectedKey.type + 1) % 5;
    if (m_selectedKey.type == 0)
        m_selectedKey.type = 1;
    HighlightKey(true, m_selectedKey);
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
// the cursor stays, and the first key pressed replaces the whole text.
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CopyText(m_text, text, 64);
    m_windowEnd = m_text + WStrLen(m_text);
    for (;;) {
        if (m_cursor == WStrLen(m_text))
            break;
        if (m_cursor < m_maxLength) {
            if (flag) {
                m_replaceText = flag;
                return;
            }
            KbCursorRight(this);
            continue;
        }
        m_replaceText = flag;
        return;
    }
    m_replaceText = flag;
}

// FUNCTION: 0x000d0120
// Sets which characters may be typed: the id of a text that holds them all. The other keys turn grey.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int textId)
{
    m_allowedTextId = textId;
    SetupKeys(m_capsLock ^ m_shift, m_symbols, m_accents);
}

// FUNCTION: 0x000cf640 ?FeDrawKeyBox@@
// Draws the background of a key that is not selected: a box in the menus' usual box
// colour (SetupText, FEBOX_FILL) at pos + cellSize * pivot, transformed by `xf` (the tinted colour is clamped to 1). A
// selected key gets a box in its own colour from DrawFeIconAnchored instead.
void FeDrawKeyBox(const CVec2 *pos, const CFeIconXform *xf, const CVec2 *cellSize, const CFeImageBox *box)
{
    CVec4 maxColour;
    maxColour.x = 1.0f;
    maxColour.y = 1.0f;
    maxColour.z = 1.0f;
    maxColour.w = 1.0f;
    CFeSpriteDef sprite;
    const CVec2 *pivot = &box->pivot;
    CVec2 anchor = *pos + *cellSize * *pivot;
    sprite.SetupText(&anchor, pivot, &box->size, FEBOX_FILL, 0.0f);
    SFeIconRect rect;
    rect.pos = sprite.pos;
    rect.size = sprite.size;
    rect.colour = sprite.colour;
    rect.pos = xf->offset + xf->scale * rect.pos;
    rect.size = rect.size * xf->scale;
    CVec4 tinted = rect.colour * xf->tint;
    rect.colour = Vec4Min(tinted, maxColour);
    ((void (*)(SFeIconRect *, void *))sprite.draw)(&rect, (char *)&sprite + 0x20);  // ONLY-MATCHING: not &sprite.invSize
}

#include "core/vec4init.h"
extern CVec4F g_keyNotSelectedColour;              // 0x004A33A0 (0,0,0,0: marks a key that is not selected)
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);  // 0x1C7C90

// FUNCTION: 0x000cf820
// Draw callback of a key with an arrow: draws the key, then the small triangle in its middle. `pointsLeft` means the
// opposite: when it is set the point lies left of the middle.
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
    if (FeVec4Equal(cell->box.colour, g_keyNotSelectedColour))
        FeDrawKeyBox(pos, xf, size, &cell->box);
    else
        DrawFeIconAnchored(xf, &cell->box, pos, size);
    SFeIconRect rect;
    rect.pos = xf->offset + *pos * xf->scale;
    rect.colour = Vec4Min(cell->tint * xf->tint, one);
    {
        CVec2 middle = rect.pos;
        middle += cell->arrowPivot * cell->box.size;
        CVec2 pts[3];                   // the point first
        bool left = cell->pointsLeft;
        if (left) {                     // both arms must set the three points
            pts[2] = pts[1] = pts[0] = middle;
            pts[0].x -= 4.0f;
            pts[1].x += 4.0f;
            pts[1].y -= 8.0f;
            pts[2].x += 4.0f;
            pts[2].y += 8.0f;
        } else {
            pts[2] = pts[1] = pts[0] = middle;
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

// The entry text from the cursor on.
static __forceinline UTF16 *KeyboardCursorText(CB3OnScreenKeyboardComponent *k)
{
    return k->m_text + k->m_cursor;
}

// FUNCTION: 0x000cfa90 ?AddCharToString@CB3OnScreenKeyboardComponent@@QAEXG@Z
// One key press of the text entry: a fresh entry (m_replaceText) is cleared by any key but
// Enter; Enter ('\n') reports the event and empties the text, Backspace deletes the character
// before the cursor, a printable key is inserted at the cursor while there is room.
void CB3OnScreenKeyboardComponent::AddCharToString(unsigned short key)
{
    UTF16 buf[64];
    if (m_replaceText) {
        if (key != '\n') {
            m_replaceText = false;
            memset(m_text, 0, 0x40);
            m_windowStart = m_text;
            m_windowEnd = m_text;
            m_cursor = 0;
        }
    }
    switch (key) {
    case '\a':
    case '\t':
    case '\v':
    case '\f':
    case '\r':
        return;
    case '\n':
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(FLOW_MSG_RESULT, g_menuFlow.m_context, CFrontEndShared::RESULT_KEYBOARD_DONE, 0);
        m_cursor = *m_text = 0;
        m_windowStart = m_text;
        m_windowEnd = m_text;
        return;
    case '\b': {
        if (m_cursor <= 0)
            return;
        UTF16 *end = WStrNCpy(buf, m_text, m_cursor);
        WStrNCat(end, m_maxLength, &m_text[m_cursor]);
        WStrNCpy(m_text, buf, m_maxLength);
        --m_windowEnd;
        KbCursorLeft(this);
        m_cursorShown = true;
        m_blinkTime = 0.0f;
        return;
    }
    default: {
        if (WStrLen(m_text) >= m_maxLength - 1)
            return;
        UTF16 *end = WStrNCpy(buf, m_text, m_cursor + 1);
        while (*end != 0)
            end++;
        *end++ = key;
        *end = 0;
        WStrNCat(end, m_maxLength, &m_text[m_cursor]);
        WStrNCpy(m_text, buf, m_maxLength);
        m_windowEnd += 1;
        KbCursorRight(this);
        return;
    }
    }
}

// FUNCTION: 0x000cfde0 ?MoveCursorRight@CB3OnScreenKeyboardComponent@@QAEXXZ
// Moves the cursor one character to the right (scrolling the window on by up to ten when the
// cursor sat at its end), then shortens the start of the window until the line fits the limit.
// The loop must use the pointer `w`.
void CB3OnScreenKeyboardComponent::MoveCursorRight()
{
    UTF16 buf[64];
    UTF16 *start = m_text;
    int len = WStrLen(m_text);
    int n = m_cursor;
    if (n >= len)
        return;
    int next = n + 1;
    m_cursor = next;
    if (start + next - 1 == m_windowEnd) {
        if (next < WStrLen(m_text) - 11)
            m_windowEnd = start + next + 10;
        else
            m_windowEnd = start + WStrLen(m_text);
    }
    if (*m_windowStart == 0)
        return;
    WStrNCpy(buf, m_windowStart, (int)(m_windowEnd - m_windowStart) + 1);
    float limit = krTextEndX - krEntryMargin;
    float width = HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f;
    CB3OnScreenKeyboardComponent *w = this;
    while (width > limit) {
        w->m_windowStart++;
        if (w->m_windowEnd == w->m_windowStart)
            break;
        CopyText(buf, w->m_windowStart, (int)(w->m_windowEnd - w->m_windowStart) + 1);
        width = HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f;
    }
}

// FUNCTION: 0x000cfcc0
// Moves the cursor one character to the left, scrolls the visible window back (by up to ten) when the
// cursor sat at its start, then trims the window end until the text fits the field width.
void CB3OnScreenKeyboardComponent::MoveCursorLeft()
{
    UTF16 visibleText[64];
    int cursor = m_cursor;
    if (cursor == 0)
        return;
    UTF16 *textStart = m_text;
    cursor--;
    UTF16 *windowStart = m_windowStart;
    m_cursor = cursor;
    if (textStart + cursor + 1 == windowStart) {
        if (cursor > 10)
            m_windowStart = textStart + cursor - 10;
        else
            m_windowStart = textStart;
    }
    if (*m_windowStart == 0)
        return;
    WStrNCpy(visibleText, m_windowStart, (int)(m_windowEnd - m_windowStart) + 1);
    float maxWidth = krTextEndX - krEntryMargin;
    float textWidth = HudFontTextWidth(g_graphicsManager.m_fontSmall, visibleText) * 29.0f;
    while (textWidth > maxWidth) {
        m_windowEnd--;
        if (m_windowEnd == m_windowStart)
            break;
        CopyText(visibleText, m_windowStart, (int)(m_windowEnd - m_windowStart) + 1);
        textWidth = HudFontTextWidth(g_graphicsManager.m_fontSmall, visibleText) * 29.0f;
    }
}

// FUNCTION: 0x000cff40 ?PlaceTextCursor@CB3OnScreenKeyboardComponent@@QAEXXZ
// Places the text cursor behind the part of the shown text that stands before it, at (width, -2); (-1, -1) hides it in
// the dark half of its blinking.
void CB3OnScreenKeyboardComponent::PlaceTextCursor()
{
    UTF16 buf[64];
    CopyText(buf, m_shownText, m_cursor - (int)(m_windowStart - m_text) + 1);
    float width = buf[0] != 0 ? HudFontTextWidth(g_graphicsManager.m_fontSmall, buf) * 29.0f : 0.0f;
    CVec2 pos(width, -2.0f);
    m_keys[1].cursorOffset = pos;
    if (!m_cursorShown) {
        CVec2 none(-1.0f, -1.0f);
        m_keys[1].cursorOffset = none;
    }
}

// FUNCTION: 0x000cdad0 ?PrepareObjects@CB3OnScreenKeyboardComponent@@QAE_ND@Z
// Opens the keyboard: a panel of 561 x 184 at (48, 200), or a little higher with `arg`, and on it the table of the keys;
// then empties the text and builds the keys.
bool CB3OnScreenKeyboardComponent::PrepareObjects(char arg)
{
    float y = krPanelStartY;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    m_active = true;
    m_0B = false;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, m_layer);
    m_panel = panel;
    if (arg)
        y = krRaisedPanelY;
    {
        CVec2 size(krInputKeysExtentX, krKeysSizeY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krKeysAnchorX, y);
        panel->SetupPanelEx(&anchor, &pivot, &size, FEPANEL_SMALL_BOX | FEPANEL_OTHER_TEX, 0);
    }
    CFeSpriteDef *bar = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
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
        bar->SetupAnchoredRect(&m_table, &anchor, &colour, &pivot, &size);
    }
    UTF16 *text = m_text;
    m_cursorShown = true;
    m_allowedTextId = TEXT_LETTERS_CHAT;                     // ONLY-MATCHING: it is set again below
    m_blinkTime = 0.0f;
    m_shift = false;
    m_capsLock = false;
    m_symbols = false;
    m_accents = false;
    m_masked = false;
    m_replaceText = false;
    m_maxLength = 0x40;
    m_allowedTextId = TEXT_LETTERS_CHAT;
    m_cursor = 0;
    memset(text, 0, 0x40);
    m_windowStart = m_text;
    m_windowEnd = m_text;
    for (int i = 0; i < KEYS; i++)
        m_keyEnabled[i] = true;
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
// all (26 small ones, 26 capitals, 26 symbols, 52 accents, ten digits), and the digits on the right. A key that may not be
// typed (m_allowedTextId) is faint (0.25). The symbols and accents keys say "Alphabet" while their set is shown.
void CB3OnScreenKeyboardComponent::SetupKeys(unsigned char shifted, bool symbols, bool accents)
{
    int layoutText = TEXT_LETTERS_CHAT;
    if (m_allowedTextId == TEXT_LETTERS_GAME_NAME)
        layoutText = TEXT_LETTERS_CHAT + 1;     // the same with other symbols
    int charIdx;
    if (symbols)
        charIdx = 0x34;                 // behind the two alphabets
    else if (accents)
        charIdx = (shifted ? 0x1a : 0) + 0x4e;      // behind the symbols; the capitals follow the 26 small ones
    else
        charIdx = shifted ? 0x1a : 0;
    // the characters stand in columns 2 to 11, 2 to 10 and 2 to 8 of the rows 1 to 3: 26 keys
    for (int keyRow = 1; keyRow < 4; keyRow++) {
        int keyCount = (keyRow == 1) ? 0xc : (keyRow == 2) ? 0xb : 9;
        for (int col = 2; col < keyCount; col++, charIdx++) {
            UTF16 **caption = &m_labels[keyRow * COLUMNS + col];
            **caption = g_textBank->strings[layoutText][charIdx];
            (*caption)[1] = 0;
            bool *enabled = &m_keyEnabled[keyRow * COLUMNS + col];
            float *alpha = &m_keys[keyRow * COLUMNS + col].text.m_colour.w;
            if (FeRowHasChar(g_textBank->strings[m_allowedTextId], **caption)) {
                *enabled = true;
                *alpha = 1.0f;
            } else {
                *enabled = false;
                *alpha = 0.25f;
            }
        }
    }
    // As above, but the digits 1 to 9, which stand behind the accents and are the same in every set.
    int digitIdx = 0x82;
    for (int keyRow = 1; keyRow < 4; keyRow++) {
        for (int col = 12; col < 15; col++, digitIdx++) {
            UTF16 **caption = &m_labels[keyRow * COLUMNS + col];
            **caption = g_textBank->strings[layoutText][digitIdx];
            (*caption)[1] = 0;
            bool *enabled = &m_keyEnabled[keyRow * COLUMNS + col];
            float *alpha = &m_keys[keyRow * COLUMNS + col].text.m_colour.w;
            if (FeRowHasChar(g_textBank->strings[m_allowedTextId], **caption)) {
                *enabled = true;
                *alpha = 1.0f;
            } else {
                *enabled = false;
                *alpha = 0.25f;
            }
        }
    }
    // the last one, 0, stands between the two cursor keys
    *m_labels[4 * COLUMNS + 13] = g_textBank->strings[layoutText][digitIdx];
    m_labels[4 * COLUMNS + 13][1] = 0;
    if (FeRowHasChar(g_textBank->strings[m_allowedTextId], *m_labels[4 * COLUMNS + 13])) {
        m_keyEnabled[4 * COLUMNS + 13] = true;
        m_keys[4 * COLUMNS + 13].text.m_colour.w = 1.0f;
    } else {
        m_keyEnabled[4 * COLUMNS + 13] = false;
        m_keys[4 * COLUMNS + 13].text.m_colour.w = 0.25f;
    }
    if (symbols)
        m_keys[3 * COLUMNS + 1].text.m_text = g_textBank->strings[TEXT_KEY_ALPHABET];
    else
        m_keys[3 * COLUMNS + 1].text.m_text = g_textBank->strings[TEXT_KEY_SYMBOLS];
    if (accents)
        m_keys[4 * COLUMNS + 1].text.m_text = g_textBank->strings[TEXT_KEY_ALPHABET];
    else
        m_keys[4 * COLUMNS + 1].text.m_text = g_textBank->strings[TEXT_KEY_ACCENTS];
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
// The key `key` (type = row, index = column) was pressed. Shift, caps lock, symbols and accents switch their state, the
// two arrows move the cursor, any other key types its character (AddCharToString). The characters on the keys are set again
// when a state changed, and the key is highlighted. `key` must be one pair passed by value.
void CB3OnScreenKeyboardComponent::PressKey(CFeIdPair key)
{
    unsigned char oldShifted = KbShifted(this);
    bool oldSymbols = m_symbols;
    bool oldAccents = m_accents;
    if (m_keyEnabled[key.type * COLUMNS + key.index] == false)
        return;
    if (key.type == 1 && key.index == 1) {
        m_shift = Toggled(m_shift);
    } else if (key.type == 2 && key.index == 1) {
        m_capsLock = !m_capsLock;
    } else if (key.type == 3 && key.index == 1) {
        m_symbols = !oldSymbols;
        m_accents = false;
    } else if (key.Is(kFeKeyAccents)) {
        m_accents = !oldAccents;
        m_symbols = false;
    } else if (key.Is(kFeKeyLeft)) {
        if (m_cursor > 0) {
            KbCursorLeft(this);
            m_cursorShown = true;
            m_blinkTime = 0.0f;
        }
    } else if (key.Is(kFeKeyRight)) {
        if (m_cursor < WStrLen(m_text)) {
            KbCursorRight(this);
            m_cursorShown = true;
            m_blinkTime = 0.0f;
        }
    } else {
        // First the key is typed, then the shift goes off; each arm must do both. Backspace, Space and Done are several columns wide.
        if (key.type == 3 && key.index >= 9 && key.index < 12) {
            AddCharToString('\b');
            DropOneShotShift(this);
        } else if (key.type == 4 && key.index >= 2 && key.index < 8) {
            AddCharToString(' ');
            DropOneShotShift(this);
        } else if (key.type == 4 && key.index >= 8 && key.index < 12) {
            AddCharToString('\n');      // Done
            DropOneShotShift(this);
        } else {
            AddCharToString(*m_labels[key.type * COLUMNS + key.index]);
            DropOneShotShift(this);
        }
    }
    if (oldShifted != KbShifted(this) || oldSymbols != m_symbols || oldAccents != m_accents)
        SetupKeys(KbShifted(this), m_symbols, m_accents);
    ShowAt(this, true, key.type, key.index);
}

#include "frontend/fetextrecord.h"
#include "frontend/fesprite.h"                  // g_feTextures
#include "track/texdict.h"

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

static __forceinline CFeKeyCell &KeyCell(CB3OnScreenKeyboardComponent *w, int i)
{
    return w->m_keys[i];
}

// FUNCTION: 0x000cfc70
// Measure callback of a key cell: its box size (width 0 for a key that is wider than its column, which must not widen it).
void FeKeyCellMeasure(CVec2 *out, int unused, CFeKeyCell *key)
{
    CFeKeyCell *cell = key;
    if (cell->fixedSize)
        *out = CVec2(0.0f, cell->box.size.y);
    else
        *out = cell->box.size;
}

// FUNCTION: 0x000cf510
// Draw callback of a key cell: the box behind it (in the usual colour of boxes, or in its own when the key is selected),
// then the key's label, and in the text field the blinking cursor.
// FeVec4Equal (0xCD780) must stay `extern inline`, and the order of its parameters and of DrawFeIconAnchored's
// (0x1C4510) must stay. `buf` is the table's textBuffer. A CFeTextRecord is laid out as the CFeStyledCell that DrawFeCellFitB takes.
void FeKeyCellDraw(CVec2 *pos, CVec2 *size, unsigned short *buf, CFeIconXform *xf, CFeKeyCell *key)
{
    CFeKeyCell *cell = key;
    if (!cell->enabled)
        return;
    CFeImageBox *box = &cell->box;
    if (FeVec4Equal(box->colour, g_keyNotSelectedColour))
        FeDrawKeyBox(pos, xf, size, &cell->box);
    else
        DrawFeIconAnchored(xf, box, pos, size);
    CVec2 p = *pos;
    p.x = cell->offset.x + p.x;
    p.y = cell->offset.y + p.y;
    if (cell->fixedSize)
        DrawFeCellFitB(&p, &cell->box.size, buf, xf, (CFeStyledCell *)&cell->text);
    else
        DrawFeCellFitB(&p, size, buf, xf, (CFeStyledCell *)&cell->text);
    float cx = cell->cursorOffset.x;
    if (cx != -1.0f) {
        p.x = cx + p.x;
        p.y = cell->cursorOffset.y + p.y;
        CFeTextRecord rec;
        rec = cell->text;
        UTF16 cursor[2];
        rec.m_text = cursor;
        Utf8ToUnicode("|", cursor, 2);                  // 0x003AC6C8
        DrawFeCellFitB(&p, size, buf, xf, (CFeStyledCell *)&rec);
    }
}

// FUNCTION: 0x000cf0d0 ?HighlightKey@CB3OnScreenKeyboardComponent@@QAEX_NUCFeIdPair@@@Z
// Highlights (highlight) or un-highlights the key at key.type / key.index (row, column): the key's background takes the
// selected colour and its text the selected text colour. The wide keys map to their first cell; the
// arrows (4,12)/(4,14) have their own cells; Shift/Caps Lock keep a faint highlight while latched
// (m_shift/m_capsLock); keys that may not be typed (m_keyEnabled is false) keep a quarter alpha.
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
            m_arrows[0].box.colour = g_feKeyHighlight;
            m_arrows[0].tint = g_frontEndShared.m_selected;
        } else if (key.type == 4 && key.index == 14) {
            m_arrows[1].box.colour = g_feKeyHighlight;
            m_arrows[1].tint = g_frontEndShared.m_selected;
        } else {
            KeyCell(this, key.type * COLUMNS + key.index).box.colour = g_feKeyHighlight;
            KeyCell(this, key.type * COLUMNS + key.index).text.m_colour = g_frontEndShared.m_selected;
        }
    } else if (key.type == 1 && key.index == 1 && m_shift) {
        KeyCell(this, 1 * COLUMNS + 1).box.colour = g_feKeyHighlight;
        KeyCell(this, 1 * COLUMNS + 1).box.colour.w = 0.25f;
        KeyCell(this, 1 * COLUMNS + 1).text.m_colour = g_frontEndShared.m_selected;
        KeyCell(this, 1 * COLUMNS + 1).text.m_colour.w = 0.5f;
    } else if (key.type == 2 && key.index == 1 && m_capsLock) {
        KeyCell(this, 2 * COLUMNS + 1).box.colour = g_feKeyHighlight;
        KeyCell(this, 2 * COLUMNS + 1).box.colour.w = 0.25f;
        KeyCell(this, 2 * COLUMNS + 1).text.m_colour = g_frontEndShared.m_selected;
        KeyCell(this, 2 * COLUMNS + 1).text.m_colour.w = 0.5f;
    } else if (key.type == 4 && key.index == 12) {
        m_arrows[0].box.colour = g_keyNotSelectedColour;
        m_arrows[0].tint = g_frontEndShared.colour;
    } else if (key.type == 4 && key.index == 14) {
        m_arrows[1].box.colour = g_keyNotSelectedColour;
        m_arrows[1].tint = g_frontEndShared.colour;
    } else {
        KeyCell(this, key.type * COLUMNS + key.index).box.colour = g_keyNotSelectedColour;
        KeyCell(this, key.type * COLUMNS + key.index).text.m_colour = g_frontEndShared.colour;
    }
    if (!m_keyEnabled[key.type * COLUMNS + key.index])
        KeyCell(this, key.type * COLUMNS + key.index).text.m_colour.w = 0.25f;
}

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

static __forceinline int KeyIndex(const CFeIdPair &key) { return key.type * CB3OnScreenKeyboardComponent::COLUMNS + key.index; }
static __forceinline bool KeyIs(const CFeIdPair &key, CFeIdPair o) { return key.type == o.type && key.index == o.index; }

// A cursor key (4,12) / (4,14): an unselected key with an arrow to the left or to the right.
static __forceinline void KbInitArrow(CB3OnScreenKeyboardComponent &k, int n, bool left)
{
    k.m_arrows[n].box.colour = g_keyNotSelectedColour;
    k.m_arrows[n].box.size = CVec2(29.0f, 29.0f);
    k.m_arrows[n].m_38 = 0;
    k.m_arrows[n].visible = true;
    k.m_arrows[n].pointsLeft = left;
    k.m_arrows[n].tint = g_frontEndShared.colour;
    k.m_arrows[n].arrowPivot = CVec2(0.5f, 0.5f);
}

// A button icon in column 0: drawn by DrawFeIcon from the glyph's texture and UVs. Must be a macro: an inline function
// loads the dictionary too early.
#define KbInitIcon(n_, dict_)                                          \
    do {                                                               \
        k.m_cells[KeyIndex(key)].draw = (void *)DrawFeIcon;              \
        k.m_cells[KeyIndex(key)].data = &k.m_icons[n_];                    \
        k.m_icons[n_].size = g_feKbIconSize[n_];                         \
        k.m_icons[n_].colour = g_feKbIconColour;                         \
        k.m_icons[n_].texture = (dict_)->Find(kKbIconTexture[n_]);       \
        k.m_icons[n_].uv0 = g_feGlyphUv[n_].min;                         \
        k.m_icons[n_].uv1 = g_feGlyphUv[n_].max;                         \
        k.m_icons[n_].pivot = CVec2(0.5f, 0.5f);                         \
    } while (0)

// FUNCTION: 0x000ce2b0 ?SetupTable@CB3OnScreenKeyboardComponent@@QAEXXZ
// Lays the keyboard out: the 5 x 15 grid (row/column metrics, per-cell callbacks), the four button-icon cells of column 0
// (L / R / black / white), the arrow cells (4,12) / (4,14) and every key cell's defaults; row 0 is the text field
// (cell (0,1), 516 wide, with the cursor). KeyIndex(key) must be written out everywhere, not kept in a variable.
void CB3OnScreenKeyboardComponent::SetupTable()
{
    CB3OnScreenKeyboardComponent &k = *this;
    k.m_table.rows = ROWS;
    k.m_table.cols = COLUMNS;
    k.m_table.rowMetrics = k.m_rows;
    k.m_table.colMetrics = k.m_columns;
    k.m_table.cells = k.m_cells;
    k.m_table.textBuffer = 0;
    k.m_table.maxSize = CVec2(-1.0f, -1.0f);
    k.m_rows[0].gap = 0.0f; k.m_rows[0].size = 29.0f; k.m_rows[0].flexible = false;
    k.m_rows[1].gap = 9.0f; k.m_rows[1].size = 29.0f; k.m_rows[1].flexible = false;
    k.m_rows[2].gap = 4.0f; k.m_rows[2].size = 29.0f; k.m_rows[2].flexible = false;
    k.m_rows[3].gap = 4.0f; k.m_rows[3].size = 29.0f; k.m_rows[3].flexible = false;
    k.m_rows[4].gap = 4.0f; k.m_rows[4].size = 29.0f; k.m_rows[4].flexible = false;
    k.m_columns[0].gap = 0.0f; k.m_columns[0].size = 29.0f; k.m_columns[0].flexible = false;
    k.m_columns[1].gap = 2.0f; k.m_columns[1].size = 76.0f; k.m_columns[1].flexible = false;
    CFeIdPair key;                              // type = row, index = column
    for (key.index = 2; key.index < 15; key.index++) {
        if (key.index == 1 || key.index == 12)
            k.m_columns[key.index].gap = 9.0f;
        else
            k.m_columns[key.index].gap = 4.0f;
        k.m_columns[key.index].size = 29.0f;
        k.m_columns[key.index].flexible = false;
    }
    for (key.type = 0; key.type < 5; key.type++) {
        for (key.index = 0; key.index < 15; key.index++) {
            // Row 0 is the text field alone, in cell (0,1); the wide keys leave the cells behind them unused.
            if (key.type == 0 && key.index != 1)
                k.m_keys[KeyIndex(key)].enabled = false;
            else if (key.type == 3 && key.index > 9 && key.index < 12)
                k.m_keys[KeyIndex(key)].enabled = false;
            else if (key.type == 4 && key.index > 2 && key.index < 8)
                k.m_keys[KeyIndex(key)].enabled = false;
            else if (key.type == 4 && key.index > 8 && key.index < 12)
                k.m_keys[KeyIndex(key)].enabled = false;
            else if (key.type == 2 && key.index == 11)
                k.m_keys[KeyIndex(key)].enabled = false;
            else if (key.index > 0)
                k.m_keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbShiftIcon))
                k.m_keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbCapsLockIcon))
                k.m_keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbSymbolsIcon))
                k.m_keys[KeyIndex(key)].enabled = true;
            else if (KeyIs(key, kKbAccentsIcon))
                k.m_keys[KeyIndex(key)].enabled = true;
            else
                k.m_keys[KeyIndex(key)].enabled = false;

            if (KeyIs(key, kFeKeyLeft) || KeyIs(key, kFeKeyRight)) {
                k.m_cells[KeyIndex(key)].draw = (void *)FeDrawArrowCell;
                if (key.index == 12) {
                    k.m_cells[KeyIndex(key)].data = &k.m_arrows[0];
                    KbInitArrow(k, 0, true);
                } else {
                    k.m_cells[KeyIndex(key)].data = &k.m_arrows[1];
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
                k.m_cells[KeyIndex(key)].draw = (void *)FeKeyCellDraw;
                k.m_cells[KeyIndex(key)].data = &k.m_keys[KeyIndex(key)];
            }

            k.m_cells[KeyIndex(key)].measure = (void *)FeKeyCellMeasure;
            k.m_keys[KeyIndex(key)].cursorOffset = CVec2(-1.0f, -1.0f);
            k.m_keys[KeyIndex(key)].fixedSize = false;
            k.m_keys[KeyIndex(key)].offset = CVec2(0.0f, 0.0f);
            k.m_keys[KeyIndex(key)].box.colour = g_keyNotSelectedColour;
            k.m_keys[KeyIndex(key)].text.m_colour = g_frontEndShared.colour;
            k.m_keys[KeyIndex(key)].text.m_pivot = CVec2(0.5f, 0.5f);
            k.m_keys[KeyIndex(key)].text.m_height = 25.0f;
            k.m_keys[KeyIndex(key)].text.m_font = g_graphicsManager.m_fontSmall;
            k.m_keys[KeyIndex(key)].text.m_style = 0;
            k.m_keys[KeyIndex(key)].text.m_text = k.m_labels[KeyIndex(key)];
            if (key.index == 1) {
                if (key.type == 0) {
                    // the text field
                    k.m_keys[KeyIndex(key)].text.m_height = 29.0f;
                    k.m_keys[KeyIndex(key)].text.m_pivot = CVec2(0.0f, 0.5f);
                    k.m_keys[KeyIndex(key)].box.size = CVec2(516.0f, 29.0f);
                    k.m_keys[KeyIndex(key)].fixedSize = true;
                    k.m_keys[KeyIndex(key)].offset = CVec2(5.0f, -1.0f);
                    k.m_keys[KeyIndex(key)].text.m_text = k.m_shownText;
                } else {
                    k.m_keys[KeyIndex(key)].box.size = CVec2(76.0f, 29.0f);
                }
            } else if (KeyIs(key, kFeKeySpace)) {
                k.m_keys[KeyIndex(key)].box.size = CVec2(194.0f, 29.0f);
                k.m_keys[KeyIndex(key)].fixedSize = true;
            } else if (KeyIs(key, kFeKeyDone)) {
                k.m_keys[KeyIndex(key)].box.size = CVec2(128.0f, 29.0f);
                k.m_keys[KeyIndex(key)].fixedSize = true;
            } else if (KeyIs(key, kFeKeyBackspace)) {
                k.m_keys[KeyIndex(key)].box.size = CVec2(95.0f, 29.0f);
                k.m_keys[KeyIndex(key)].fixedSize = true;
            } else {
                k.m_keys[KeyIndex(key)].box.size = CVec2(29.0f, 29.0f);
            }
        }
    }
    k.m_keys[1 * 15 + 1].text.m_text = g_textBank->strings[TEXT_KEY_SHIFT];      // Shift
    k.m_keys[2 * 15 + 1].text.m_text = g_textBank->strings[TEXT_KEY_CAPS_LOCK];      // Caps Lock
    k.m_keys[3 * 15 + 1].text.m_text = g_textBank->strings[TEXT_KEY_SYMBOLS];      // Symbols
    k.m_keys[4 * 15 + 1].text.m_text = g_textBank->strings[TEXT_KEY_ACCENTS];      // Accents
    k.m_keys[3 * 15 + 9].text.m_text = g_textBank->strings[TEXT_KEY_BACKSPACE];      // Backspace
    k.m_keys[4 * 15 + 2].text.m_text = g_textBank->strings[TEXT_KEY_SPACE];      // Space
    k.m_keys[4 * 15 + 8].text.m_text = g_textBank->strings[TEXT_KEY_DONE];      // Done
}

#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
SVec4Init g_feKeyHighlightData(0.39215687f, 0.07058824f, 0.101960786f, 1.0f); // 0x00407930
CVec2 g_onScreenKeyboardKeySize(29.0f, 29.0f);                      // 0x00407940 a key size; nothing reads it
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
CVec4F g_keyNotSelectedColour(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A33A0 the colour of a key that is not selected
