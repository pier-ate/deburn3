rw3a: the last open functions of seven RenderWare files (Opus)

Seven functions assigned. Six solved, and with them six files are complete. One is open (p2dep.c).

va         | size | state       | attempts      | note
0x1ECF90   | 235  | MATCH       | about 18,000  | p2resort.c. The search loop is `current = i; i--; if (current == 0) break;`, the key a local of the loop, the swap the file's own macro
0x1EE0D0   | 338  | MATCH       | about 15,000  | bameshop.c. Bits as constant locals; the raster's format compared three times through the macro, not kept in a local
0x1E6EB0   | 1544 | MATCH       | about 15,000  | xbsprite.c. ONLY-MATCHING: a factor 1 from a constant local in the sums
0x1DD7F0   | 287  | MATCH       | about 16,000  | xbdevice.c. ONLY-MATCHING: a surface stored into itself (dropped by the compiler); found by the permuter
0x1ED410   | 341  | MATCH       | about 11,000  | baclump.c. ONLY-MATCHING: center.x stored into itself (dropped)
0x1EFDC0   | 586  | MATCH       | about 8,000   | baworobj.c. Matched before with a volatile read; that is gone. ONLY-MATCHING: int cast in the first test, union and a constant local in the second
0x1ECB20   | 614  | NONMATCHING | about 80,000  | p2dep.c. Still 3 rows, code unchanged; the note at the function says what is known now

Checks
- rwmatch.py <file>, run again at the end: all functions match in p2resort (3), bameshop (10), xbsprite (10), xbdevice (17), baclump (22),
  baworobj (40). --data: no wrong data in them.
- rwlink.py --check <file>: for each of the six the image has the SHA-1 of the original, 0 bytes differ. Each file was checked alone, not
  the six together. In xbsprite.c a comment was reworded after its check.
- full rwmatch.py: none of the files from before lost a function. Its unmarked DIFF rows are in the RenderWare Audio files, which are not mine.
- test_rwmatch.py: 13 tests, OK.

What is not certain
- 0x1E6EB0, 0x1DD7F0 and 0x1ED410 match through a factor or statement that does nothing, 0x1EFDC0 through a comparison with a constant 0.
  They give the game's bytes; nothing shows that the original said so. The source marks all four ONLY-MATCHING.
- 0x1EE0D0 and 0x1ECF90 are ordinary code. In 0x1EE0D0 the constant locals are needed; their names are ours.

p2dep.c, where it stands
- The game does not fold the size `(n - 1) * 28 + 48`. Constant locals, casts, inline functions and pointer arithmetic all fold here.
- A variable for it stops the folding, but then `pipeline` comes in ECX instead of on the stack: it is no longer evicted in the last loop
  (0x1ECD0C). One more value that lives across an inner loop brings the eviction back, but costs a stack slot (11 rows, frame 0x24).
- Wanted: such a value without a slot. Drafts: build/agent_rw3a/d17.mid, d18.mid; p2dep_expr.c as a start for tools/rwperm.py.
- The permuter's results with 1 and 2 rows are wrong code (`k & 0xFF`; the size kept in numClusters, which is read later). Do not take them.

New rules (docs/research/renderware-matching.md, "Rules from the last open functions (rw3a)")
1. `const RwInt32 bit = 8;` as a local is folded later than a literal and changes the order of terms and tests.
2. `p->x = p->x;` is dropped but uses up a temporary: it turns the round of scratch registers.
3. Repeat the SDK's macro instead of keeping its value in a local.
4. `mov edi, eax; dec eax; ..; test edi, edi` at a loop's end is a copy of the counter, not `while (i-- != 0)`.
5. One variable more or less decides whether a static function gets a parameter in a register.

New file: tools/rwperm.py, the source permuter for these files (scores with rwmatch, writes to build/rwperm/ only). It has no test.

Merge items: none for shared headers, none was changed. Map corrections: none. No rows for config/symbols.csv.
docs/research/renderware-matching.md was being changed by others at the same time (rw2d). Mine are the rw3a section, the paragraph "A test
that is made twice" and one line of "The loop".

Files changed: src/renderware/driver/xbox/{xbdevice,xbsprite}.c, src/renderware/src/pipe/p2/{p2resort,p2dep}.c,
src/renderware/world/{baclump,bameshop,baworobj}.c, docs/research/renderware-matching.md, tools/rwperm.py (new)
