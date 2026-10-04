esc19: "a register parameter lands on the stack in our build" (Opus escalation, ~110 tool calls)

ROOT CAUSE (new rule R11, docs/research/ltcg-conventions.md; one line in docs/RULES.md)
A function whose OWN body (pre-inlining IL) holds an object of a forced-alignment type (CVec2 = __declspec(align(8)),
CVec4/__m128, __m64, any __declspec(align(N)) even align(4); local or temporary, even scalarised away) limits every
function it calls, directly or transitively through plain intermediates, to at most TWO parameters in EAX/ECX/EDX.
The lowest-ranked one (usually first used latest) goes to the stack: ret N grows by 4, `mov reg,[ebp+8]` reload.
Not triggered by: double locals / unions with a double (no realign either), provider realigners without a forced
local (ltcgfull: ClearRow->SetRowBars, PollExitPrompt->FeStartScreenBack keep 3), and a forced local inside an
inline helper that calls nothing (the caller still gets its `and esp,-8`, callees keep 3). An inlined helper that
holds the vector AND makes the call still restricts (the pre-pass sees the un-inlined call graph). Flags, module
order, caller count don't matter. e43's "16-class callers re-home EBX params" is probably the same mechanism (untested).
Evidence: research/phase4/conventions/e44_latethis.cpp, e44b_parity.cpp, e44c_who.cpp, e44x_t2..t10.cpp,
e44x_c_leaf/c_caller.cpp; game scans build/agent_esc19/scan3.py (direct callees of realigners take 3 scratch params
in 0.6-1% of calls vs 4.7% from plain callers: the game has the rule too) and scan4.py (the exceptions = this cluster).

Recipes:
 1. Driver: no CVec2/CVec4/CMatrix locals or temporaries (e.g. `g_x = SinCosVec(a)`) in HarnessEntry or any driver
    function on the path to the target; move them into their own noinline helper. Stand-in callers that pass vector
    addresses to a target: use static/global vectors.
 2. Source: a caller whose game frame realigns for a vector it only stores wrote it in an inline helper
    (AttachToPartner 0x4D8B0 -> static inline SetSlideStart).

TARGETS
va        | size  | status                     | attempts | note
0x487A0   | 0x60  | MATCH (was NONMATCHING)    | 3 | AttachToPartner's CVec2 into inline SetSlideStart + driver CVec2 locals to UVHelper; then cached `to->head` local
0x4B1C0   | 0xB1  | MATCH (was NONMATCHING)    | 1 | driver: SinCosVec/SinCosVec2 CVec4 temporaries moved out of HarnessEntry (SinCosHelper)
0x4D8B0   | -     | MATCH (bonus, was NM)      | 1 | inline SetSlideStart (keeps its and esp,-8)
0x4D940   | -     | MATCH (bonus)              | 0 | AttachToSelf, follows MoveSprite's convention
0xC7F10   | 0xD3  | NONMATCHING, conv now right| 2 | driver FeTitleSetStyle stand-in uses static CVec2s; left: divide order 1/570704 first + temp slots
0xB6ED0   | 0xBE  | NONMATCHING                | 4 | callers AddTallyRow/Rebuild hold the CVec2s whose addresses they pass; inline NewTallySprite helper tried and reverted (still restricts, t9). Open question filed.
0xB8690   | 0x9B  | NONMATCHING                | 1 | depends on 0xB6ED0
0xE4410, 0xE8B70, 0xD4700, 0xBFB50, 0x121C00, 0x53DE0, 0x3C0D0, 0x12D280, 0x219C0, 0x1A5790, 0x19A10, 0x75DB0
          |       | not-attempted              | 0 | budget. Check each with R11 first: does any caller/driver
            ancestor hold a vector local/temp in its own body? 0x3C0D0 (0x1834E0 passes CVec4 addresses: same open case as
            0xB6ED0), 0x12D280 (physics_002 driver helpers hold CVec4), 0x53DE0 (game caller 0x4E100 and16). The EBX/EDI ones
            (0xE4410 this=EBX, 0xBFB50/0x121C00 return slot EBX, 0x219C0, 0x1A5790, 0x19A10, 0x75DB0) are probably R11's
            callee-saved sibling (e43), not verified.

Per-TU progress (tools/progress.py <tu>): render/C_vt_003AB368 4/11 -> 8/11; frontend/widgets/C_vt_003AB490 3/6 -> 3/6;
frontend/widgets/widgets_002 8/13 -> 8/13 (edits reverted). No include/ edits, so integrate.py not needed.

FILES CHANGED
 src/render/C_vt_003AB368.cpp (SetSlideStart helper, MoveSprite head local, annotations)
 harness/render/C_vt_003AB368.drv.cpp (SinCosHelper, UVHelper)
 harness/frontend/widgets/C_vt_003AB490.drv.cpp (static vectors in FeTitleSetStyle stand-in)
 src/frontend/widgets/C_vt_003AB490.cpp (0xC7F10 annotation)
 docs/research/ltcg-conventions.md (R11, open question, experiments index), docs/RULES.md (R11 line)
 research/phase4/conventions/e44*.cpp (experiments)

OPEN
 - Game callers that pass the addresses of their own vectors (0xB6D00/0xB8690/0xB8730 -> 0xB6ED0, 0x1834E0 -> 0x3C0D0,
   0xC8F10 -> 0xC7F10) keep the callee's three scratch registers. Hypothesis: a second, non-forced 8-aligned vector
   type (union with a double keeps 3 regs in toy e44x_t10), or an unknown pre-pass condition. Would need a header-level
   experiment (frontend vector type) checked against all CVec2 frame matches.

SPLIT CORRECTIONS: none.  MERGE ITEMS: none.  SYMBOLS: none new.
