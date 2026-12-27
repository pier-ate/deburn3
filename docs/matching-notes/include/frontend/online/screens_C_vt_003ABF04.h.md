# Matching notes: include/frontend/online/screens_C_vt_003ABF04.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x00467760: the results board's cell callbacks, 9 rows x 5 columns of {draw, size, record} (InitBoardLayout's
grid->steps; filled by C_vt_003ABF04/ABF84, screens_008/026/030). esc491: one type for every user (the full
link had three manglings: SFeStep[5], SFeStep026[5], SCellCb*).

q17x: the board's rows and columns, and the style template of its texts: one type each for every user, as SFeStep (each
type is part of the object's decorated name, so three types were three objects in the link).
