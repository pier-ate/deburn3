// Out-of-line copies of the split-screen layout helpers (config/tu_split.csv tu 432,
// 0x1587E0-0x158920). The helpers are header inlines (include/camera/screenlayout.h): the caller
// at 0xE1323 inlines GetLayoutBoxPos. So this "TU" is the head of the module whose own code
// starts at 0x158920.
#include "core/defs.h"
#include "camera/screenlayout.h"

// FUNCTION: 0x001587e0 ?GetLayoutPoint@@ (NONMATCHING: index addressing)
// The game computes the byte offset once (`shl ecx,2`) and loads [ecx+table], [ecx+table+2]; every
// shape tried (field access, pointer, reference, short[][2], byte-offset cast) uses [ecx*4+table].
HEADER_INLINE(CVec2 GetLayoutPoint(int layout, int index))

// FUNCTION: 0x00158840 ?GetLayoutBoxPos@@
HEADER_INLINE(CVec2 GetLayoutBoxPos(int layout, int index))

// FUNCTION: 0x001588a0 ?GetLayoutBoxEnd@@ (NONMATCHING: index passed on the stack, not in EDX)
// The harness keeps the index on the stack (ret slot EAX, layout ECX as in the game), which shifts
// the register allocation and load order; the multiply split and the arithmetic otherwise agree.
HEADER_INLINE(CVec2 GetLayoutBoxEnd(int layout, int index))
