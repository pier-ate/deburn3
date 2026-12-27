rwaJ: the nine open functions of audio/convert/rwaconvert.c (start: 19 of 28 match; now 25 of 28)

va       | size | status      | attempts          | note
0x204720 |  676 | MATCH       | 2,300 variants    | the entry's address is assigned inside the first argument
0x205560 | 1013 | MATCH       | ~34,000 variants  | number of temporaries in front (mod 256): one more local and ((expression)) in CONVERTSAMPLES
0x206F50 |  164 | MATCH       | ~40,000 variants  | no local copy of the value; step >> 1 written in both sums
0x206600 |      | MATCH       | ~22,000 variants  | macro for one sample that includes the shift of the state, weights[2]; count = 14 behind from++
0x2068B0 | 1139 | MATCH       | ~150,000 variants | scale = (RwReal)(1 << shift) inside the loop; sample first, then the two products
0x206D30 |  325 | MATCH       | ~60,000 variants  | count = numSamples - position (no `left`); target++ between position and written
0x206E80 |  207 | NONMATCHING | ~150,000 variants | see below; templates build/agent_rwaJ/v/vd1.c .. vd10.c
0x2051F0 |  872 | NONMATCHING | none by rwaJ      | 242 rows; 864 variants by rwaD
0x205D80 | 2174 | NONMATCHING | none by rwaJ      | 320 rows

0x206E80, what is known:
- One `value` for both samples and beforeLast = last; last = value; twice gives the game's frame (0xC).
- weight0 must be first mentioned before weight1 and both before last/beforeLast; weight1 is then the one in ebp.
- The shift is computed between or before the two table reads (the filter's number is in edi because ecx is taken).
- rank of data (398) must be above beforeLast (416), target (392) below it. With `--keys data+30` template vd9 choice
  "0 1 0 0 0 0 1 0 1 0 0 1 0 0 1 3 0" has 28 rows and vd10 "0 0 0 0 0 1 3 1 0 0 2 0 0" 30 rows. Left there: weight1 is split in the
  inner loop (stored at [esp+0x18] and read back), and beforeLast stays in edi for the outer loop, where the game keeps it in [esp+0x10].

RULES: docs/research/renderware-matching.md "Rules from the converters, second round (rwaJ)".

FILE SPLIT: none found. rwaD's evidence (order of .data and .text) makes 0x204720-0x207DE4 one object. Nothing seen here contradicts it; not
examined again. So the 25 finished functions go into the final link only when the last three match.

NOTES FOR THE OWNERS
- tools/rwbatch.py: `}}}` is now read as text + close, so two groups that close together (`}}}}`) fail with "unclosed {{". Write `}} }}`.
- build/agent_rwaJ/memring2.py FILE.c VA "choice" prints the register ring for split memory operands of a C template (rule 7). A candidate for an
  option of tools/rwtrace.py.

NOT CHECKED: rwmatch.py --data and rwlink.py --check on this file.
