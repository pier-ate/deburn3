# Matching notes: src/frontend/screens/C_vt_003ABEEC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Equal arms (m15w): no instruction comes from the tests. This one keeps `layer` in use behind `lo`, so the two take
different registers (ECX, EAX); the one below only counts uses of `lo`.

## 0x00085F70 C_vt_003ABEEC::Activate

FUNCTION: 0x00085f70?Activate@C_vt_003ABEEC@@QAE_N_N0@Z (m15w 17 -> MATCH, 45 builds: m8w's form plus an equal-arm store on `lo > hi && lo > layer` in FeFaderBegin; either test alone 11. Older: m9w 17 unchanged, 18 forms on top of m8w's 7: the flag read first, a short layer, two copies of the layer 7; `t` in equal arms on `lo && l2` 11 (EAX and ECX swapped). m8w 17 unchanged, 137 forms, 7 at best, not kept: `hi = layer + 2` first, -1.0f read from g_k3B16C0 into a local, the m_64 / m_active / m_0B stores, `int l2 = layer; int lo = l2 + 1;`, a BLOCK_BORDER, then `t = lo ? hi * 16 : hi * 16` as the byte offset of the m_layers store: every instruction in place, left only the layer in EAX (game ECX), so lo is `inc eax` for `lea eax,[ecx+1]`. `hi = lo ? layer + 2 : layer + 2` alone 12, with the border 9, with the constant read before it 8. m7c 17 unchanged, 34 forms: a BLOCK_BORDER after the m_0B store 13, the m_layers load is then in the game's place and only the layer's register is left (ESI, game ECX); not kept. m4c 17 unchanged, 39 forms: a volatile m_0B store with a volatile m_layers read leaves only the registers (layer in ECX, hi by lea esi in the game). h17d 17 kept: the whole of Open expanded (backgroundopen.h) 18, 10 orders of its head 18-30. h6d 17 kept: 123 more forms of FeFaderBegin (layer reads, store orders, heap references), 16 at best. h4l 17 unchanged, 43 fader / tail forms: lo / hi
at any place of the store list 17 (23 without the `layer` local), the fader through the widget or a reference 18-36,
a SetLayerMode helper 36, the mode stores first 34, m_state before the fader 32, the tail block in both arms of
`if (m_local)` 119-243, no align object 282. The same helper text matches in C_vt_003AC06C::Show 0x86F70. esc533: score 73 is now ONE instruction plus jump offsets: the first Slot38 test loads the mode into EAX and copies it to ECX (`mov eax,[eax+0x1b8]; test; mov edx,[eax]; mov ecx,eax`), the game loads it straight into ECX (the third Slot38 site already does); tried esc533: a `mode` local, empty-then/else, De Morgan `!a || !b || !c`, an inline ModeSlot38() helper (all the same), the null test and the call through two different access paths (71: ECX load but `mov eax,ecx` for the vtable read); a permuter candidate. Older note, 96.9%: left were the first Slot38 call's register (game loads the mode straight into ECX), the count++ / text-bank load order before FormatInt, the fader block's g_feFade.m_texDict.m_layers load (game: after the m_0B store) and the register choice after Func_86D90; tried: fader indices from one layer read / at the stores, a `linked` bool local, a strings local before count++)
f8a (73, unchanged): the f7 menu-entry sweep is moot here, the seven-entry local arm and the n-indexed arm already
match row for row (only the first Slot38 site and the jump offsets it shifts differ). Two more forms of that site, both
73: the call through the unused ActivateSessionBool(mode, 0x98) helper, and `bool slot38 = g_session && mode &&
mode->Slot38(); if (!slot38)`.
f43d (73, unchanged): f42j's named session local (`void *session = g_session;`) with the mode read twice through it is
esc533's 71 form (ECX load, then `mov eax,ecx` for the vtable read: not the game's single read); with the mode
assigned inside the condition (`(mode = ..) != 0 && mode->Slot38()`) 73 again (EAX reused, `mov ecx,eax`).
h2l (73 -> 17): the mode's flag comes from an inlined helper with a bool result set under `if (g_session && mode)`
(first Slot38 site: 73 -> 50), and the number shown is a second local, `int number = count + 1` (its slot is
shared with count's; the scratch registers after it are the game's now: 50 -> 17). Left: only FeFaderBegin's
block: the game loads g_feFade.m_texDict.m_layers after the m_0B store, ours before the m_64 store, so the layer index
is in ESI instead of ECX. Tried there: the fader through a reference (18), no result (17), hi before lo (17, 24
with the reference), one layer read (33), the layer read through `w` (17).
Makes the screen current and builds its menu: the local mode lists seven fixed captions, the other
mode builds the action table (the third row only in a running series, the last caption by session
state), captions the title (in the two-player crash setup with the local player's number), lays the list
out, opens the fader and, for the local mode, rebuilds the voice row and reads the voice state.

## 0x00086D90 Func_86D90

FUNCTION: 0x00086d90
esc150: the final `pos` store goes through view->m_list, not the `list` pointer, so the dead `list->pos = 0`
store stays as in the game. esc187: the game's 12-byte local area (sub esp,0xc, vs our 8) is the stack-alignment
pad: Setup 0xF0EA0 is NEED and both callers (0x85F70, 0x863F0) align for this function; the driver's Setup
stand-in has ALIGN_NEED and calls this from an ALIGN_PROVIDER helper (esc160's two halves).
Rebuilds the sixth row of the menu with the next voice mode's caption (headset / speakers / off;
headset is skipped without a headset) and lays the list out again, keeping the cursor.

## 0x00086E70 Func_86E70

FUNCTION: 0x00086e70
(esc276: the row's enabled/highlight both cleared in the item, as the game stores them, and the
cursor restored through view->m_list (the sibling's form), which keeps the dead `pos = 0` store.
The earlier dead `CMenuItem tmp0` copy scored 11 but dropped the highlight store.)
Toggles the buddy client between online and offline presence, captions the sixth row with the
state it just switched to and lays the list out again, keeping the cursor.
