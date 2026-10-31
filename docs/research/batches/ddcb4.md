ddcb4 report (12 functions assigned; 7 MATCH, 5 NONMATCHING)

va | size | status | attempts | note
0xA8EA0 | 0xd8 | MATCH | 1 | PollLobbyRequest: Play tail written in each switch case (ddc form), no shared tail
0xA7FF0 | 0xf4 | MATCH | 1 | ResetMenu: static __forceinline SetMenuItem(item,text,enabled) helper + menuList local (ddc)
0xA8BA0 | 0x1c4 | MATCH | 1 | Func_A8BA0: spritePos = pos - pivotMul*size; spritePos.y += 2; root local; root->pos = spritePos
0xA84A0 | 0x22d | MATCH | 1 | Func_A84A0: SetMenuItem helper, if/else for the four flags, menuList assigned per arm
0xA9120 | 0x281 | NONMATCHING | 0 | not ported: ddc's copy is itself NONMATCHING (back arm inside the loop; ours differs but same family); left as is
0xA7A00 | 0x334 | NONMATCHING | 0 | not ported: ddc's copy is NONMATCHING with the same note as ours
0x83500 | 0x2d5 | NONMATCHING | 1 | Activate 132 -> 27: ResetSoundtrackFader helper (CONV_ALIGN16_OBJ) + m_538 branch; left: game stores g_fe* globals before this->m_9B8/m_9BC, ours hoists the m_9B8/m_9BC stores
0x8B370 | 0xca | MATCH | 2 | CompareBoardRows: ddc's single if/else around the a[1] split, flag pairs as `!a[2] && b[2]` / `a[2] && !b[2]`
0x8A340 | 0x2c6 | MATCH | 3 | DrawPromptText: SPromptQuad + Vec4Min (collisionhull.h) form; cut mark is L"\x2026" at .rdata 0x3925AC (ddc's D_003925AC was the same 2 bytes; "& " would be a different object, harness DATA? warns)
0x804D0 | 0x1ef | MATCH | 3 | Slot0 C_vt_003ABF44: list.pos-- / ++ in place, `int selected = list.pos`, break out of the switch to one Func_806D0
0x7A6C0 | 0x4c4 | NONMATCHING | 0 | not ported: ddc's copy is NONMATCHING (same Down-arm cross-jump note); ours stays at best score 56
0xC1ED0 | 0x313 | MATCH | 3 | Func_C1ED0: ddc structure (if (m_active) {...}, names lineStart/lineEnd/tagText); needed ddc's driver too: real FeWrapLine body (NEED not W) in harness/frontend/widgets/C_vt_003AB540.drv.cpp and CallC1ED0 ALIGN_PROVIDER noinline helper

TU: online_004 HEAD 18 -> now 22
TU: C_vt_003ABED4 HEAD 6 -> now 6 (Activate 132 -> 27, still NONMATCHING)
TU: C_vt_003ABF04 HEAD 16 -> now 18
TU: C_vt_003ABF44 HEAD 1 -> now 2
TU: screens_014 HEAD 4 -> now 4
TU: C_vt_003AB540 HEAD 2 -> now 3
No previously matching function regressed (compared build/progress.json per file, via build/agent_ddcb4/cmp.py).

Rules learnt
- The batch list was not "matching in ddc" for 0xA9120, 0xA7A00, 0x83500, 0x7A6C0: ddc's own FUNCTION lines carry NONMATCHING with notes equal to ours. Check the ddc annotation before porting.
- A hand-written FeWrapLine sink stand-in in a driver costs the callers their call set-up (C1ED0 136 with the sink, 27 with the real body, MATCH with the provider helper). Copy ddc's driver bodies together with the source body.
- A tiny static __forceinline row-setter (SetMenuItem) decides the register plan of ResetMenu / Func_A84A0 (6 -> MATCH, NONMATCHING -> MATCH): inline helper beats open-coded stores for text/enabled/highlight triples.
- When a harness DATA? line names a string object ("& " vs U+2026), fix the literal: orig .rdata bytes '&',' ',0,0 as wchar read 0x2026.
- Slot0 0x804D0: in-place `list.pos--` / `++` reads pos once into ECX as the game does; a pos temp int forced movzx.

Merge items (header changes needed): none (no shared header edits; added `#include "vehicle/collisionhull.h"` in C_vt_003ABF04.cpp only).

Proposed config/symbols.csv rows: none.

Pack corrections: the pack's "already defined" rows did not say whether ddc's version was also NONMATCHING; the ctxpack could print the ddc FUNCTION annotation next to each row.
