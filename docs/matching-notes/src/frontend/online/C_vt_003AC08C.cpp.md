# Matching notes: src/frontend/online/C_vt_003AC08C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000A4900 COnlineScreen3AC08C::Activate

FUNCTION: 0x000a4900 ?Activate@COnlineScreen3AC08C@@
(esc114: ListBuddies is virtual in the game, so the stand-in is pinned with PIN_METHOD and keeps this=ECX
(36 -> 27); the help text read into a local before the pos store, the list pointer after the state stores.)
Makes this the current screen: the row text buffers and title, then either lists the buddies
(room id -1: the Xbox Live friends), or shows the leave prompt / selects room `a`.

## 0x000A4BC0 OnlineListEntryCb

FUNCTION: 0x000a4bc0 ?OnlineListEntryCb@@YA_NHPBDHH_NPAX@Z
esc134: m_pos/m_last are stored through a CFeListPos pointer local; the game then reloads m_filled for m_count
and the ==100 test (the stores may alias it), which plain member stores do not.
ListBuddies callback: appends one entry; stops (false) when the list is full.

## 0x000A4CB0 COnlineScreen3AC08C::Slot0

FUNCTION: 0x000a4cb0 ?Slot0@COnlineScreen3AC08C@@ (MATCH i8o, 198 -> 0: CONV_ALIGN_NEED() together with `break` after case 0's failure (all three copies then merge their tails), g_fe_557A6C stored last in case 2. History: w56b: the three failure copies of OnlineListLobbyFailed with `const unsigned short **strings = g_textBank->strings;` first (the game loads the strings pointer before the resultCount read) 198 -> 604 (the constants move: ebx = 3 instead of 0), with CONV_ALIGN_NEED() self 607 (CONV_ALIGN_NEED alone 296: structure 385 vs 384 insns, the case-0 failure copy stays inline instead of jumping to +0x449); ListBuddies stand-in this=ECX is neutral again; the game is a realign8 provider (and esp,-8 + EBP frame, pushes ebx/ebp/esi/edi); no self macro gives no and esp (198), CONV_ALIGN_NEED() self gives the game's prologue but tail moved (296); CONV_ALIGN_OBJ() is dead-stripped (620); the stand-ins SelectRoom and ListBuddies in C_vt_003AC08C.act.cpp now carry ALIGN_NEED() (W callees, alignscan A); the game's case-0 failure block jumps to the tail of the case-2 copy (strings pointer loaded before the resultCount read, so the three prompt copies merge there) while ours reloads strings after ErrorTextId and inlines it; tried: case 0 as break vs return (return matches the sub-eax,ebx chain), strings/bank locals hoisted above the flag stores (worse: constants move to EBX); suspect: provider realign needs more W callee stand-ins (Func_CCC90, Poll, Release, Func_D4700 are shared stand-ins) and the tail merge; best score 198)
Per-frame update by m_state: 0 waits for the room request, 1 shows the buddy list (up/down,
accept selects a room, back leaves), 2 waits for the room selection, 3 the failure prompt.
