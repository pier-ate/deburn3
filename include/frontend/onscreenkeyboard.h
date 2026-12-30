// CB3OnScreenKeyboardComponent: the on-screen keyboard for typing names, passwords and messages (g_widgetMgr+0x0F40, size 0x3220).
#ifndef FRONTEND_ONSCREENKEYBOARD_H
#define FRONTEND_ONSCREENKEYBOARD_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/unicode.h"                // UTF16
#include "core/vec4.h"
#include "cg1/fenode.h"                 // CFeIconData, CFeImageBox
#include "frontend/fetextrecord.h"
#include "frontend/fegrid.h"
// The parameters must stay in the order b, a.
bool FeVec4Equal(const CVec4 &b, const CVec4 &a);   // 0xCD780 (a=EAX, b=ECX): true when b - a is all zero

// A {row, column} pair that names a key of the keyboard. The special keys are listed at 0x3973C4.
struct CFeIdPair
{
    int row;
    int column;
    bool Is(CFeIdPair o) const;         // 0xCD7D0 (this=EAX, the pair by value on the stack, ret 8)
};
// Must stay ten separate objects, not an array or one struct.
extern const CFeIdPair kFeKeyShift;     // 0x003973C4 (1,1)
extern const CFeIdPair kFeKeyCapsLock;  // 0x003973CC (2,1)
extern const CFeIdPair kFeKeySymbols;   // 0x003973D4 (3,1)
extern const CFeIdPair kFeKeyAccents;   // 0x003973DC (4,1)
extern const CFeIdPair kFeKeyBackspace; // 0x003973E4 (3,9)
extern const CFeIdPair kFeKeySpace;     // 0x003973EC (4,2)
extern const CFeIdPair kFeKeyDone;      // 0x003973F4 (4,8)
extern const CFeIdPair kFeKeyLeft;      // 0x003973FC (4,12)
extern const CFeIdPair kFeKeyRight;     // 0x00397404 (4,14)
extern const CFeIdPair kFeKey2_11;      // 0x0039740C (2,11)

// 0xCF640 (box=EAX, cellSize=ECX, pos and xf on the stack, caller-pop): draws the box behind a key that is not selected, in the
// usual box colour, at pos + cellSize * pivot, transformed by `xf` (0x1C4510, DrawFeIconAnchored, draws it in its own colour).
// The parameters must stay in this order.
void FeDrawKeyBox(const CVec2 *pos, const CFeIconXform *xf, const CVec2 *cellSize, const CFeImageBox *box);

// A cursor key, drawn by 0xCF820: the box behind it, then the arrow's colour and place and two flags.
struct CFeArrowCell
{
    CFeImageBox box;                    // +0x00 its colour g_keyNotSelectedColour (all zero) = not selected: the usual box colour
    CVec4 tint;                         // +0x20 colour of the arrow
    CVec2 arrowPivot;                   // +0x30 the middle of the arrow in units of size (0.5, 0.5)
    char  m_38;                         // +0x38 no reader found
    bool  visible;                      // +0x39
    bool  pointsLeft;                   // +0x3A or to the right
};
// 0xCF820 (a draw callback, no direct callers; stack args, caller-pop): draws
// the cell through FeDrawKeyBox / DrawFeIconAnchored, then its three-point arrow with
// Draw2DStrip. The third argument is unused.
void FeDrawArrowCell(const CVec2 *pos, const CVec2 *size, int unused, const struct CFeIconXform *xf,
                     const CFeArrowCell *cell);

// One key: its text, the box behind it (a zero colour = the usual colour of boxes, else the key is selected), and where the
// text and the cursor stand.
struct CFeKeyCell
{
    CFeTextRecord text;                 // +0x00
    CFeImageBox   box;                  // +0x50
    CVec2         offset;               // +0x70 of the text
    CVec2         cursorOffset;         // +0x78 of the '|' that marks the cursor in the text (-1 = none; only the text field has one)
    bool          fixedSize;            // +0x80 measure as (0, size.y) / draw with box.size
    bool          enabled;              // +0x81
    char          m_pad82[0x90 - 0x82];
};
typedef char CheckSize_CFeKeyCell[sizeof(CFeKeyCell) == 0x90 ? 1 : -1];

