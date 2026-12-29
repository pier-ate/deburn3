# sd4: second reader of sc4, RenderWare Audio; the wishes for the next renames

22 files of `src/renderware/audio`: 15 HOLD, 7 FIXED, 0 OPEN (`build/coord/second_sd4.json`). Only comments changed. Checks: `commentcheck.py` has no row for these files;
`rwmatch.py` on rwatype.c: 11 of 11. No full link, no whole-tree run.

HOLDS: core/ rwaendian, rwaextn, rwaheap, rwaiflistener, rwaifphyslistener, rwalowbit, rwanullwave, rwaobjectref, rwatimer, rwatypelist; stream/ rwaifnode, rwaifstreamsource,
rwaifwavesource; xbox/ rwaplatform, rwathread.

## Corrections and their proof (all in core/)

| File | Was | Is | Proof |
|---|---|---|---|
| rwacore.c:2 | start and end of the library | Only the start: the function that closes it is not in the game; the modules' closers run only when one fails to open | The table 0x3C1070 is named once in the XBE, at 0x1F59A1 in RwaOpen |
| rwafreelist.c:2 | "the same algorithms as bamemory.c" | Freeing differs: the block goes to the front, and the last block stays even when empty | RwaFreeListFree against bamemory.c:139 |
| rwaid.c:82 | the compare is wrong for digits | For every character from ' ' to '?' of the second string | 0x1FE44C to 0x1FE458 |
| rwainterface.c:99 | the tables are used "as they are" | In place: their types are resolved there; all callers give both | the macro RWAINTERFACEOPEN is the only caller |
| rwalist.c, three | the head may be any list | RwaListGet and RwaListRemove read the head's data: it must be a whole node with NULL there; the macro also frees the node | rwawavedict.c:51-53, rwawave.h:230 |
| rwamemory.c:2 | the C library's functions when none are given | Never used: RenderWare Graphics' are taken then | b3xboxfx.cpp LoadEffects; rwacore.c:174 |
| rwatype.c:98 | two tables of ranges | One table, typeDescs, with two columns | the table itself |

**Its review must be renewed:** `include/renderware/audio/rwacore.h` (not of this part, recorded in docs/quality_reviews.json): line 2 repeated the false statement of rwacore.c and is corrected.

Wrong in sc4's evidence, not in the files: the fan-out's reset has a function, the empty RwaNop (rwastreamfanout.c:53); the two searches in rwatypelist.c are safe for two different reasons.

## Possible mistakes of the original

- 0x1FE420 `_rwaStrnicmp`: CONFIRMED, for all of ' ' to '?', not only digits. Nothing to see: its only caller (rwastreameng.c:413) compares extensions of letters. Not in original-bugs.md yet.
- 0x1FD480: true as the source reads; not compared with the disassembly. Not in original-bugs.md yet.
- New, without effect: 0x1FE220 and 0x1FE140 read the data of the list's head before they test for the end; the only heads they get have NULL there.

## Wishes for the next renames

`build/coord/rn4_wishes.csv`: 360 rows from sa1 to sa5, sb1 to sb5, sc1 to sc5, rwb to rwd and older rv reports: 78 functions, 73 members, 54 constants, 51 merges, 41 locals, 24 types,
22 globals, 17 files. sd3 was not there yet. `python build/coord/sd4_check.py` looks up every old name (all exist) and lists the new ones that are in use already.

- ORDER in the note: the name decides the order of constants, globals or objects; needs `datacheck.py` and the final link.
- `?` as new name: the reader says the old one is wrong, but gives none.
- "proposal of sd4", "spelled by sd4": the report gave no exact name.
- Chains and exchanges that need one pass: krTextShadowOffset / krTextGlowOffset, IsPlainCar / IsCar, m_trafficLodFar / m_trafficLodNear.
- Names that are taken: g_modelDrawState, SocketCreate, SocketControl, CHull (a merge), src/render/viewpasses.cpp.
