rwaF: the last open functions of five nearly complete RenderWare files
======================================================================
Checked with tools/rwmatch.py, function by function. 6 of 8 functions match, 4 of 6 files are complete. Nothing is committed.
The rules are in docs/research/renderware-matching.md, "Rules from the last functions of nearly complete files (rwaF)".

COMPLETE: src/pipe/p2/p2dep.c, 13 of 13 functions, 3,828 bytes. rwlink.py --check p2dep: SHA-1 == the original. Last function of the graphics half.

COMPLETE: xbox/rwavoice.c, 87 of 87 functions, 12,790 bytes. rwlink.py --check rwavoice: SHA-1 == the original.
COMPLETE: stream/rwamixer.c, 14 of 14 functions, 1,917 bytes. rwlink.py --check rwamixer: SHA-1 == the original.
COMPLETE: core/rwasoundmgr.c, 11 of 11 functions, 2,341 bytes. rwlink.py --check rwasoundmgr: SHA-1 == the original.

va         | size | state | attempts | note
0x0020B610 |  729 | MATCH |  5 | xbox/rwavoice.c, VoiceEncodeLevels. The macro of one level takes `pair = &voice->mixBins.pairs[i]` in front of the
                               | test instead of indexing in both arms, and mixBins gets the pairs before the count. Found with rwtrace.py --keys
                               | frontLeft+3 (rank 35 against lowFrequency's 37).
0x0020BEB0 |  962 | MATCH |  2 | xbox/rwavoice.c, RwaVoiceSetWave. The copy of the format is memcpy with the size in a local of its own.
0x0020D130 | 2852 | MATCH | 12 | xbox/rwavoice.c, VoiceEndFrame. Five separate causes, see the rules.
0x001FBE70 |  433 | MATCH | 17 | core/rwasoundmgr.c, RwaSoundManagerSetVoices (72 rows). The four sizes are members of a local structure, the pointer
                               | into the block has a local beside the address-taken `memory`, and a failed voice is cleaned up inside the loop.
0x00208A30 |  448 | MATCH | 10 | stream/rwamixer.c, MixerConstruct (1 row). memcpy for the copy of the header, 24 lines above the wrong row: one
                               | temporary fewer, so the address of `outputs` gets the number 183h in place of 184h (rule 9).
0x001ECB20 |  614 | MATCH | 45 | p2dep.c, _ForAllNodesWriteClusterAllocations. The size of the packet in a variable, and ONE ONLY-MATCHING FORM: a
                               | store in two equal branches of `if (entry < j)` (rwaH's rule 7). It changes no behaviour; the original's text is unknown.
0x001FFB10 |  545 | NONMATCHING, 1 row | 8 | stream/rwawavequeue.c. The constant 0 is loaded again behind the loop. The source has one use of 0 more
                               | there that leaves no code; equal branches and 17,000 combinations with zeros did not give it.
0x00209BF0 |  882 | NONMATCHING, 7 rows | 14 | stream/rwastreamparse.c. The game keeps the segment's address as a value and loads through it, ours takes the
                               | sum into the operand of the load. About 32,000 combinations; not the order of the operands (rule 9).

MERGE ITEMS
- build/agent_rwaF/rank.py (rank of a value for each single change of a template) and num.py (the same for lines of --operands) did most of the
  work on 0x1ECB20 and 0x208A30. They are small wrappers of rwtrace.py and would fit in as options of it. rwslot.py and rwscratch.py likewise.
- No symbols.csv rows, no header changes by this task.

RULES
9. Base and index of an address follow the NUMBER of the pointer's temporary modulo 4 (rwtrace.py --operands: "t#19a > [t#184+0] > 4"): a load through
   t#N has the key (N mod 4) * 4000h + 8, a temporary t#M has M * 40h, larger first. 25,000 forms of the store itself could not change it; one temporary
   more or fewer anywhere in front does. Measure the number for one change at a time (build/agent_rwaF/num.py), then pick the form that shifts it.
1. `volumes` (a DSMIXBINS) declared in the block of the levels, not inside the macro that uses it: 86 rows to 18. A local declared in the
   outer block counts as live from the block's start, so it conflicts with the block's other locals and gets a stack slot of its own.
   Declared in the macro it shares theirs. At function scope it conflicts with too much (106 rows).
2. One store of c ? a : b where the source had one store in each arm: `mov eax, edx` before the shift of a division by a constant.
3. Struct members read through an inline function that returns the struct by value (PhysListenerGetPosition) give another order of the loads
   than a struct assignment in place.
4. The parameter that comes in ESI stands before the one that comes in EAX in the call's set-up only if it is declared before it.
7. A sum the game does not simplify (n * 24 + 24 and n * 4 apart, constants not added up) has its terms in a local structure or array. As
   plain locals the compiler puts them back into one expression and collects it; 1,620 spellings with plain locals gave one code.
8. Scratch registers can tell which block stands first in the source: the ring goes through the blocks in an order that is not the final one.
   Two temporaries of the clean-up had to be counted BEFORE those of the success block, so the clean-up is inside the loop.
5. The order of nine independent stores: 76,800 of 362,880 orders in small functions found the exact sequence in 135 s.
6. The place of a float constant in .rdata tells an inline function from a macro: pi / 2 stands in front of VoicePan's other constants, which
   needs PanAngle to be an inline function. With the macro everything matched and rwlink.py said PLACE for 17 constants and strings.
