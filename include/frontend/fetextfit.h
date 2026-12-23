// 0xEC920 (widgets_007, p16_fe): copies a menu string into one of the 9-character slots of a
// per-row string table and cuts it with a trailing "& " when it is wider than the box.
#ifndef FRONTEND_FETEXTFIT_H
#define FRONTEND_FETEXTFIT_H

// row=EAX, table=EDX (slots of 9 wide characters, slot 2*row + narrow + 15), the narrow flag and
// the text on the stack (ret 8). Returns the original text if it fits, else the cut copy.
const unsigned short * __stdcall FeFitText(unsigned short (*table)[9], int row, int narrow, const unsigned short *text);

// 0xEBE20 (widgets_007, p467_fe; placeholder name): builds the arrow and label sprites of the goal
// list's rows. page=ECX, widget, count and the text array on the stack (ret 0xC).
class C_vt_003AB520;
void __stdcall Func_EBE20(int page, C_vt_003AB520 *w, int count, const unsigned short *const *texts);

extern float g_feTextLimit;           // 0x00571BC8 (box width, 20-unit pixels)
extern float g_feTextLimitNarrow;      // 0x00571B6C

#endif
