// Stand-in for src/frontend/online/accountdetails.cpp's OnKeyboardDone (p490_fe): 0xF0CB0 CB3VOptionsSelectComponent::SetItemValue,
// this=EDX, item=ECX, on on the stack, ret 4 (same shape as the CB3OnlineGameOptionsPageStorage stand-in).
// esc69: SetItemValue has one out-of-line form now, (int item, int on) (the bool form is a forceinline
// forwarder in include/frontend/voptionsselect.h), so its only stand-in is the one in accountdetails.dob.cpp.
#include "frontend/online/createaccount.h"
#include "frontend/voptionsselect.h"
