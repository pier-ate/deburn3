// f40d (f40b's form, harness/frontend/screens/screens_008.drv.cpp): IntToWStr 0x1B2EF0 as the game has it, the real
// body (src/cg1/string/string_001.cpp, MATCH; common/inttowstr_leaf.h holds the copy) linked as an `extern inline`
// COMDAT: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops). A COMDAT callee is clobber-all
// for its callers (esc514), so no CLOB_XMM_ALL() / opaque call is needed; as a plain function the same body cost
// 0x755E0 136 (COMDAT: 4).
// Include once per harness build, in a file that has UTF16 and the declaration (cg1/wstring.h) in scope and that
// does not include common/inttowstr_leaf.h itself.
#pragma once

#ifndef INTTOWSTR_REAL_BODY
#define INTTOWSTR_REAL_BODY
#endif
extern inline UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator);
#include "common/inttowstr_leaf.h"