class CB3OnScreenKeyboardComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xCDCB0
    void Release();                     // 0xCDD80
    void Show(bool show, int arg);    // 0xCDDD0 (this ECX, show AL, arg on the stack, ret 4); `arg`: 8 pixels higher (the lobby's chat)

    void SetupKeys(unsigned char shifted, bool symbols, bool accents);   // 0xCED80 (this, symbols and accents on the stack, shifted=AL, ret 0xC)
    void PressKey(CFeIdPair key);                // 0xCF2E0 (this=EAX, the pair by value on the stack, ret 8)
    void HighlightKey(bool highlight, CFeIdPair key);     // 0xCF0D0 (this=ESI, highlight=AL, the pair by value on the stack, ret 8)
    // The text to start with; `flag` = m_replaceText.
    void SetText(const UTF16 *text, bool flag);     // 0xD0060 (this on the stack, text=ECX, flag on the stack, ret 8)
    void SetTextUtf8(const char *text, bool flag);  // 0xD0020 (this on the stack, text=EDX, flag on the stack, ret 8)
    // The pad's shortcuts, which press a special key without moving to it: left trigger = shift, right trigger = caps lock,
    // black = symbols, white = accents; SelectNext.. moves to the next key. All this=EAX.
    void PressShift();                              // 0xCDF80
    bool Prepare();                              // 0xCD7F0 (this=ECX, kept)
    void SelectNextLeft();                              // 0xCE080
    void SelectNextRight();                              // 0xCE140
    void SelectNextUp();                              // 0xCE200
    void SelectNextDown();                              // 0xCE250
    void PressCapsLock();                             // 0xCDFC0 (this=EAX)
    void PressSymbols();                             // 0xCE000 (this=EAX)
    void PressAccents();                             // 0xCE040 (this=EAX)
    void SetAllowableCharacters(int textId);                     // 0xD0120 (this=ECX, textId=EAX)
    void MoveCursorRight();                              // 0xCFDE0 (this=EBX): one character on in the text
    void AddCharToString(unsigned short key);            // 0xCFA90 (this=ESI, key on the stack, ret 4): one key press of the text entry
    void MoveCursorLeft();                              // 0xCFCC0 (this=EBX): one character back
    void SetupTable();                              // 0xCE2B0 (this=EDI, caller-pop)
    void PlaceTextCursor();                              // 0xCFF40 (this=ESI): places or hides the '|' in the text field
    bool PrepareObjects(char arg);                      // 0xCDAD0 (this=EBX, arg on the stack, ret 4)

    enum { ROWS = 5, COLUMNS = 15, KEYS = ROWS * COLUMNS };     // row 0 is the text field, column 0 the button icons

    int           m_cursor;             // +0x0C position in m_text
    CFeIdPair     m_selectedKey;               // +0x10 the selected key
    unsigned char m_shift;                 // +0x18 one-shot shift, 0 / 1 (must stay a byte, not a bool)
    bool          m_capsLock;                 // +0x19 caps lock
    bool          m_symbols;                 // +0x1A
    bool          m_accents;                 // +0x1B
    bool          m_masked;             // +0x1C the text is shown as asterisks
    bool          m_replaceText;        // +0x1D the first key pressed replaces the whole text
    bool          m_cursorShown;        // +0x1E the bright half of the cursor's blinking
    float         m_blinkTime;          // +0x20
    char          m_pad24[4];
    CFeGrid       m_table;              // +0x28
    CFeSpriteDef *m_panel;                 // +0x48 on layer m_layer
    CFeSpriteDef *m_tableSprite;                 // +0x4C on layer m_layer + 1
    CFeGridMetric m_rows[ROWS];         // +0x50
    CFeGridMetric m_columns[COLUMNS];   // +0x8C
    CFeGridCell   m_cells[KEYS];        // +0x140
    char          m_pad4C4[0x4D0 - 0x4C4];
    CFeIconData   m_icons[4];           // +0x4D0 the button icons in column 0
    CFeKeyCell    m_keys[KEYS];         // +0x5D0
    CFeArrowCell  m_arrows[2];          // +0x3000 cursor left / right
    bool          m_keyEnabled[KEYS];   // +0x3080 false = may not be typed
    UTF16        *m_windowStart;        // +0x30CC the first visible character of m_text
    UTF16        *m_windowEnd;          // +0x30D0 the one behind the last visible
    UTF16        *m_text;               // +0x30D4 what was typed
    UTF16        *m_shownText;          // +0x30D8 as it is drawn
    UTF16        *m_labels[KEYS];       // +0x30DC the character on each key
    int           m_allowedTextId;      // +0x3208 the text that holds the characters that may be typed
    int           m_maxLength;          // +0x320C with the terminator: one character less can be typed
    unsigned __int64 m_savedPrompts;    // +0x3210 the button prompts before the keyboard was shown
    int           m_savedArrows;       // +0x3218 and their PADARROW_ arrows
    char          m_pad321C[4];
};
typedef char CheckSize_CB3OnScreenKeyboardComponent[sizeof(CB3OnScreenKeyboardComponent) == 0x3220 ? 1 : -1];
typedef char CheckOffs_CB3OnScreenKeyboardComponent[offsetof(CB3OnScreenKeyboardComponent, m_keys) == 0x5D0 &&
                                                    offsetof(CB3OnScreenKeyboardComponent, m_labels) == 0x30DC ? 1 : -1];

#endif
