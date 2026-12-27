# Matching notes: src/app/discerror.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 29 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
The two lines per language (p5x: constant arrays; the game keeps them in the block of file-level constants, 0x384B48-0x384D8C).

## 0x000214B0 ShowDiscError

t2x: a member that stores its own `this`. VC keeps the address of an object reached through an inlined member's `this` apart
from `&g_dvdDevice`, so the two stores do not share a register (0x217D4, 0x217F7).

## 0x00021790 WaitDiscReady

h17c: g_411DC0 exported in the link (what a config/data_cppescape.csv row does): link score 24 -> 29, so no such row.
FUNCTION: 0x00021790
t2x 11 -> 0: g_defaultDevice is stored by an inline member (MakeDefault). Older notes (m8r, 16 forms: BLOCK_BORDER 11-16, equal arms 11, dead CVec2 19. Only &g_dvdDevice differs: ours keeps it in ESI for the +0x7BFC and g_defaultDevice stores, the game uses immediates; tried: store moved after each statement, chained store, CFileDevice-typed and volatile stores, a dvd pointer local, no callback stores, a real /GL g_dvdDevice definition, esc90: inline helpers for the callback pair and the g_defaultDevice store, a slot-pointer form; re-reading g_defaultDevice from +0x7BFC drops the CSE but adds a load; sv50_09: int-typed store, if-chain, Init through the +0x7BFC pointer, unrolled rw-file stores, g_defaultDevice before the callbacks, case order, a fuller Init stand-in body (all equal or worse; the XBE has no data copy of 0x3F9040, so no folded pointer global); suspect: one of the 3 constant uses is not a use of the same expression in the game (count-of-uses heuristic, RULES esc17); best score 4 rows. esc331 (score 11 after esc329's g_57BB38 re-escape): the ESI CSE of &g_dvdDevice over the two stores is still the only difference (3 operand rows + the extra mov); class: constant-address CSE, not re-tried; f7c: ours CSEs only the two stores (Init's `mov eax` stays an immediate in both builds), ESI and EDI are free at that point in the game too, so the game's two stored values are not one expression; driver object first 11; f38j: either store removed = no hoist (5 = the missing row only), both stores with no Init call still hoist (into EAX), so two equal stored addresses always share a register here; a second extern name aliased to g_dvdDevice for one store scores 0 (diagnostic only: two names for one object are forbidden, esc644); a cross-module `CDvdDevice *const` global is folded early and hoisted again (11); static_cast to the base 11, a `CDvdDevice *&` slot 13, the +0x7BFC store after Init 14, g_dvdDevice as a member of a larger object 11-13)
Start-up step (race=EBX), by the boot state at +0x2E1F8: 1 or 0x18 resets the input object first; then
(1, 2 or 0x18) the DVD device "dvd:" with ShowDiscError as its error callback, RenderWare's file system,
the "rw:" device, the file callbacks RW uses, and the sound manager; the state becomes 3. Always true.

`static_cast<CDefaultDvdDevice &>(g_dvdDevice).MakeDefault();`
t2x

## 0x000218A0 CInput::InitDevices

The file devices and the drive's file slots. (q33x: from core/objdata.cpp, the constant data of row 29; the next two from game/gameobj.cpp.)
