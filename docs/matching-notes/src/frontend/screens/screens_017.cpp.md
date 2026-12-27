# Matching notes: src/frontend/screens/screens_017.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0007CD40 FeProfileScreenStart

---- screens_016.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x0007cd40

`g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_19 ^ g_widgetMgr.m_w0F40.m_18,`
b3x: m_19 first (0x7CEAE)

## 0x0007CF30 C_vt_003ABEF4::Slot0

FUNCTION: 0x0007cf30 ?Slot0@C_vt_003ABEF4@@ (h2l MATCH 79 -> 0: the B block of states 5 / 11 / 12 / 16 written twice (any split in two copies matches, four copies 259). `mov edx,3` before `push this` and `mov ebx,this; xor cl,cl` before the last push are what a block merged from two identical copies looks like. SUPERSEDED history: f43b 91 -> 79: states 6 / 7 add g_timeStep through the member expression `*(float *)((char *)this + 0x20)` instead of the `timer` reference local (a float local of the member, a pointer local and a dt local stay at 91); left: the state-5 / state-10 call set-up order below. Was score 91 (f10d: at the state-5 site the game also sets Func_D0890's registers before its LAST push (push c, b, text; mov ebx,this; xor cl,cl; push a) where ours and the matched 0x7DEE0 push everything first: both calls of that block have their last three / two set-up instructions reversed, so it is one property of the block, not of Func_D4700; tried f10d: the prompts widget through a reference local (150: Release turns into a virtual call), a forceinline (flags, c) helper for Release + Func_D4700 at both sites (91, no change);esc382, analysis only: the cross-jump needs `mov edx,imm` (D4700's c) BEFORE `push this` at every Func_D4700 site, as the game has here; ours always pushes this first, so the two tails differ by the mov edx and do not merge; the game itself orders them either way elsewhere (0x646A0: push this, then mov edx,esi), so it is a scheduling choice, not the stand-in's convention; tried: the driver's D4700 stand-in using this before c (91, no change); next: the real 0xD4700 body (C_vt_003AB5D0) in the driver; was 1157; esc260 ported ddc's body and its harness: the real CInput query bodies, keyboard/sfx/save stand-ins in screens_017.slot0.cpp). Left, scheduling only: the game cross-jumps state 10's prompt-bar call into state 5's (mov edx before push this in both, jmp into the shared push this; call D4700; call 141480 tail), sets the state-5 D0890's EBX/CL before the last push, and loads g_timeStep first (movss [g_timeStep]; addss [timer], as 0x6FDA0 does too); `g_timeStep + timer`, `+=` and a dt local all give ours timer first. The back-to-menu cases and the three save slots are written out one by one on purpose: those duplicate zero stores give the game's zero in EBX (ddc))
Per-frame update of the DRIVER DETAILS / NEW PROFILE screen (vtable 0x3ABEF4 slot 0, this=ECX),
only while the front end is in phase 5. State 0x11 is the name keyboard (g_widgetMgr.m_w0F40):
the pad moves its cursor and A presses the key under it. Every other state polls the message
box (m_w68F0) and acts on the chosen item: 0 = the first item, 1 = the second, 2/3 = back,
9..11 = save slot 0..2, 12 = B. State 6 counts the save time, 7 waits 1 s then shows the
result (mode 4).

`case 16:`
the same block again: the two copies are merged after scheduling (h2l)

`FeProfileMenuSetup(0, this);`
the state first, as 0x7D61F does (h18d)

f43b: the sum through the member expression, not the `timer` reference local: the game loads g_timeStep
first (`movss xmm0,[g_timeStep]; addss xmm0,[esi+0x20]`); through the reference ours loads the member first
for either written order.

## 0x0007DBD0 FeProfileMenuKey

FUNCTION: 0x0007dbd0 ?FeProfileMenuKey@@YAXPAVC_vt_003ABEF4@@H@Z
(formerly not matching: esc272 matched it by writing case 6/0x34's state=9 through the screen pointer instead of the `state` reference. Older notes: score 6 (esc261: case 6/0x34 reads the slot byte in the store expression, no local: DL like the game, 14 -> 6; left: our load is scheduled after the state=9 store, the game's before it; with the store statement first the load is first too but the g_options store then precedes the state store (6); a `char slot` local gives the right order but AL (14); `(char)SProfileScreenView::m_1c` read same 6). Before: score 14 (was 42; esc260 from ddc): only the case 6/0x34 slot byte goes through AL where the game uses DL (one byte shorter store, so later branch offsets shift by 1). The arms end in `break` rather than `return`: that, with the driver's 14 constant-key call sites, lets the compiler cross-jump state 5's copy of the 0x31 block into case 0's, the game's `jmp 0x7dc09`. Tried for DL (ddc + esc260): no local (DL, but the load moves below the state store), unsigned char/bool local, an int local narrowed at the store, statement orders, mode first. Older notes: tried: goto into the 0x31 label (compiler moves the shared block to the end and hoists state=2), goto to a shared close-prompt label for state 6/0x32, separate vs grouped 0x32/0x36-0x39 arms (dword table needs separate), mode local for the EDI constant; esc106: switch(key) form for case 5, `state = key - 0x2F`, case 5 falling into case 0 / goto to the case-0 key switch (score 42: jump threaded but the check is laid out before the dispatch, not after case 0); ours DOES cross-jump case 6/0x32's partial tail into the 0x31 block, only the whole-block copy stays; fixed: slot byte loaded before the state=9/0xF stores (B33/B38); hk3_34: state 5 check before the dispatch (prefilter) 145, state 5 as its own case before case 0 or as a switch with goto state0 both 42 = best; the game's state-5 `cmp 0x31; jne; jmp 0x7dc09` sits after the state-0 switch and needs the shared 0x31 block, still unsolved; best score 42)
Profile/save menu key handler (key=EAX, screen=ECX; called with g_screenMgr.m_s1810 from
0x68620): a two-level switch on the screen's state and the key, moving to the next state, opening
the prompt boxes and calling the state setup (0x7D8B0).

written through the screen pointer, not the `state` reference: the reference's
store is scheduled before the slot-byte load, this one after it (esc272)
