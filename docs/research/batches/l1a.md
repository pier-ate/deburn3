l1a (Opus): AI, audio, scoring, input. STATUS: finished. 5 new MATCH, 2 improved, 0 lost.
Whole-program relink (build/relink/l1a_a against ltcgfull_i12, one link): 3988 -> 3993, gained exactly the 5 below, 0 lost.
Files changed: src/ai/ai_003.cpp, src/ai/ai_016.cpp, src/audio/audio_014.cpp, src/audio/audio_015.cpp, src/audio/audio_019.cpp,
src/audio/audio_020.cpp. No harness, header, config or symbols change; merge items: none.
Checks: tuscore --cmp on the six TUs 0 lost; the TUs whose drivers include them (camera_008, race_001, score, vehiclemodel) re-run,
tree total unchanged by them; branchmap, switchcheck, constset without rows on the changed functions; annbind and gate clean; argroles
not run. Behaviour differences found: none. No form needs an #if guard; odd forms: the equal-arm ternaries (0x154A70, 0x169D70) and the
repeated kind test in 0x146530. The functions tried without gain have no new note in their annotations: this table is the record.

va | status | before -> now | builds | note
0x14A710 | MATCH | 96 -> 0 | 17 | source order rebuilt from the register chains, rule 1
0x152CC0 | MATCH | 4 -> 0 | 12 | volatile reads of value (0x20, 0x2C) and handle (0x2C)
0x16A3E0 | MATCH | 9 -> 0 | 3 | volatile read of the node index
0x1792F0 | NONMATCHING | 9 -> 2 | 33 | k2v's form applied; the cube's operand order is left
0x149DB0 | NONMATCHING | 6 | 12 | volatile reads per component 6 / 12
0x192EA0 | NONMATCHING | 7 | 9 | volatile reads of index / track / nodes 11-14
0x151D30 | NONMATCHING | 8 | 11 | zero variable, dead tests: all 8
0x198E60 | NONMATCHING | 9 | 12 | volatile reads with the game's statement order 32-78
0x178630 | NONMATCHING | 14 | 8 | volatile reads 14
0x1CBE00 | NONMATCHING | 6 | 7 | volatile store, zero variable 6-16
0x169E80 | NONMATCHING | 29 | 7 | one shared reset tail 72, t at function scope 71
0x13FA60 | NONMATCHING | 2 | 8 | zero variable, volatile pointer read 2
0x145F60 | NONMATCHING | 2 | 7 | volatile count 134, zero terms 2
0x16FCD0 | NONMATCHING | 6 | 12 | volatile stores in every order 6 / 8 / 9
0x146530 | NONMATCHING | 69 -> 64 | 40 | both CONV_EXPOSE gone, all code but 4 rows and the slots agree (see the annotation)
0x154A70 | MATCH | 28 -> 0 | 40 | rule 3, arms re-read g_playerFlows[0].m_current->m_id
0x169D70 | MATCH | 10 -> 0 | 22 | rule 3 on the first speed's car
0x13DE10 | NONMATCHING | 66 | 7 | read against the listing: the draft already has the game's structure; volatile row byte and 2^-16 66 / 76
0x136610 | NONMATCHING | 28 | 11 | rule 3: 27 (name), 33 (rate; soft 6), 245+ on the call
0x194A80 | NONMATCHING | 8 | 27 | volatile clock + plain sum 11 but soft 2: only the EDX load and [edi+ecx] left; rule 3 26-71
0x178E10 | NONMATCHING | 44 | 6 | rule 3 on m_seg 95, c0 read in equal arms 44 / 70
0x175190 | NONMATCHING | 17 | 5 | volatile id / next, count order 17-21
0x1CC910 | NONMATCHING | 17 | 6 | ternaries 35-131
0x13FA60 (more) | NONMATCHING | 2 | +22 | rule 3: 17-54; the pointer in equal arms merges the two stores (22)
0x151D30 (more) | NONMATCHING | 8 | +7 | rule 3: 8 / 35
not attempted: 0x1935F0 0x149B30 0x16AAC0 0x1CC130 0x16EC70 0x13FE10 0x16C4B0 (diffs read, no new idea)

RULES
3. NEW: a ternary with equal arms turns the scratch-register rotation (0x169D70 10 -> 0, 0x154A70 28 -> 0, both stuck for months).
   For a function whose only rows are EAX / ECX / EDX swaps from one point on, the game's compiler made one more temporary there
   than ours, and it left no instruction (f37a measured this on 0x13FA60). `c ? X : X` makes such temporaries. What it takes:
   a. X must contain an address computation or a pointer re-read from memory (`g_tab[p->slot].car`, `g_flows[0].m_current->m_id`);
      a plain local or one member load is folded too early and changes nothing;
   b. c should be a pointer already known to be non-null (tested just above); an unrelated member leaves its load and test behind
      (18 instead of 0), a constant or the same expression as X's root is folded early;
   c. put it on the first value after the point where the registers part. If it hits the wrong register, it is not this tie.
   The behaviour cannot change (equal arms), but the form is odd: both sites carry a comment. Precedent: ScoreUpdate (i8a).
   Leads outside my files (`python tools/regswap.py --max-score 40`, classes pure / other): 0x56DB0 3, 0xC24E0 2, 0x453F0 2,
   0x26C20 5, 0x4FCA0 7, 0xC1BD0 9, 0x2A720 7, 0x167150 11, 0x828F0 12, 0x15F5E0 12, 0x111750 30, 0x1B58E0 26, 0xD2020 22.
4. A store the game keeps although nothing reads it (0x146530's `base`): the compiler saw a path that reads it. No CONV_EXPOSE;
   write the constant and the factor as two statements (`base = K; base *= t;`) and look for the arm that repeats its test.
1.A run of constant stores whose emitted order looks shuffled: do not climb orders, read the source order off the REGISTERS
   (0x14A710, 96 -> 0 in 12 builds after about 1,000 climbed orders). VC gives each constant the lowest free XMM register while it
   walks the stores in SOURCE order, then the scheduler interleaves the registers' chains. So:
   a. list, per register, the constants that pass through it: that is their source order;
   b. a constant in a higher register than a free one means the lower one was busy there: a shared constant whose uses lie on
      both sides of it (0.4 in XMM4 between its two stores), or a constant used many times that has already started;
   c. a constant loaded twice (100) means its two uses are far apart and the register was needed in between;
   d. write the stores in groups of neighbouring fields that satisfy a-c; long-lived constants (1.0, 0.8) are emitted roughly in
      source order and give the order inside the groups.
   build/agent_l1a/rot.py lists functions with such a run: the only other unmatched one is 0x837F0 (frontend/screens/C_vt_003ABED4).
2. Volatile READS for two loads in the wrong order (rule 9 of the late list) gave 0x152CC0 and 0x16A3E0: when an index is scaled
   (`lea r,[i+i*4]`) before the pointer chain is loaded, read the INDEX through the volatile cast.
