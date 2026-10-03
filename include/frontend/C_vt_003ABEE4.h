// Helpers of the front-end screen TU src/frontend/screens/C_vt_003ABEE4.cpp (0x7BDD0-0x7CD40).
#ifndef FRONTEND_C_VT_003ABEE4_H
#define FRONTEND_C_VT_003ABEE4_H

// 0x7CC90 (args=EAX; out, format and the list of further arguments on the stack, caller-pop):
// formats `format` with the integer arguments at `args` into `out` (not decompiled).
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest);

// 0x7BDD0: cdecl, variadic in the original callers (out, value, 0xAD): formats text id 0x3B5 of
// the bank; `rest` of FormatTextArgs points at the second variadic argument.
void FormatBankText(unsigned short *out, ...);

#endif
