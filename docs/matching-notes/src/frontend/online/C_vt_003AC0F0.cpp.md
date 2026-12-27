# Matching notes: src/frontend/online/C_vt_003AC0F0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(Func_ACB90's notes while it differed: 711 (w34a, was 1463; skeleton 564 -> 131: the table's records as named fields of a view struct SOnlineTable3AC0F0 over the screen instead of RawAt offsets and a rows/cols pointer (the game stores [esi+disp], never a base register); the four UV dwords copied per CVec2 member (a CFeUVRect assignment made a `lea ecx` copy); the cell grid indexed [row][col] per use with the col 0/1 Find+test inside their arms and drawText stored first for rows >= 1 (the game's grid loop now agrees structurally); the driver escapes &g_graphicsManager.m_fontSmall (the game reloads [0x4D6188] for every label: 1203 -> 711). Left: store order of the prologue (game: cell/ext pointers interleaved with the column extents 7/10/10/464 first), stack slots (game frame 0x38, five CVec2 temp pairs; ours 0x28), the bool the game stores to [esp+0x17] after `BuddyRosterIsAsked(e) == 1` (dec/neg/sbb/inc, then jne), xmm register homes). Earlier: the game loads the constants (24, 1, 21, 7, 10, 464) into xmm0-xmm6 up front, writes the row/column extents and every label/icon in one interleaved run; tried: rolled vs unrolled row extents, title position written twice)

## 0x000AB850 OnlineFriendsActivate

FUNCTION: 0x000ab850?OnlineFriendsActivate@@YA_NPAX@Z (MATCH i9o, 8 -> 0: SetListPos, position first, the count an int
parameter. Older: f38u (all 8 or worse): the count read through a bit-field view (signed 8, unsigned 18), an enum cast, a bool view, a wchar_t cast, `& 0xFFFF`, pos + count as one dword store 11; w54b:`list` at the top / first local 8, count direct on self + list for pos 8 (the 16-bit `movzx cx` stays), pos and count both direct 16 (`mov eax,esi` moves above the count store, so the count takes ECX), pos direct + list late 14; the g_textBank load rotation (game ECX/EDX/EAX, ours EDX/EAX/ECX) follows the count's register; only the count load/store register (game movzx eax,byte + mov [..+0xca6],ax; ours movzx cx,byte + cx) and the g_textBank load registers after CloseWidgets (game ecx/edx/eax, ours edx/eax/ecx); tried: a CFeListPos* local (fixed the mov eax,esi placement, 16->8), int/unsigned int/unsigned short count locals, pos-first order (worse), an int-param forceinline ResetListPos helper (same), a non-constant return in the Func_CD7F0 stand-in (same); esc274: an int-returning count getter (same), &g_textBank escaped (same), g_fe_57C390 unescaped (62); in both spots ours avoids the register the next call pins (EAX for CloseWidgets' this, EAX/ECX for SetText) and the game does not; suspect: register preference, maybe a SetText stand-in convention detail; esc324: a second driver call site like the game's tail jump 0x6EA28 (callsiteaudit: game 2 sites, ours 1) = same 8; the game's own SetText call sites rotate the textbank load registers (edx/eax/ecx, ecx/edx/eax, eax/ecx/edx) by context, so class: regalloc tie; esc576: `& 0xFF`, `(unsigned int)` / `(short)` casts, an int local (all 8: every form gives a 16-bit `movzx cx` where the game has a 32-bit `movzx eax`), a ternary (23), permuter 500 s mix (8); best score 8)
Makes the friends screen the current one: text buffers for the persona list, the title widgets
and the first screen state (this=EAX, no stack arguments).

## 0x000ABB90 COnlineScreen3AC0F0::Func_ABB90

FUNCTION: 0x000abb90 ?Func_ABB90@COnlineScreen3AC0F0@@QAEXXZ
State 3 (the page menu): back returns to the menu (state 1), the d-pad moves the page cursor,
accept selects, and the page buttons of the active player (or of any pad, page 4) switch pages.
One if/else-if chain with no returns (esc108): the CE080 and CE140 arms' identical cue tails then
merge at the CE080 copy, as in the game (early returns put the shared tail after the CE140 arm).

## 0x000ABE10 COnlineScreen3AC0F0::BuildMenu

FUNCTION: 0x000abe10 ?BuildMenu@COnlineScreen3AC0F0@@
(k2o 22 -> MATCH: item 2's flag is negated inside the inlined helper, and its test reads the global itself, not a local)
Closes the widgets and builds the persona menu from what the buddy list reports (pending, invited,
blocked, flagged), then lays it out with the vertical menu widget and a backing panel.

## 0x000ACB90 COnlineScreen3AC0F0::Func_ACB90

FUNCTION: 0x000acb90 ?Func_ACB90@COnlineScreen3AC0F0@@QAEXXZ
i7o 666 -> MATCH: the view struct starts at `this`; the header stores in the order found by an order search on the head
alone; m_4c before text; each cell through m_cells[row].m_col[col] with draw before drawText and the data store AFTER the
if (VC copies it into both arms); row 0 as `row == 0 && col == n` tests in one else-if chain; the blocked flag through an
out pointer (its unread stack store).
Lays the 11 x 4 table out: the row and column extents, the title and caption labels, ten rows of
two labels and an icon, the arrow icon, and the 11 x 4 grid of cell callbacks (row 0 is the header;
rows 1.. show the friend's icons when the buddy library knows the name).

The arrow icon (white, pivot on its left edge: 0xADA59..0xADA76 and 0xADAB1..0xADAD1; found by i3n).

## 0x000ADF90 COnlineScreen3AC0F0::AddItem

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec2 g_feTextBoxSize(0.0f, 0.0f);`
0x004A3080 (q33x: from core/zerodata.cpp)
