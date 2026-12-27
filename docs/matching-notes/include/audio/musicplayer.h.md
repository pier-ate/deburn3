# Matching notes: include/audio/musicplayer.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Inlined with a constant mode (0x152E0, 0x14D80, 0x67880, 0x69B90 twice, 0x848A0, ...); the same
general body as the out-of-line 0x154110 (SetModeOol). Matching rule (m18, esc17): the old modes
share ONE stop body behind a distinct `case 4:` arm. With a constant mode that arm folds to
nothing but keeps the 5-entry jump table, and the stop body exists once, so the mode constant is
counted once and stays an immediate. Five per-case StopTrack copies (the earlier header) put
the constant in a callee-saved register; shared labels alone lower to a range check.

(f43d) The copy that reads the mode twice before the store: `old` is set after `restarted` and the
"no change" test reads the member again (`if (m_mode == mode) return;`, as the out-of-line 0x154110
does with its `cmp eax,[esi+0x5F8]`), both as plain int reads, so they are one load whose value is
copied into old's register: `mov eax,[m_mode]; cmp eax,edi; mov byte [restarted],0; mov esi,eax` ..
`lea eax,[esi-1]` for the switch (0x871D0 SetMode(0), 0x787C0 SetMode(3)). SetMode's single read gives
`dec eax` and no copy (0x14860, 0x14D80, 0x67880, 0x6C280, 0x8D790 MATCH with it). The later tests
stay volatile reads.

`MATCH_VOLATILE int m_mode;`
+0x5F8 (re-read after every store in the original; plain int loses MATCH 0x154110 / 0x153F80, esc173)
