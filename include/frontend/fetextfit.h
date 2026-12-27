// 0xEC920 (recordlist.cpp): copies a menu string into one of the 9-character slots of a
// per-row string table and cuts it with a trailing "& " when it is wider than the box.
#ifndef FRONTEND_FETEXTFIT_H
#define FRONTEND_FETEXTFIT_H

// row=EAX, table=EDX (slots of 9 wide characters, slot 2*row + narrow + 15), the narrow flag and
// the text on the stack (ret 8). Returns the original text if it fits, else the cut copy.
const unsigned short * __stdcall FeFitText(unsigned short (*table)[9], int row, int narrow, const unsigned short *text);

// 0xEBE20 (recordlist.cpp): builds the arrow and label sprites of the goal
// list's rows. page=ECX, widget, count and the text array on the stack (ret 0xC).
class CB3TabbedDisplayComponent;
void __stdcall BuildTargetList(int page, CB3TabbedDisplayComponent *w, int count, const unsigned short *const *texts);

#endif
