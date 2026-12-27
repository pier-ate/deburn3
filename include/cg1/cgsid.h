// CgsID, a short name packed into 64 bits, and its text: up to 12 characters in base 40, first
// character most significant, padded with zero digits. Digits: 0 = space/end, 1 '-', 2 '/',
// 3-12 '0'-'9', 13-38 'A'-'Z' (lower case folds onto the same digits), 39 '_'.
#ifndef CG1_CGSID_H
#define CG1_CGSID_H

#include "core/defs.h"

enum { CGSID_MAX_CHARS = 12 };

CgsID CgsIDFromString(const char *name);                    // 0x1AEAA0 (name=EAX)
void  CgsIDToString(CgsID id, char *buf);                   // 0x1AECC0 (buf=EDI), 12 chars + NUL
void  CgsIDToTrimmedString(CgsID id, char *buf);            // 0x1AED30 (buf=EAX), trailing spaces cut

#endif
