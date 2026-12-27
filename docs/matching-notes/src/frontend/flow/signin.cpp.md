# Matching notes: src/frontend/flow/signin.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0xA4900: list screen open (screen, a, b), all on the stack, ret 0xC: COnlineScreen3AC08C::Activate,
called as the member in every build (esc54; the stdcall OnlineListOpen view was a final-link alias).

## 0x0006E370 FlowState170_Mode4

FUNCTION: 0x0006e370
ddc port (MATCH 11/11): case 1 as an if/else with both arms calling Func_FC9F0 first, volatile int* compares.
(formerly NONMATCHING score 1: default `jne` lands on the case-3 ret copy, game's on the final ret; tried: inline bool helper with returns + switch fallthrough (63 -> 1), return/break per arm, default: break, if/else in case 1 (7), if/else-if form (79), duplicated case-3 body with return (7), goto into case 3 (1), guard return (22), switch default return (20), plain-read helper (20); suspect: which identical ret copy the default edge picks; best score 1)
The m_18 chain is an inlined bool helper with per-test returns (esc23). The helper reads the field as volatile: with a plain read the
game's reload per compare is lost and the score is 20 (hk1_01).
Sub-state 4.

## 0x0006E3E0 FlowState170_Mode5

FUNCTION: 0x0006e3e0
Sub-state 7 (b2x: jump table 0x6E660).

## 0x0006E410 FlowState170_Mode6

FUNCTION: 0x0006e410
(esc158: the entry `push edi` is the aligned frame: OnlineListOpen 0xA4900 is aligned in the game, so its
stand-in carries W4A_NEEDS_ALIGNED and Mode6 keeps the save at entry; without it, score 12.)
Sub-state 4 (b2x: jump table 0x6E660): result=EAX, state=ECX.

## 0x0006E480 FlowState170_Mode7

FUNCTION: 0x0006e480
Sub-state 5 (b2x: jump table 0x6E660).

## 0x0006E4C0 C_vt_003AC170::OnMessage

BEHAVIOUR FIX (b2x): the arms called the wrong handlers (the harness masks call targets). Jump table 0x6E660:
6 -> 0x6E544 calls 0x6E370, 7 -> 0x6E555 calls 0x6E3E0, 4 -> 0x6E566 calls 0x6E410, 5 -> 0x6E577 calls 0x6E480.
The functions keep their old names (they are numbered by address, not by sub-state).
