m1x (Opus): menu widgets. STATUS: complete, 2 new harness MATCHes, 0 lost (checked per changed TU; no full-tree progress run)

va | size (insns) | status | before -> now | builds | note
0xE33B0 | 365 | MATCH | 38 -> 0 | ~150 | rule 1; three volatile READS of g_fe_557A60 (no unsafe form)
0xBA1C0 | 282 | MATCH | 16 -> 0 | 11 | rule 3: LoaderImage writes +0x20..+0x34 through one pointer; plain C++
0xD8530 | 1190 | NONMATCHING | 169 -> 40 | ~150 | rules 3-6; plain C++; what is left is in the annotation
0xEB5E0 | - | NONMATCHING | 61 -> 43 | ~95 | rule 3; a volatile pitch read in loop 4 on top gives 12, not kept (no MATCH); then only the 1/w store in loops 2/3 is left
0xE5570 | 281 | NONMATCHING | 16 | 21 | score arms: one store with ternaries 30, helper in both arms 143-187, references 45; nothing kept
0xBCBA0 | 222 | NONMATCHING | 14 | 80 | rule 27 on `id` (volatile store) gives 6, not kept; left `lea eax,[colour]` one row before `push 0`: 16 SetupIcon parameter orders, by-value EntryPos, both arms: none below 6
0xE8BC0 | - | NONMATCHING | 18 | 20 | equal-arm ternaries / volatile reads 18-214; three reload ties left
0xEBE20 | - | NONMATCHING | 31 | 65 | rule 24 on the text 22, not kept; `anchor.y = b ? y : y` aligns every mnemonic but swaps XMM0/1 and EDX/ESI (77); volatile owner 22-100
0xEDDC0 | - | NONMATCHING | 46 | 65 | `(&base ? off : off) + base` in LayoutRow orders the text row's sum as the game, score stays 46; not kept
0xBDD90 | 79 | NONMATCHING | 33 | 17 | not on the list; step / helper forms 33-206
0xBEC10 | 486 | NONMATCHING | 18 | 8 | not on the list; rule 3 on CursorSetImage 18-114, nothing kept
0xE0250 | 130 | NONMATCHING | 11 | 13 | not on the list; the scale named / equal-arm / volatile 11-47, nothing kept
0xCBE40 | 160 | NONMATCHING | 6 | 16 | not on the list; +0x70 store through other pointers / earlier 6-31 (two forms with AssignRef did not compile: header not included)
not attempted: 0xB6F90 217, 0xDB4E0 237, 0xC6720 395, 0xCCC90 131, 0xC4AC0 58, 0xE5B90 64, 0xB53F0 33

RULES
1. Two equal-arm ternaries and volatile reads together (0xE33B0): each fixed its own rows, none alone looked good.
   a. a global read again for each of two products: `*(MATCH_VOLATILE float *)&g * k` with k chosen by a ternary first gives
      `movss xmm1,[g]; mulss xmm1,k` behind the test (38 -> 25, all 365 instructions there).
   b. `a = c ? 1.0f - b : 1.0f - b` turns XMM1 / XMM2 for the rest of the phase (25 -> 2).
   c. `mulss g,k` against `mulss k,g`: `float k = K; x = (p ? g : g) * k;` in each arm (2 -> 0). Without the local k the
      load of K folds (35); with the local but without the ternary the operands stay (4).
2. Rule 31 as a search (build/agent_m1x/remat.py: calls after which the game has more constant loads than ours and ours keeps
   an XMM register): no usable row in frontend/widgets, frontend/screens, vehicle, camera, hud or race, so no leaf to test.
3. An inlined sprite set-up writes ALL of its run of fields (+0x20..+0x34: uv0, uv1, texture, flags) through ONE pointer:
      CVec2 *uv = &spr->uv0; ((int *)uv)[4] = (int)tex; ((int *)uv)[5] = 0; uv[0] = uv0; uv[1] = uv1;
   Symptom: `xor edx,edx; mov [eax+0x34],edx` (or another field of the run) sits several rows earlier in the game than in ours.
   0xBA1C0 16 -> 0 (four spellings of the pointer all 0; only the UVs through it 24; +0x34 alone 28), 0xD8530 169 -> 155,
   0xEB5E0 (font / text / 1-over-w). The store order in the source matters: texture and flags first.
   No effect in the four other sprite set-ups of 0xD8530, and worse or equal in 0xBEC10 (18-114): test per call site.
4. Stack slots by reference count (w6a), used forwards: a value spilled at each of several identical reads
   (`Raw<int>(0x228)` passed as `parent` three times) has too few references for the game's low slot. Read it into ONE variable
   assigned again before each use: 0xD8530 155 -> 91, all of it slot rows. In the bar loop of the same function it is worse (95).
5. A pointer stepped by the loop (`for (n = 2; n; n--, p += 2)`) against one indexed from the counter
   (`p = base + n * 2` in the body): same loop code, but the set-up `lea` lands after the hoisted float code and the
   body's register rotation changes (0xD8530 76 -> 41).
6. Name the value that is pushed: `int region = m_region; f(e, region)` moves the EAX/ECX/EDX rotation by one for that call and the
   next ones (86 -> 76, three call sites fixed by one local). Naming the index of a sum (`base + pos`) gives
   `[base + pos]` instead of `[pos + base]` (41 -> 40).

LEADS
- 0xD8530 (40): `mov eax,esi` before the region switch (the game keeps `region` for the else arm; ours consumes ESI), `[layers + off]`
  base / index order in the two loops and the mode stores (in-place `l6 *= 16; l14 *= 16` before the stores gives the order,
  mask 22, but moves the slots: 208; next step is the slots there), region loaded into ECX before m_id at 0xD9343.
- rule 3 candidates: storescan's moved stores next to inlined set-ups (0xC6720, 0xD2020, 0xC1BD0, 0xCE2B0).

BEHAVIOUR: branchmap --slack 0, switchcheck, constset, argroles, fieldcheck on 0xE33B0, 0xBA1C0, 0xD8530, 0xEB5E0: 0 rows; no difference
from the game found. annbind: nothing printed for frontend/widgets.
UNSAFE FORMS: none. VOLATILE added: three reads in 0xE33B0 (MATCH). MERGE ITEMS: none. SPLITS: none. SYMBOLS: none.
GATE: gate.py m1x 0 errors, 0 warnings. C_vt_003AB4F0 had no baseline saved before the edit; it is 8/8 at score 0 now, so nothing is lost there.
FILES: src/frontend/widgets/C_vt_003AB588.cpp, C_vt_003AB4F0.cpp, C_vt_003AB4D0.cpp, widgets_007.cpp

LINK: one relink (build/relink/m1x_a, base build/ltcgfull_i13, the four files replaced): 4001 -> 4002, gained 0xBA1C0 and 0xE33B0,
listed as lost 0x19F1C0 (world/trafficmodels, not mine). Not a real loss: dllcmp --game --mask scores it 0 in this link and in the
snapshot; its annotation names the bool signature from m1w, which the old object does not have (same row in m1p and m2c).
A second relink without C_vt_003AB4D0 was queued and never started (the linker was busy for its whole 60 s wait).
