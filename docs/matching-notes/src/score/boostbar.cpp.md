# Matching notes: src/score/boostbar.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const char kBoostBarCfg[64] = "../Export/ValueDB/Score.cfg";`
0x003A2E48 (p5x: a constant array in the game, 64 bytes; score.cpp has its own)

CValueRegistry::RegisterFloat (0x1AEE20) inlined: the game inlines it here (its out-of-line copy
is called from the bigger registration functions). TODO(merge): RegisterFloat is probably a
header inline in core/valuedb.h.
esc230: __forceinline: the harness expands `inline` here, the whole-program link kept it out of line.

## 0x0017A3C0 CBoostBar::Reset

FUNCTION: 0x0017a3c0
(esc276: the game loads g_minBoostTime into XMM1 and multiplies by m_rate from memory; only the
MATCH_VOLATILE read of the global gives that operand order (RULES M5). Tried without it: g*r, r*g,
`m_minFill = g; m_minFill *= m_rate` (10), temp locals, a forceinline SetBoostLevel(this, 0) helper
(11), double cast, int copy of m_rate; storing m_rate before m_size flips the order too (2) but
moves the stores.)
Caller 0x192EC8 (racer set-up). Level 0 tuning; always succeeds.

## 0x0017A480 CBoostBar::Update

FUNCTION: 0x0017a480
(esc245, ddc's form: the end-of-boost stores written out in both arms, `now >=` and `m_fill <= 0` tests.)
Two callers (0x193698, 0x193E3D). Drains the bar while boosting and ends the boost when it runs
dry (or, for a minimum-length boost, once the minimum time is over); then updates the effects.

## 0x0017A530 CBoostBar::Add

---- score_001.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x0017a530
Adds earned boost, scaled by the bar's multiplier and the game mode's earning scale. Not while a
replay is showing. 13 callers (score handlers 0x1946D9.., game modes 0x29E7E, AI 0x171DEA).

## 0x0017A5B0 CBoostBar::TryStart

---- score_002.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x0017a5b0
Starts a boost if the bar holds at least the minimum and the recovery time since the last boost
has passed. Part of the boost already earned towards the next bar carries over. Callers: the
player car update (0x117F90) and the AI car update (0x105340).
