// 0xEC920 (recordlist.cpp): copies a player's name into one of the 9-character slots of the list's
// m_fittedNames and cuts it with an ellipsis when it is wider than its column.
#ifndef FRONTEND_FETEXTFIT_H
#define FRONTEND_FETEXTFIT_H

// row=EAX, table=EDX (the widget as slots of 9 wide characters, slot 2*row + column + 15), the column (0 or 1) and
// the text on the stack (ret 8). Returns the original text if it fits, else the cut copy.
const unsigned short * __stdcall FeFitText(unsigned short (*table)[9], int row, int column, const unsigned short *text);

// 0xEBE20 (recordlist.cpp): builds the icon and text sprites of a trophy's
// five targets. page=ECX, widget, count and the text array on the stack (ret 0xC).
class CB3TabbedDisplayComponent;
void __stdcall BuildTargetList(int page, CB3TabbedDisplayComponent *w, int count, const unsigned short *const *texts);

#endif
