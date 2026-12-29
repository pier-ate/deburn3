// Helpers of the front-end screen src/frontend/screens/drivermenu.cpp (0x7BDD0-0x7CD40).
#ifndef FRONTEND_DRIVERMENU_H
#define FRONTEND_DRIVERMENU_H

// 0x7CC90 (args=EAX; out, format and rest on the stack, caller-pop): writes `format` into `out`, with the number at `args`
// for its %1 and the number at `rest` for its %2.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest);

// 0x7BDD0 (cdecl): writes "count/total" (TEXT_N_OF_M) into `out`; the two ints follow as the variadic arguments.
void FormatCountOf(unsigned short *out, ...);

#endif
