esc2 - CRandom step root cause (Opus escalation)

ROOT CAUSE
The game's generator step, on a global generator, always compiles to
  movsx r1,[g+2]; mov r0,[g]; shl r0,16; add r0,r1; mov r1,[g+4]; add r0,r1; add r1,r0
(45 inlined sites in .text; scan in ltcg-matching.md). VC7.1 reassociates the one-expression
`a = (a<<16) + (a>>16) + b` (and every variant: operand orders, (short) cast, unsigned, union/short
members, *65536, temp locals incl. `int v=...; v += b;`) into hi + ((a<<16)+b), loading b first and
spending one more register (that is what pushed `this`/params out of EDX/ESI in the escalated cases).
The source form that gives the game's sequence is the `+ b` as its own statement on the member:
    a = (a << 16) + (a >> 16);
    a += b;
    b += a;
    return a;
Plain int members {a, b}, no casts. On a register-homed this (out-of-line 0x15510 CRandomGen::Next,
0x48760 CRandom::Float) both forms compile identically, so the out-of-line copies never showed it.
Canonical form now lives in CRandom::Int() (include/core/random.h, header inline); CRandom::Float() =
`(float)Int() * kRandScale`. Evidence: cl /FAs experiments build/agent_esc2/x/t1-t5.cpp, harness runs below.

FUNCTION TABLE
va | size | status | attempts | note
0x001A5F90 | 0x4A | MATCH | 1 | trafficmodels CSpawnWeights::Pick, via random.h change only
0x001A5DC0 | - | MATCH | 1 | trafficmodels RandomTime: open-coded step -> g_trafficRandom.Int()
0x001A6590 | - | MATCH | 1 | trafficmodels PickSlot: same
0x001553D0 | - | MATCH | 1 | audio_020, random.h change only
0x001556C0 | - | MATCH | 1 | audio_020 ShuffleBytes: local NextRand() -> g_soundRandom.Int()
0x00153AA0 | - | MATCH | 1 | audio_020 ShuffleShorts: same
0x00153950 | - | MATCH | 1 | audio_020 BuildOrder: same
0x001A9040 | - | MATCH | 1 | traffic_004, random.h change only
0x00142020 | - | MATCH | 1 | audio_009 PlayStart (bonus: annotation blamed default-store scheduling; it was the RNG)
0x0008D630 | 0x8E | MATCH | 9 | screens_031 PickRandomUnlocked: RNG fixed by Int(); remaining regalloc fixed by `return id;` inside the loop instead of `break` (variants: n==pick, unsigned pick/count, decl order, rand local, j loop, early return 0)
0x00044FE0 | - | NONMATCHING | 5 | sparks CScrape::Reset: RNG part now identical; still keeps 0 in EDX for the zero stores and moves the time store later (game stores immediates); tried lists[1].count, lists+1, rand local, int store for flags/buffer
0x0005FFD0 | - | NONMATCHING | 0 | frontend_001: not RNG-related (i in EBP vs EBX); FeRandInt removed in favour of g_feRandom.Int(), 0x60120 still MATCH
0x00048800/0x487A0/0x4D800/0x4D8B0/0x4D940/0x4B1C0 | - | not-attempted | 0 | render/C_vt_003AB368: none of these involve the RNG (conventions / and esp)

Matched 10 newly (attempted 12 RNG-touching functions, assigned 10 listed + found 0x142020 and checked 0x5FFD0/0x44FE0).

COPIES SWITCHED TO THE CANONICAL FORM (no match lost; each TU re-run)
- include/core/random.h CRandom::Int (the canonical step), src/core/random.cpp CRandom::Float -> Int()
- include/frontend/eventcars.h: FeRandInt deleted; src/frontend/frontend_001.cpp uses g_feRandom.Int()
- src/audio/audio_020.cpp: static NextRand deleted; uses g_soundRandom.Int()
- src/world/trafficmodels.cpp: 0x1A5DC0/0x1A6590 use g_trafficRandom.Int(); CTrafficWorld::RandomLane
  (0x1A30B0, separate m_seedA/m_seedB members) and harness/world/trafficmodels.standins.cpp CarCheckLane
  rewritten to the two-statement form
- src/game/gameobj.cpp CRandomGen::Next, src/audio/audio_015.cpp (0x14A6B0, 0x14D580),
  src/audio/audio_016.cpp (0x151EC0), src/fx/C_vt_003B122C.cpp (0x17DF50 tail): two-statement form,
  results unchanged

NEW RULES (written to docs/research/ltcg-matching.md "CRandom step" and docs/RULES.md one line)
- RNG step: always CRandom::Int() (a = (a<<16)+(a>>16); a += b; b += a;). One expression is reassociated.
- General: when VC7.1 reassociates a sum of three loads, assigning the partial sum to the lvalue and
  doing `x += y` as a separate statement keeps the order; a temp local does not.
- Loop search returning a 64-bit id: `return id;` inside the loop vs `break` changes which register holds
  the id high half / the pick (0x8D630).

MERGE ITEMS (header owners)
- game/gameobj.h CRandomGen {m_a, m_b; Next() 0x15510} duplicates CRandom {a, b}; likely the same
  class (CRandom::Next out of line in the gameobj TU, Float at 0x48760). Fold when convenient.
- audio CTrackAudio m_randA/m_randB and CTrafficWorld m_seedA/m_seedB (+0x36348) are embedded CRandoms;
  could become `CRandom m_rand;` members using Int() (on a this-homed generator both forms compile the same).
- gamemodes/modes007.h `char g_64ACE8[]` (0x64ACE8) is a CRandom (RNG step at 0x106FF2).

PROPOSED symbols.csv ROWS
0x0064ACE8,g_random64ACE8,data,CRandom,likely,disasm,inlined CRandom::Int step at 0x106FF2 (also passed to 0x10DCA0; modes007.h g_64ACE8)
0x00478A38,g_random478A38,data,CRandom,likely,disasm,inlined CRandom::Int step at 0x116A2E
0x0040FBB8,g_random40FBB8,data,CRandom,likely,disasm,inlined CRandom::Int step at 0x1427B8 0x142D8F 0x146822 0x147859 0x147BE4
0x0047A078,g_random47A078,data,CRandom,likely,disasm,inlined CRandom::Int step at 0x152DB9

FULL PROGRESS COMPARISON (build/esc2_before.json vs build/esc2_after.json)
1393 -> 1416 matched. My TUs: +10 (listed above), no losses. Other changes are concurrent batches:
screens_017, widgets_010, crashprops, C_vt_003B1108, vehiclemodel (new results), and
cg1/render2d_006 showed empty results in the after-run (file rewritten 17:58 by the render2d batch
mid-run); re-run at 18:07 gives 7/12, not affected by random.h (it doesn't include it).
PROGRESS.md not edited (left to the coordinator).
