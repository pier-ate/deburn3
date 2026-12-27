rwaM: the last open functions of audio/convert/rwaconvert.c (start: 26 of 28 match; 0x205D80 was already solved by rwaJ)
Result: 28 of 28 match (13,849 bytes), the file is complete. No ONLY-MATCHING form was needed for the two functions.

va       | size | status      | attempts          | note
0x2051F0 |  872 | MATCH       | 240 variants      | 137 rows: declarations in plain order, sample = 0 behind the type, first = frame * numChannels;
         |      |             |                   | 48: index = frame * numChannels + channel as the first statement of the channel loop;
         |      |             |                   | 5: numChannels read before numSamples is computed; 0: numChannels is RwUInt8 and used as it is in the loops
0x206E80 |  207 | MATCH       | ~21,000 variants  | start 65 rows (38 at best after rwaJ's ~150,000). 4 rows: local copies a = last, b = beforeLast in the block loop, written
         |      |             |                   | back behind the inner loop (as VAGEncodeBlock 0x2068B0 does); 0: data += 2 between the shift and the two table reads

CHECKS (all run on the final file)
- python tools/rwmatch.py audio/convert/: 28 of 28 functions, 13849 of 13849 bytes, none marked NONMATCHING. The 26 that matched before still match.
- python tools/rwmatch.py --data audio/convert/rwaconvert.c: no row that differs.
- python tools/rwlink.py --check audio/convert/rwaconvert.c: complete (.text 0x204720-0x207DE5, .rdata 0x36E3AC-0x36E848, .data 0x3C29C8-0x3C2CC8,
  .bss 0x41C648-0x41C7C8); 0 bytes differ, 0 names stand elsewhere; the image with this file in it has the original's SHA-1. So the two PLACE rows for float
  constants that rwaD saw once are gone.
- python tools/rwlink.py (all complete files, own output folder, with rwaK's files as they lay on disk then): 132 files linked, SHA-1 of the original.
- python tools/test_regorder.py: 5 tests, OK (1 skipped).

RULES: docs/research/renderware-matching.md "Rules from the last two converters (rwaM)" (seven rules), one line in docs/RULES.md (rwaM).
The main one: a value that the game loads from its slot in front of the inner loop and stores back behind it is a local copy made in the outer loop's body.
How it was found: the rank of `data` was too low by 18; the rank formula says it can only win if the outer block names more values than the inner one (11 to 13);
four more names (the two copies and what they are copied from) give 15 to 13.

CHANGED FILES
- src/renderware/audio/convert/rwaconvert.c (ConvertSampleRate, VAGDecode, macro NEXTVAGSAMPLE)
- docs/research/renderware-matching.md (new section; three sentences in the rwaD and rwaJ sections that called the two functions open)
- docs/RULES.md (one line)
- tools/regorder.py (text only: N counts the values REFERENCED in a block, constants included; it said "alive". The printed label "alive" is now "named")

FOR THE OWNERS
- rwlink.py's note "static ConvertChannels (0x205000) is used from outside the file, at 0x76d878" is very probably false. 0x76D878 lies in the section DOLBY. The dwords
  around it are all below 0x1000000 (0x23A403, 0x2A048, 0x46F400 ..), which looks like the 24-bit words of DSP code, not like addresses. build/map/relocs.csv has 4,886 rows
  with a site in DOLBY (0x76B940-0x772ABF), 426 of them "high", and the ones I looked at are of this kind (0x56F400 again and again). rwlink.py's references_into() could leave
  the section out. The note stops nothing: the link with this file gives the original's image.
- Already in rwaH's report and still so: world/balight.c stays out of the joint link because __real@3fc90fdb is 0x36D6B8 there and 0x36EABC in audio/xbox/rwavoice.c.

SPLIT OR MAP CORRECTIONS: none. The link confirms 0x204720-0x207DE4 as one object.
SYMBOLS: none new (config/symbols.csv not touched). The names of this file's functions are ours.
Scratch: build/agent_rwaM/ (v1.c-v7.c for VAGDecode, r1.c-r4.c for ConvertSampleRate, events.py: every step of the register allocator for a template).

NOT CHECKED
- The final link of the whole program (finallink.py --own-rw) with this file in it.
- The conversions were not run; that the code does the same as the original's rests on the equal machine code.
