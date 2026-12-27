# Matching notes: src/gamemodes/gamemodes_r043.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

gamemodes_r043: the game's source file of row 43 of config/xcu/header_profiles.csv. Part of gamemodes_007.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).

The bar's per-level tuning, as the game expands it in both arms of OnRacerResult (esc583: one inline
helper with the level as a parameter gives the else arm's `mov edx,eax` level copies and the game's
m_rate reload order; written out per arm 20).

Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size (the same
setter as gamemodes_013.cpp's, f38a). The test reads the stored flag back: with a constant false the
branch is dead, but VC removes it late, so the bar pointer keeps a second use and the game's
OnRacerResult has `add eax,0x119c; mov byte [eax+0x50],dl` instead of a folded `[ecx+0x11ec]` (f38p).

The time is an argument, as in C_vt_003A99A8.cpp (q19x: the helper must not be the first reader of 4.5).

## 0x00027250 CModeRaceSlots::OnRacerResult

FUNCTION: 0x00027250 ?OnRacerResult@CModeRaceSlots@@UAEXPAUCRacer@@PBUCRaceResult@@@Z (f38p MATCH: esc583's doubled m_full store is now BarSetFull(bar, false) above, one store whose dead read-back gives the pointer its second use, same code; esc583 MATCH: the m_full store written twice 20 -> 8 (one store folds opp+0x119C into [ecx+0x11ec]; `first->m_full = first->m_full = false` also matches), m_size read through opp 8 -> 6 (mulss operand order), the SetBoostBarLevel helper for both arms 6 -> 0; without the double store 31, without the opp read 2). History: NONMATCHING esc334: 46 -> 20. Behaviour fix: the game clears m_full (bar+0x50) right after SetRaceResult, before the tests, and the tail clears only m_55/m_56 (the old source cleared m_full at the end); the arms read through an `opp` local (no reload inside an arm), `fill <= 0` gives the game's comiss order. Left: the first store keeps opp+0x119C in EAX (`add eax,0x119c; mov [eax+0x50],dl`), ours folds it into [ecx+0x11ec] (tried a bool* local, a CRaceProgress* local, a static inline helper (27)); mulss operand order (m_size loaded) does not follow the source order (both orders give multiplier first; opp->...m_size * bar->m_multiplier 24). Older notes: logic and registers match; the game keeps "opponent + 0x119C" in EAX for the first/tail stores (add eax,0x119c, [eax+0x50]) and branches to the level-down arm out of line first (je 0x2733c); ours folds the offsets into [ecx+0x11ec] and lays the drain arm first; mulss operands swapped; tried: bar pointer local at top (150), local per arm, m_size*m_mult vs m_mult*m_size, 0<fill vs fill>0, drain temp, arm swap with ||/!(&&) (70, tie); suspect: the game's EAX pointer comes from a CBoostBar* temp shared across the first store and the drain tail; best score 70)
Slot 18 (ret 8; shared by 0x3A9B18/0x3A9770/0x3A9D50): copies the result to the opponent and
resets its boost bar to level 0, or steps it down one level when both flags are set.

## 0x00027500 CModeRaceSlots::V25

`CRacer *racerA = (CRacer *)carA;`
q31x: slot 25 hands the offline modes racers
