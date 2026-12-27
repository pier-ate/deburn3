# Matching notes: src/frontend/online/xblserver.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const char kLobbyServer[] = "xblburnout05.ea.com";`
0x00393090 (p5x: a constant array in the game)

The one-entry help box of this screen (no aligned object: keeps SetHelp's help in EBX, esc44).

## 0x00095F10 COnlineScreen3ABE44::Activate

FUNCTION: 0x00095F10 ?Activate@COnlineScreen3ABE44@@
(sv82_06: SetHelp help=EBX via the ShowHelpOne forceinline wrapper, esc44; the help text is stored after
the list fields, which lets it reuse the dead this register)
Makes this the current screen, shows the title, and the text box on a panel (the screen without a connect).

## 0x000962C0 COnlineScreen3ABE44::StartConnect

FUNCTION: 0x000962C0 ?StartConnect@COnlineScreen3ABE44@@
(esc151: MATCH from BuildText calling SetupTextBox through the member (frontend/textpanel.h: no hoisted EBX
zero, texture in EBX) and CBuddyClient::Create taking language as an int (pushed as is))
Rebuilds the text box and panel, opens the lobby session and creates the buddy client for the login.

## 0x00096520 COnlineScreen3ABE44::PollAuth

FUNCTION: 0x00096520 ?PollAuth@COnlineScreen3ABE44@@QAEXXZ
i4s/i4o 10 -> MATCH: phase 1 polls through PollLinkDrop, whose dead m_14 read is volatile and written AFTER the stamp
(the compiler moves it in front of the store, into ECX, as the game's 0x966BF).
(older notes; w56b: promoted from the B3_FINAL_DRAFTS / XBL_POLLAUTH_DRAFT-only draft to the scored body (the harness stand-in is gone): 467 (the stand-in's score) -> 13 with Slot0 0x964F0 still a MATCH. The harness 0x1B7A40 stand-in now takes link in EDI (link stored before and after its first call, this used after every call), so PollAuth's this stays in EBX as the game's (esc194's "next"); 0x1B9480 takes this in ECX (OnlFast first), 0xFC5D0 reads this before its call (this=EAX). Left: the game's dead `mov ecx,[0x57BC3C]` in phase 1, loaded BEFORE the clock stamp (phase 0 loads it after): a MATCH_VOLATILE read in a phase-1-only helper restores it (insns 130 = 130) but scores 18, the load goes to EAX where the game's is ECX; a volatile read in the shared helper breaks phase 0 (46); the 0x1B7A40 stand-in takes this directly in ESI where the game's arrives in EAX and is copied (ours `mov esi,imm`, the game `mov eax,imm` and ecx before edi); esc64: it was built in the final link only because a carried-over blob's call to CSfxPlayer::Play 0x141010 forced Play's standard convention on its ~140 src callers; Play is src-defined now. Relink with ltcgfull before landing (w55b). Older notes: esc347: the default build's score (467, scores.tsv) was the driver's stand-in, not this draft; esc194, measured with /DXBL_POLLAUTH_DRAFT (the driver then drops its stand-in; Slot0 0x964F0 is 25 there, MATCH with the stand-in): 244 -> 85: PollLinkState helper (unsigned short clock, the switch on its result: the game's dec/je chain and the dead g_fe_57BC3C read in phase 1), g_audioTime, CONV_ALIGN_OBJ gives the `and esp,-8` frame, the 0x1B9480 stand-in all-stack; left: this arrives in EAX (kept in EDI, started in BL) where the game has this=EBX and started spilled to [esp+0xf], because the game's 0x1B7A40 takes link in EDI (regs eax ecx ebx edi) and our stand-in takes it on the stack; next: a 0x1B7A40 stand-in with link=EDI; (p264: passing g_audioTime (non-volatile float, 0x4AE200) to Func_1B7A40 gives the game's `mov edx,[g]; push edx`, not g_timeNow; a dead CVec2 local does not create the frame): the game has an EBP frame with `and esp,-8` and this in EBX, a bool spilled to [esp+0xf] (EBX is this, so no byte register); ours has no frame, this in EDI and the bool in BL; tried: u/int clock, started-first order; stand-ins for 0x1B7A40/0xFC5D0/0x1B9480 guessed)
f38y (12 -> 10): difference 1 below is fixed, 0x1B7A40 is declared (link, a, b, time) now; g_fe_57BC38 / 3C are
g_xnetLink.m_10 / m_14 (score unchanged by that). Left: only the dead m_14 load of phase 1 (one instruction).
The same poll idiom is inlined at five sites: its result is used at 0x96552, 0xFC6B4 (load AFTER the stamp) and
discarded at 0x966BF here and 0xFC8CD in CNetSession::Func_FC710 (dead load kept BEFORE the stamp, in the
register after the clock's). Also tried: `s = m_14; m_10 = clock; m_14 = s;` (the store-back and the load are
both removed, 10), the m_10 / m_14 pair returned by value from the inline and discarded (10), the pair read
back as one __int64 result (47: phase 0 gains a sign extension and the dead half is still removed).
f38w (12, unchanged; two separate differences left):
1. `mov ecx,0x102B50` before `mov edi,&g_xnetLink` in the game, the reverse here. Register arguments are loaded
   right to left, so the real parameter order of 0x1B7A40 has link LEFT of a: (link, a, b, time) fits the pushes
   (time, then b) too. The declaration is in include/net/netsession_min.h with the body in
   src/cg1/online/online_001.cpp, both outside this batch: merge item.
2. The dead `mov ecx,[g_xnetLink.m_14]` of phase 1. Discarding forms that all leave nothing: an empty switch on
   the result (`case 1: break;`, `default: break;`, three empty cases), an empty `if (.. == 1) {}`, a comma
   expression in the `if (started)` test, an unused `int state` local, `else if (state == 1) return;` after the
   started block; a plain read placed before the stamp is removed too (12); forms that use the value cost a
   compare (13, 16). A volatile read before the stamp lands in EAX after the started reload (17), not the game's
   ECX in front of `movzx eax,si`.
Authentication: phase 0 waits for the Xbox Live link and starts the lobby connection, 1 starts
the session and waits for it, 2 waits for the lobby connection.

## 0x000966F0 COnlineScreen3ABE44::PollConnected

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
