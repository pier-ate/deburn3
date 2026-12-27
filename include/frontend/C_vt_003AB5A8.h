// Widget CB3OnScreenKeyboardComponent (g_widgetMgr+0x0F40, size 0x3220). Only the fields the decompiled
// functions use are named. (Included by widgetmgr.h.)
#ifndef FRONTEND_C_VT_003AB5A8_H
#define FRONTEND_C_VT_003AB5A8_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/unicode.h"                // UTF16
#include "core/vec4.h"
// esc661: declared (b, a): both game sites load a (EAX) before b (ECX), and arguments are set up right to left (R9).
bool FeVec4Equal(const CVec4 &b, const CVec4 &a);   // 0xCD780 (a=EAX, b=ECX): true when b - a is all zero

// r2_fe (added): a {type, index} pair identifying a page. The game keeps the five pairs at
// 0x3973C4 (kFeKeyShift on: (1,1) (2,1) (3,1) (4,1) then (3,9) (4,2) (4,8) (4,12) (4,14) (2,11)).
struct CFeIdPair
{
    int type;
    int index;
    bool Is(CFeIdPair o) const;         // 0xCD7D0 (this=EAX, the pair by value on the stack, ret 8; m55x: was two ints)
};
// m55x: the special keys are separate named pairs, not an array: a load of an array element waits for every earlier store
// through a pointer, a load of a named object (or of a member of one) does not, and 0xCF2E0 stores m_18 behind the loads.
// (q37x) Ten objects, not one struct of ten: the run begins at 4 mod 8, and an object of 64 bytes or more stands on 8 bytes.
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

// p367_fron (added; placeholder names): the cell drawn by 0xCF820 (an image/text box at +0, then a
// tint, the arrow offset and two flags). +0x10/+0x18 are the SFeScaledText / CFeImageBox view.
struct CFeArrowCell
{
    CVec4 colour;                       // +0x00 compared against g_fe_4A33A0: equal = text cell
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
    CVec4 tint;                         // +0x20
    CVec2 arrowScale;                   // +0x30 the arrow's offset in units of size
    char  m_38;
    bool  visible;                      // +0x39
    bool  pointsRight;                  // +0x3A
};
// 0xCF820 (a draw callback, no direct callers; stack args, caller-pop; `and esp,-16` frame): draws
// the cell through FeDrawScaledText / DrawFeIconAnchored, then its three-point arrow with
// Draw2DStrip. The third argument is unused.
void FeDrawArrowCell(const CVec2 *pos, const CVec2 *size, int unused, const struct CFeIconXform *xf,
                     const CFeArrowCell *cell);

class CB3OnScreenKeyboardComponent : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xCDCB0
    void Release();                     // 0xCDD80
    // 0xCED80 (this, a and b on the stack, flag=AL, ret 0xC): Func_CED80B below (esc54 removed the int view).
    void Func_CDDD0(bool show, int arg);    // 0xCDDD0 (this ECX, show AL, arg on the stack, ret 4) (W4C: added)

    // r2_fe (added) members. Names are placeholders.
    // 0xCED80 with its true signature (a and b are bool: callers load them `xor reg,reg; mov reg8,[x]`).
    void Func_CED80B(unsigned char flag, bool a, bool b);
    void Func_CF2E0(CFeIdPair page);                // 0xCF2E0 (this=EAX, the pair by value on the stack, ret 8; g5: was two ints read through &type, undefined)
    void Func_CF0D0(bool flag, int type, int index); // 0xCF0D0 (this=ESI, flag=AL, type/index on the stack, ret 8)
    void Func_CF0D0(bool flag, CFeIdPair page);     // 0xCF0D0 (i2x: the page id is one by-value pair; the int form is no longer defined)
    void SetText(const UTF16 *text, bool flag);     // 0xD0060 (this on the stack, text=ECX, flag on the stack, ret 8)
    void SetTextUtf8(const char *text, bool flag);  // 0xD0020 (this on the stack, text=EDX, flag on the stack, ret 8)
    // r53 (added; placeholder names): page selectors, all this=EAX.
    void Func_CDF80();                              // 0xCDF80
    bool Func_CD7F0();                              // 0xCD7F0 (this=ECX, kept; p52_hot)
    void Func_CE080();                              // 0xCE080
    void Func_CE140();                              // 0xCE140
    void Func_CE200();                              // 0xCE200
    void Func_CE250();                              // 0xCE250
    void SelectPage2();                             // 0xCDFC0 (this=EAX)
    void SelectPage3();                             // 0xCE000 (this=EAX)
    void SelectPage4();                             // 0xCE040 (this=EAX)
    void Func_D0120(int value);                     // 0xD0120 (this=ECX, value=EAX)
    void Func_CFDE0();                              // 0xCFDE0 (this=EBX; not decompiled: adds a text line)
    void Func_CFA90(unsigned short key);            // 0xCFA90 (this=ESI, key on the stack, ret 4): one key press of the text entry
    void Func_CFCC0();                              // 0xCFCC0 (this=EBX): takes a character off the shown text
    void Func_CE2B0();                              // 0xCE2B0 (this=EDI, caller-pop; not decompiled; p288_fron)
    void Func_CFF40();                              // 0xCFF40 (this=ESI; not decompiled: redraws the text)
    bool Func_CDAD0(char arg);                      // 0xCDAD0 (this=EBX, arg on the stack, ret 4; realigns the stack to 16)

    char          m_0C[0x10 - 0x0C];
    CFeIdPair     m_page;               // +0x10
    unsigned char m_18;                 // +0x18 one-shot shift, 0 / 1 (m55x: a byte, not a bool: 0xCF2E0 stores the int result of its toggle)
    bool          m_19;                 // +0x19 caps lock
    bool          m_1A;                 // +0x1A
    bool          m_1B;                 // +0x1B
    char          m_1C[0x48 - 0x1C];
    CFeSpriteDef *m_48;                 // +0x48 on layer m_layer
    CFeSpriteDef *m_4C;                 // +0x4C on layer m_layer + 1
    char          m_50[0x3208 - 0x50];
    int           m_3208;               // +0x3208
    char          m_320C[0x3220 - 0x320C];
};

#endif
