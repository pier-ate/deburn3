i1a (Opus escalation): AI, audio, scoring (the pass after h18a)
===============================================================
STATUS: DONE. 0 new MATCH, 1 function improved, 0 lost. No relink was run (1.3 GB free): the link claims below are not proven.
All scores are harness scores (tuscore.py); "h20" = the snapshot build/ltcgfull_h20 of the main checkout.

va       | size | status (old -> new)              | attempts      | note
0x16A3E0 |  253 | NONMATCHING 73 -> 9 (in src)      | ~870          | left: the game multiplies the node index (lea edx,[eax+eax*4]) before it loads the segment into EAX
0x149B30 |      | NONMATCHING 49 (6 in scratch)    | ~75           | needs a changed FindBankSound declaration, see merge item 1
0x146530 |      | NONMATCHING 69 (68 in scratch)   | 17            | h20: 135 (frame 0xe4 against 0xa4)
0x169E80 |      | NONMATCHING 29                   | 462           | nothing below 29
0x14A710 |      | NONMATCHING 96                   | ~1,000 orders | climbed in a cut-down TU with its own metric (132 = current order): best 129, other registers, not applied
0x178E10 |      | NONMATCHING 44                   | 173           | left: c0/e0 in EDI/ESI (game ESI/EDI), racer loaded before the p140 push
0x169540 |      | NONMATCHING 424                  | 8             | the switch in an inlined member 440, the local-racer test as a helper 573-680
0x151D30 |      | NONMATCHING 8 (h20: 27)          | 0             | link cause found, merge item 2
0x151B70 |      | NONMATCHING 8 (h20: 39)          | 0             | link cause found, merge item 2
0x137F50 |      | NONMATCHING 6 (h20: 0)           | 3 objects     | harness fault; the ai_014 / ai_016 / audio_014 objects in front change nothing
0x16C4B0, 0x152400, 0x177B90, 0x13FE10 : not attempted (diff and notes read only)
0x176290, 0x13DE10, 0x13FB30           : not attempted

LINK (h20) against harness, all 15 owned TUs
- MATCH in the harness, not in the link: 0x14B600 (456, from StartVoice / 0x1CC130), 0x13B480 (9).
- Worse in the link: 0x146530 69/135, 0x1434E0 6/32, 0x13EF40 21/45, 0x16EC70 34/179, 0x13FE10 72/85.
- Better in the link: 0x13DE10 552/517, 0x192EA0 42/30.

RULES
1. (0x16A3E0, 73 -> 9) A value read through an object pointer (speed of a car) as an inline that takes the object POINTER, no
   local for the owner across an asm block (Abs), the owner read through the behaviour at each use so the behaviour stays live
   over the calls (callee-saved ESI), and the rest of the function in an inlined helper with its last test nested.
2. (0x149B30, lead, scratch only) A counter the game keeps on the stack and never reads can be an argument passed by value to a
   parameter the callee ignores. Exposed or volatile counters gave 151-175.

MERGE ITEMS
1. FindBankSound 0x1C99D0: an extra by-value int parameter that the body ignores takes 0x149B30 from 49 to 6. Files:
   include/audio/soundparams.h:57, src/cg1/audio/audioengine.cpp:318, harness/audio/{audio_014.standins, audio_015.findbank,
   audio_017.drv, audio_020.standins, audio_022.engine}.cpp, harness/audio/soundcore.standins.h, and about 60 calls in src/audio.
   Only audio_014 was scored. The parameter is inferred from this one caller, not seen in the callee, so score every
   caller before accepting it. Left at 6: the order of the two entry stores [esp+0x10] / [esp+0x14].
2. config/data_noescape.csv rows for g_audio3EC410 (0x3EC410) and g_audio3EC40C (0x3EC40C). Both are exported in link.rsp and
   re-read late in the link; the image only loads them (two loads each, no address taken). h16a's relink without the export gave
   10. Expected, not measured here: 0x151D30 27 -> about 8, 0x151B70 39 -> about 8. Needs one relink (escblame.py relink --deny).

BEHAVIOUR BUGS: none found. 0x16A3E0's new source was checked by hand against the game's listing.

CHANGED FILES
- src/ai/ai_003.cpp        0x16A3E0 source; notes of 0x16A3E0, 0x169540, 0x169E80
- src/ai/ai_016.cpp        note of 0x178E10 only
- src/audio/audio_014.cpp  notes of 0x149B30, 0x146530 only
- src/audio/audio_015.cpp  notes of 0x14A710, 0x151D30 only
No header, harness or config file was changed. No new symbols.csv rows.

CHECKS
- progress.py --force --no-map and tuscore.py --cmp on the four TUs: 1 better (0x16A3E0 73 -> 9), 0 gained, 0 lost.
- constset and argroles on 0x16A3E0: no difference. switchcheck on ai_003: only the ARMS? (weak) row of 0x169540, whose source is unchanged.
