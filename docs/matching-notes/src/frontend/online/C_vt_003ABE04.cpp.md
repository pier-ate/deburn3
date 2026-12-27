# Matching notes: src/frontend/online/C_vt_003ABE04.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000977D0 COnlineScreen3ABE04::Activate

FUNCTION: 0x000977d0 ?Activate@COnlineScreen3ABE04@@ (MATCH i8o 56 -> 0: the position / count setter in all three arms and in ShowHelp (the zeroes are then immediates as in the game), and both help texts as `X ? X : 0` (i8a's form; 12 -> 0, one of the two alone changes nothing). History: i4o 93 -> 60: list position setter called per arm, menu items through a helper taking the item by reference (the game's `[esi+9]` loop base). Left: ours holds the zero in ECX where the game writes immediates. Older: esc379 102 -> 93: `short count = 8; if (m_mode == 0) count = 7;` keeps the 7/8 test a branch, so the SetHelp pushes stay per arm (a pointer local for one arm's store: 102); left: ours still holds 0 in EDX for pos/enabled/highlight/push 0 (game immediates), count=1 in EBX vs the game's ECX, m_list.count stored [esi+0x46] vs the game's [edi+2], the 7/8 arms store a register where the game stores immediates per arm. Older note: best score 102 (esc151, from 132: the text box block matches since BuildText calls SetupTextBox through m_30); left: the mode arms, where ours keeps 0 in EDX for pos/enabled/highlight and hoists SetHelp's `push 0; push &list` above the mode test and turns count = 7/8 into setne (game: immediates, pushes per arm, branches); tried esc151: if/else or switch for 7/8, a CFeListPos *list local (107); earlier: structure, callees, conventions, heap/title/caption block and the text-box block follow the disassembly; differs in constant zero: ours hoists a zero register (xor edx,edx at the mode test, xor ebx,ebx before Setup) where the game uses push 0 / byte-0 immediates and only builds xor edi,edi after SetupTextBox, and in the g_feTextBoxParams store interleave (same as xblserver Activate); tried: Utf8ToUnicode stand-in with a stack size (fixed the heap block), per-arm SetHelp)
Makes this the current screen for `persona` (a UTF-8 name): the title "<caption> - <persona>", the
list of report reasons (just the one entry in mode 1) with the help text of the first, and the
text box on its panel.

`ShowHelp(g_textBank->strings[0xBFE] ? g_textBank->strings[0xBFE] : 0);`
both calls in this form (12 -> 0)

## 0x00097AF0 COnlineScreen3ABE04::Slot0

FUNCTION: 0x00097af0 ?Slot0@COnlineScreen3ABE04@@
esc79: PollPrompt's this now arrives in ESI as in the game (its record start is the inlined
TagFieldStartString); esc36: the frame needs CONV_ALIGN_NEED here and in PollPrompt/PollDone.

## 0x00097B40 COnlineScreen3ABE04::PollList

esc145: Slot0's `and esp,-8` frame needs one stack-`this` Poll callee to need an aligned stack; on
PollDone the deleted double changed PollDone's own code, here it changes nothing.

esc145: each arm does its own screen-exit stores (the online-home exit, then the plain
OnlineScreenBack); the compiler merges the common flag/timer stores above the branch
and leaves m_mode in EAX. A shared prefix with a mode local kept it in EBP.

## 0x00097E30 COnlineScreen3ABE04::PollDone

FUNCTION: 0x00097e30 ?PollDone@COnlineScreen3ABE04@@
esc145: like PollList's back path, each arm does its own screen exit (the merged common stores come out
in the game's order); the alignment need this function used to carry moved to PollList.

## 0x00097EE0 COnlineScreen3ABE04::PollPrompt

FUNCTION: 0x00097ee0 ?PollPrompt@COnlineScreen3ABE04@@ (MATCH, i9o 22 -> 0: ReportPlayer takes (persona, feedback). Older: w54b re-tried (all 22): `int pos = m_list.pos;` before ReportPlayer, persona/pos locals in both arms, the record start written as `*rec = 0` + TagFieldSetString; the diff is only arm 1's persona/record register pair and arm 2's persona push before the pos movzx; esc79: registers now right (this=ESI) since the record start is an inlined TagFieldStartString whose args are read before the clear; left: both arms' first push (m_persona) is hoisted above `cmp m_mode,1`, the game loads it in each arm; tried: persona local, SendReportByHand(persona) helper; sv62_02: TagFieldSetString(TagFieldClear(rec),..) 55 and cost 0x977D0, arms swapped `m_mode != 1` 68, plain `g_lobbyRecord[0] = 0;` statement 79/79 insns but this=EBX + cost 0x977D0 MATCH 55; suspect: the hoisted push is IL head-merging the inline form allows; best score 27. esc149: a `char *rec = g_lobbyRecord;` local for the first field only stops the hoist (22; arm heads now differ), left: arm 1 loads rec into EAX and persona into ECX (game the reverse), arm 2 pushes persona before the movzx of m_list.pos (game holds it in ECX), FeSetPrompt's g_textBank load in ECX (game EDX); tried with it: persona local before rec (22), rec for all three uses (40), persona local in arm 2 (22), Func_CCC90 in each arm (30); best score 22. esc177: the record start as an inline member with the record as `this` (`((CTagRec *)g_lobbyRecord)->StartString(size, "PERS", persona)`) gives arm 1 the game's registers (persona EAX, record ECX), but arm 2's persona is then also EAX and the post-RA head merge hoists the common `mov eax,[esi+0x4C]; push eax` again (27); tried as well: inline/forceinline ReportPlayer wrapper, both arms through helpers (45), switch on the result (35), pos/persona locals with the member form; the FeSetPrompt block (g_textBank in ECX, game EDX) is a register symptom, not the helper. Earlier: the padding slot (esc36: CONV_ALIGN_NEED + ONL_ALIGNED_CALLEE, 0x97FF0 still MATCH); tried: local references, branch orders)
The "send report?" prompt: 4 sends the report (by hand for mode 1), 5 goes back to the list.

## 0x00097FF0 OnlineFormatPair

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
