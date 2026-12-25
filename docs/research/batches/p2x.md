p2x: where the final link stands (2026-12-26). Full write-up and work list: docs/research/final-link.md "p2x: where the final link stands (2026-12-26)".

Tree: main c60933818 in D:/Projects/b3-alloc, ltcgfull snapshot build/ltcgfull_p2x: 4250 / 4257 in the whole-program link
(open there: 0x5C380 0x5CA10 0x5F4A0 0x8A730 0xA66A0 0xF2010 0xF31E0). No src/, include/ or harness/ file was changed.

Functions: this batch matched none and was not asked to. va | size | state rows: "Functions that differ or are missing (31)" in the write-up.

Runs (D:/Projects/b3-alloc/build), 4257 functions (p2a: 4246). All with --blob-libs --data-redirect --data-at-orig.
  run            equal bytes  equal but for addresses  differ  not emitted
  finallink_p2a        785          3415                 38        8     (deleted)
  finallink_p2b        816          3410                 21       10     (deleted) + function starts, false blob references, one trap body, folded names in /ORDER
  finallink_p2c        816          3410                 21       10     (deleted) + --init-cut 0xA00: .rdata at 0x36B7C0, but src's native objects lay in front of the data blob
  finallink_p2d       1424          2802                 21       10     (deleted) + data blob directly behind the import table
  finallink_p2f       1727          2499                 21       10     (kept) + float literals by the address the game reads (finaldata.float_reads)
  None of the images has the original's SHA-1 (2b25b18c...). --data-redirect is a measuring aid: it does not place our data.
  relink.py p2x_ref (ltcgfull + /OPT:REF): 4242 of 4257; 8 matches lost, all because the function is no longer emitted.

Tool changes
  tools/finallink.py  --snapshot, --init-cut, annotated starts, dropped blob references, folded second names, trap bytes, data blob in front (all marked p2x)
  tools/mvplink.py    Blobs.build: extra_names hook (empty for the MVP link)
  tools/finaldata.py  float_reads: each float value has one address in the game (795 values, 7986 reads)
  Not run after the change: finallink.py without --snapshot, and an MVP link; only compiled and --help checked. The three files have no tests.
  Wrong idea, recorded: defining the RenderWare globals in the blob object instead of through a linker alias brought back none of the 11
  functions of the "cause open" row. The change stays because it is neutral.

Files put into D:/Projects/b3-alloc: tools/{finallink,finaldata,mvplink}.py (copies of wave-i's), build/progress.json (wave-i's, overwrote the one there),
build/phase1/xboxkrnl_ordinals.json (main's).

Merge items for src owners
  - 0xA66A0: the caller 0x6EBF0 names it ?Activate@C_vt_003ABFA4@@QAGXXZ; the body is ?Activate@COnlineScreen3ABFA4@@QAE_NXZ.
  - 0x43EC0: track_002.cpp has its own DrawRoadStrip; the game calls DrawShadowConst5 twice from 0x2C640.
  - 0x16C370 / 0x16C390: ai_014.cpp calls GetFreeSpace / GetCoverValue; the bodies are FreeSpaceAt / CoverValueAt (its comment says the direct form scored worse in the harness).
  - 0x1ADA40: water.cpp calls Mvp_RenderStreamCube_1ADA40; the body is RenderStreamCube.
  - 0xA59A0: 0x56ED58 and 0x405660 are one object in ours, two in the game.
  - 0x190430, 0x17A0F0 and 12 more: texts the game keeps as const char arrays (build/agent_p2x/cstr.py lists them).
  - eaonline_221e80.cpp: _EaDnsPoll at 0x2225FA and 0x2226F6 is the function 0x2268C0.
  - vtable slot aliases and folded twins: list in the write-up, item 8.

Split corrections: none new. The 11 starts src/ annotates and the function list lacks: 0x4B4D0 0x94DD0 0xA4BC0 0xCF510 0xCFC70 0xF2570 0xF9850 0xFD7D0 0xFE100 0x18E860 0x1BE740.
Proposed config/symbols.csv rows: none.
Scratch: build/agent_p2x/ (moved.py = what still moves, rank.py / readers.py = float addresses, libs.py = library runs, hc/ = header constant experiment).
