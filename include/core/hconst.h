// Header-constant blocks H1-H7 (docs/research/xcu-segmentation.md, build/map/xcu_blocks.csv).
//
// Almost every game .cpp includes a chain of small headers that each define a few float
// "constants". In the binary every including TU gets its own .bss copy of each value with a
// dynamic initialiser in .CRT$XCU, emitted in definition order, and code loads the TU's copy
// (e.g. `mov edx,[0x54F884]; push edx` at 0x51708) instead of folding it. A `const float` with a
// literal initialiser is folded by the front end (`push 0x41D80000`), so the values are written
// as non-const `static float`s (pilot-hud.md rule 9). Copies of another constant give the
// copy-of-a-copy initialisers (`movss xmm0,[kA]; movss [kB],xmm0`).
//
// H1-H5 are separate headers: their relative order varies between TUs (`H2 H1`, `H4 H5` vs
// `H5 H4`). H6 always follows H4 and H7 always follows H6. Each TU includes the blocks in the
// order its .CRT$XCU segment shows (column header_blocks of build/map/xcu_segments.csv); that
// order decides the initialiser order, and the names decide the .bss permutation, so keep the
// names stable once they are confirmed.
//
// This header is the most common profile, `H1 H2 H3 H5 H4` (153 TUs; 126 more add H6, 86 add
// H6 H7). TUs with another profile include the blocks from include/core/hconst/ directly.
// All names are placeholders except where the value's meaning is obvious.
#ifndef CORE_HCONST_H
#define CORE_HCONST_H

#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"

#endif
