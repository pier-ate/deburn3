# Matching notes: include/frontend/freeroot.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

FreeRootInline: FeFreeRootSprite 0x1C1610 with the first level of CGt2dFrame::FreeChildren 0x1C1740 expanded, for the
widget Release functions where the game has the whole body in line (0xC5670, 0xD9860, 0xBF860). The whole-program
link calls the out-of-line FeFreeRootSprite there, hence the __forceinline copy (i5w, i5x). Same behaviour.

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push
