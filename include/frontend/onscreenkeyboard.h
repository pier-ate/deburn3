// CB3OnScreenKeyboardComponent: the on-screen keyboard for typing names and messages (g_widgetMgr+0x0F40, size 0x3220).
#ifndef FRONTEND_ONSCREENKEYBOARD_H
#define FRONTEND_ONSCREENKEYBOARD_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/unicode.h"                // UTF16
#include "core/vec4.h"
// The parameters must stay in the order b, a.
bool FeVec4Equal(const CVec4 &b, const CVec4 &a);   // 0xCD780 (a=EAX, b=ECX): true when b - a is all zero

// A {row, column} pair that names a key of the keyboard. The special keys are listed at 0x3973C4.
struct CFeIdPair
{
    int type;
    int index;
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

// The cell drawn by 0xCF820 (an image/text box at +0, then a
// tint, the arrow offset and two flags). +0x10/+0x18 are the SFeScaledText / CFeImageBox view.
struct CFeArrowCell
{
    CVec4 colour;                       // +0x00 compared against g_textCellColour: equal = text cell
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
    CVec4 tint;                         // +0x20
    CVec2 arrowScale;                   // +0x30 the arrow's offset in units of size
    char  m_38;
    bool  visible;                      // +0x39
    bool  pointsRight;                  // +0x3A
};
// 0xCF820 (a draw callback, no direct callers; stack args, caller-pop): draws
// the cell through FeDrawScaledText / DrawFeIconAnchored, then its three-point arrow with
// Draw2DStrip. The third argument is unused.
void FeDrawArrowCell(const CVec2 *pos, const CVec2 *size, int unused, const struct CFeIconXform *xf,
                     const CFeArrowCell *cell);

class CB3OnScreenKeyboardComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xCDCB0
    void Release();                     // 0xCDD80
    void Show(bool show, int arg);    // 0xCDDD0 (this ECX, show AL, arg on the stack, ret 4)

    void SetupKeys(unsigned char flag, bool a, bool b);   // 0xCED80 (this, a and b on the stack, flag=AL, ret 0xC)
    void PressKey(CFeIdPair page);                // 0xCF2E0 (this=EAX, the pair by value on the stack, ret 8)
    void HighlightKey(bool flag, int type, int index); // declared, but defined nowhere: use the form below
    void HighlightKey(bool flag, CFeIdPair page);     // 0xCF0D0 (this=ESI, flag=AL, the pair by value on the stack, ret 8)
    void SetText(const UTF16 *text, bool flag);     // 0xD0060 (this on the stack, text=ECX, flag on the stack, ret 8)
    void SetTextUtf8(const char *text, bool flag);  // 0xD0020 (this on the stack, text=EDX, flag on the stack, ret 8)
    // Page selectors, all this=EAX.
    void SelectShift();                              // 0xCDF80
    bool Func_CD7F0();                              // 0xCD7F0 (this=ECX, kept)
    void SelectNextLeft();                              // 0xCE080
    void SelectNextRight();                              // 0xCE140
    void SelectNextUp();                              // 0xCE200
    void SelectNextDown();                              // 0xCE250
    void SelectCapsLock();                             // 0xCDFC0 (this=EAX)
    void SelectSymbols();                             // 0xCE000 (this=EAX)
    void SelectAccents();                             // 0xCE040 (this=EAX)
    void SetAllowableCharacters(int value);                     // 0xD0120 (this=ECX, value=EAX)
    void MoveCursorRight();                              // 0xCFDE0 (this=EBX): adds a text line
    void AddCharToString(unsigned short key);            // 0xCFA90 (this=ESI, key on the stack, ret 4): one key press of the text entry
    void MoveCursorLeft();                              // 0xCFCC0 (this=EBX): takes a character off the shown text
    void SetupTable();                              // 0xCE2B0 (this=EDI, caller-pop)
    void PlaceTextCursor();                              // 0xCFF40 (this=ESI): redraws the text
    bool Prepare(char arg);                      // 0xCDAD0 (this=EBX, arg on the stack, ret 4)

    char          m_0C[0x10 - 0x0C];
    CFeIdPair     m_page;               // +0x10
    unsigned char m_shift;                 // +0x18 one-shot shift, 0 / 1 (must stay a byte, not a bool)
    bool          m_capsLock;                 // +0x19 caps lock
    bool          m_symbols;                 // +0x1A
    bool          m_accents;                 // +0x1B
    char          m_1C[0x48 - 0x1C];
    CFeSpriteDef *m_panel;                 // +0x48 on layer m_layer
    CFeSpriteDef *m_tableSprite;                 // +0x4C on layer m_layer + 1
    char          m_50[0x3208 - 0x50];
    int           m_allowedTextId;               // +0x3208
    char          m_320C[0x3220 - 0x320C];
};

#endif
