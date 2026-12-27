rwaN: 0x2011B0 _rwaStreamEngineAddConverters (src/renderware/audio/stream/rwastreameng.c)
========================================================================================

STATE: finished. 1 matched / 1 attempted / 1 assigned.

va       | size | result | attempts | note
0x2011B0 | 752  | MATCH  | about 14,000 in templates (rwaK had 33,000) | was 731 bytes, 54 rows; ordinary C, no ONLY-MATCHING form of its own

FILES CHANGED
  src/renderware/audio/stream/rwastreameng.c   0x2011B0 and its inlined EngineFindNextVoiceClass; EngineConvertForClass, EngineConvertForVoice and the
                                               NONMATCHING note are gone. No header changed.
  docs/research/renderware-matching.md         section "Rules from the stream engine's last function (rwaN)"; three remarks that called 0x2011B0 open corrected
  docs/RULES.md                                one line (rwaN), behind rwaM's

CHECKS (all on the final source)
  rwmatch.py rwastreameng                      35 of 35 functions, 7122 of 7122 bytes, 0 marked NONMATCHING
  rwmatch.py audio                             67 files, 775 of 775 functions, 102881 of 102881 bytes, 0 marked NONMATCHING (rwaconvert.c is rwaM's work)
  rwlink.py --check audio/stream/rwastreameng.c   exit 0: 7318 bytes of our own, 0 bytes differ, 0 names stand elsewhere,
                                               SHA-1 2b25b18c759f72386917b711291cf2fb79da5d5c = the original. Only this file is ours in that link; the rest is copied.
  Not run: a link with all of RenderWare's files together, and the whole-program link.

CAUSES (three, each on its own)
1. The two kept tests: ONE flag for both loops, not two inlined functions with results.
     found = FALSE; .. do { cls = EngineFindNextVoiceClass(..); if (cls) { ..; for (j = 0; ..) { ..; if (FindConverters(..)) { found = TRUE; break; } } } }
     while (cls && !found); if (!found) { .. return FALSE; }
   Jump threading (C2.Dll, pass called at 0x1075F94B) sends `found = TRUE; break;` past both tests and deletes the assignment. `found` stays a variable up to
   the register choice, gets no register, and as its one value is a constant the constant is set again in front of each use: xor eax,eax; cmp eax,ebx.
   Other loop forms are threaded the same way, but the same pass then folds the compares too (736 bytes). 731 -> 752 bytes, the game's size.
   CORRECTION of an earlier state of this report: it said that a later pass puts the 0 into the compares. The dump of all passes shows that none does; it is
   the register choice.
2. The last loop: `link = next;` stands between the removal and the insertion, so `node + 0x4C` cannot be folded back to `link` behind it. 54 -> 38 rows alone.
3. The scratch registers of the inner loop and behind it, one step of the ring off: in EngineFindNextVoiceClass the pin table has a name and is read twice
   (`pins->pad10 >= cost && ..`, `lowest = pins->pad10`). Used twice it is a value with a register of its own; used once it was a temporary and took a step. 31 -> 0 rows.

NOT REACHED: a natural form of GraphEndNodeCreate
  The two equal branches (ONLY-MATCHING, from rwaK) stay. Only 0x2010E0 needs them; 0x2011B0 matches with the plain function too. About 3,200 more forms for 0x2010E0
  (variants.py, voices1.c, voices2.c): one creation function with `from` and `to` expanded with `to` = NULL, the node filled in a second function, results through a
  variable, a flag in the loop, a needless second test of node. Best 39 rows. A needless test of `list` gives 4 rows, so only ranks are missing (i 26, list 34, both want EBP).

BEHAVIOUR: unchanged. Two mistakes of the original are kept and stand in comments: the converter class list is not freed on success, and the search for the next class
  compares cost, not the class's number, with the lowest so far.

RULES: in the doc section; in short:
  - a test of a value that is always 0 is a flag whose `= TRUE` was jumped past; the loop condition must test something else in front of the flag
  - in a loop that moves nodes to another list, `link = next;` can stand between taking out and putting in
  - a value read once is a temporary and takes a step of the ring EAX, ECX, EDX; a named value read twice takes none
  - when something is there in the game and not in ours, first look at which pass removes it

SPLIT CORRECTIONS: none. SYMBOLS: none new (config/symbols.csv not touched).

MERGE ITEMS
  1. For the owner of tools/: four scripts in build/agent_rwaN/ are worth keeping, best as switches of tools/rwtrace.py.
       phases.py    the intermediate code in front of each of 60 passes, and what each pass changed (--diff, --dump, --grep)
       force.py     every edge that jump threading looks at (--log), and the result when some are left alone (--skip)
       ring.py      the scratch temporaries in the order of the ring
       watchmem.py  who writes a word of the intermediate code
     They hold addresses of CL 13.10.3077's C2.Dll.
  2. vc70.pdb lies untracked in the worktree's root since 17:06, before this batch began (first file 19:27). Not mine, so not deleted. cl writes it into the working
     directory when it runs with debug information; .gitignore has no line for it.
