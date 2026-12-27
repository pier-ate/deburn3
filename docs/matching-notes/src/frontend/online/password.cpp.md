# Matching notes: src/frontend/online/password.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- online_002.cpp until q2x (tools/filemerge.py) ----

A 64-bit id as the two dword parameters the lobby request carries it in. The id is taken BY VALUE: that
copy is what leaves the game's dead store of the low dword on the stack (f38u).

## 0x00098E80 OpenOnlineScreen98E80

FUNCTION: 0x00098e80 ?OpenOnlineScreen98E80@@YG_NPAX0@Z
f38u 10 -> MATCH: the track / event ids go through SplitId(int &hi, int &lo, CgsID id). A forceinline's
by-value 64-bit parameter is a stack temporary; when both halves are read separately VC forwards both reads
but deletes only the store of the half read SECOND, so the half read first (`lo = (int)id`) keeps a dead
`mov [ebp-8],eax`. The destinations as reference (or pointer) parameters give the game's store order (hi
store emitted first although lo is assigned first); the same body storing through `p->m_params[i]` emits
lo first (4), and with hi assigned first the dead store is the high dword at [ebp-4] (21). No dead store:
a const CgsID & parameter, a CgsID local, a struct / union by value, one half read only (25).
History (NONMATCHING score 10 (esc257,ddc's PAL form: `if (pal50) { zero; |= 0x14; } else { SLobbyCreateParams *q = params; zero; |= 0x24; }` reading the flag in the test, 28 -> 10; left only the two dead [ebp-8] stores of trackLo / event lo; ddc's `volatile unsigned sink` takes them to [ebp+0xC] for 9, not kept (volatile policy). Before: score 28 (esc155, was 60; the Func_1B81B0 stand-in is now a pinned leaf that keeps ECX, as the game's body does, so the caller copies this with `mov edi,ecx`: 31 -> 28): the name buffer, the [ebp-0x48] word and the [ebp-0xC] pointer are one struct `{ UTF16 buf[0x40]; UTF16 empty[0x1E]; UTF16 *name; } s` passed as `s.name ? s.name : s.empty` (the 0x9EA20 form; its member stores are kept because its address escapes), with dst read into a local after fmt (alone 93, with dst first 31); everything up to CreateIdentGame's set-up now equal. Left: the PAL test `cmp byte [g],bl` with the zero store per arm, and two dead stores of the track/event lo dwords at [ebp-8] (the slot ShowTextPanel's CVec2 temp uses, so a block/inline-scoped memory local); tried esc155 for [ebp-8]: CgsID locals (address-taken casts, shifts, one reused), an SIdPair struct copy, a union, an unsigned local, a CgsID store into m_params[0], const struct references (none store); per-arm PAL forms 33-50. esc153 72 -> 60: the ShowTextPanel box height by const reference (read after the Alloc, as the game) and an R11 SetupPanelEx caller in C_vt_003ABE7C.enter.cpp (the game pushes the panel `this`); left: the dead stores (&name at [ebp-0xC] after the WStrFormat pushes, `spare[0]=0` word store, two at [ebp-8] before CreateIdentGame) and the order of the m_34=0 store vs the panel Alloc set-up; esc143 132 -> 72: esc141's help-text local (125), then a `SLobbyCreateParams *p = params;` local for the tail with the PAL flag read into a bool first and a byte zero store (the game holds request in ESI there and reloads it from [ebp+0xC] only in the NTSC arm); left: frame 0xCC with dead copies at [ebp-0xC]/[ebp-8] (game) vs 0xC4, the zero store per arm in the game (per-arm forms 74), the name-buffer offset. Before esc143: all calls, stand-ins, call set-up and ret 8 right; register allocation differs: the game keeps a zero in EBX for the whole body (xor ebx,ebx at entry; stores/pushes of 0 use BL/EBX), the request is reloaded from [ebp+0xc] at each use and the frame is 0xCC with a 0x82-byte name buffer at ebp-0xC8 plus a dead pointer store at ebp-0xC; ours caches request in a register, no zero register, frame 0xC4; tried: CONV_STACK on both params, volatile request, name[0x41]/[0x5C], ALIGN_PROVIDER caller; untried: reading request through the volatile at every use)
Opens the online "creating game" screen: shows the title and the help bar, formats the game name
into the screen's text block, shows it in a text box with a panel, resets the net session and
asks the lobby to create the identified game described by `request` (an SLobbyCreateParams
whose flags and tour track/event are filled in here); the game name is copied into the screen.

`bool __stdcall OpenOnlineScreen98E80(void *screen, void *MATCH_VOLATILE request)`
MATCH_VOLATILE: plain pointer scores 28 -> 36

The game reloads request from [ebp+0xC] at each use; a cached copy would live in EBX across the WStrFormat
call, and a caller holding EBX there takes EBX (arg4) away from WStrFormat in the whole program (esc72).

esc121: the header-inline ShowTextPanel (frontend/textpanel.h); its CVec2 offset temporary sits in
the inline helper, so it doesn't take EBX from WStrFormat (R11).
