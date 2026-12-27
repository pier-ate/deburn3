# Matching notes: src/frontend/screens/carselect.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc694: g_feLobby 0x5560F0 IS g_widgetMgr.m_w61C0 (0x54FF30 + 0x61C0). This TU uses both views in one
function (Slot0 0x71AF0), and two extern names are two objects in the whole-program link (one game address
mapped to two of ours), so the lobby view goes through the widget manager here.

esc66 (esc44 wrapper): called straight from the aligned bodies of Slot0 0x71AF0 and OpenCarShow 0x717B0,
FeVehicleIndexInClass 0xBCA70's callee CIdList::CountOfClass 0x1574A0 lost EBX in the final link.
h15d: the id by const reference (both words read next to the call as in the game; by value OpenCarShow scored 32, not 8).

esc527: the same wrapper with the SlotCar call inside it, so the `push 0` comes before the call
(Slot0 0x71AF0: push 0 / mov ecx,0x5560F0 / call SlotCar / push edx / push eax).

`#include "audio/soundmgr.h"`
g_soundMgr.m_musicMode 0x00411BE4 (set to 4 when a car screen opens; f42o)

esc59 (esc44 wrapper): OpenCarShow holds an aligned object, and a direct call from it into
FeSetScreenHeader 0x71F30 took EBX away as a parameter register below it (R11/esc57), moving WStrFormat
0x1B2FF0's arg4 off EBX and costing FormatOneString 0x72290 its match (p559). Called through this wrapper
(no aligned object) the subtree keeps its conventions.

g7: the backdrop colour copy. The game calls CVec4::operator= (0x116A0) out of line at 0x717b0's copy; written
in OpenCarShow's own body the operator's aligned temporary made OpenCarShow an aligned holder (esc570), which put
CB3CarViewComponent::Func_BFCB0 0xBFCB0's `this` (EBX in the game) on the stack in the whole-program link. The
call-free helper keeps the temporary out of the body (the moviegains.cpp CopyVec4 form, esc254).

w49z 118 -> 90: the three field stores of the prologue in the order class, owner, one (the game's loads: owner.hi -> ESI, owner.lo -> EAX,
one -> CL, shade -> EDI; the old order one, class, owner homed them in ECX/EDX/AL and put the helpMode zero in a register) and
`int helpMode = 0` declared before `s->m_35 = true` (the game's `mov [esp+0x14],0` before the [ebx+0x35] store). Tried: owner,
one, class (118); owner, class, one (99); m_layers[layer+1] store first (82 by row count but the stores' order is then wrong:
the game stores +2 first); a second m_layer read (98); class/index loaded before the stores (131). Left (90): the layer block
(game movsx into ECX, `lea esi,[ecx+2]; lea eax,[ecx+1]` both before the table reload, ours EAX / `lea ecx,[eax+2]` / `inc eax`);
FeVehicleIndexInClass(owner) after the class stores (game lo in ECX, then the stores, then hi in EAX, `push 0` after the loads;
ours hi first, `push 0` first); the Func_BD5E0 argument registers; and `mov al,1` between the last cmp and je: the game returns
true in AL, no caller reads it (0x66B62, 0x6E046 pop and ret), but gamelobby.drv.cpp (not ours to edit) defines a void stand-in
with this signature, so include/frontend/flowscreens.h cannot change to bool without breaking that harness.
w49ak 90 -> 80: the layer indices as two locals read from m_layer (`lo = m_layer + 1`, `hi = m_layer + 2`, declared before the fader
stores, as C_vt_003ABE6C / flow/awards write them): movsx goes to ECX as in the game. Left: the game keeps hi in ESI (`lea esi,[ecx+2];
lea eax,[ecx+1]`, the table load into ECX BEFORE the m_64 store, `shl esi,4` just before its store); ours `lea eax,[ecx+1]; add ecx,2`,
table in EDX after the m_64 store, `shl ecx,4` early (declaration order of lo/hi and `layer+2` first: same code). Tried, no gain:
`CgsID id = s->m_owner` for the CarShowIndexInClass call (the game loads the lo word into ECX before the class stores, hi after, `push 0`
after both; ours hi first, `push 0` first: unchanged). The Func_BD5E0 loads: the game reads m_class AFTER the `mov [ebx+0x24],idx`
store, ours hoists it above the idx pushes.
The first entry of the list's shown page.

## 0x000717B0 OpenCarShow

FUNCTION: 0x000717b0 OpenCarShow
h15d 32 -> MATCH: the id passed to CarShowIndexInClass by const reference (32 -> 8), the class stored through one chained
assignment (8 -> 6), CB3CarViewComponent::Open called whole in each arm instead of once with a flag local (-> 0).
History (the "Left" lists below are all solved): h13d 80 -> 37: the page base and the shown car set by two inlined helpers, the fader's
layer indices read before its stores, the shown class stored first, the list's index read back from the member (~870 forms
climbed). w49z 90; w49w 371 -> 118, 237 insns = the game's: the harness conventions are the game's now (w49t), so the
body was re-tuned: CarShowFillList gets isTeam / flag plain (the `!= 0` made setne/test pairs the game does not have: 371 -> 318);
the screen's fields through a file-local CCarShowState overlay instead of `int &` references into one raw pointer (the
references alias, so VC re-read cls / owner after every store; members let it forward: 180 -> 120); the owner tests read
the stored member (s->m_owner, the game's [ebx+0x10]) not the parameter (318 -> 299); the cls != 9 arm before the cls == 9
arm (299 -> 226); flags stored as two constants (`if (one) flags = 0x4000001; else ..`) then `|=` in an if/else (not `?:`: the
game's hoisted `mov esi,4` is reused by the final g_soundMgr.m_musicMode test); `notOwner` = false in the owner arm, true in the others
(the game's `xor cl,cl` / `mov cl,1`, no test/sete). Left (118): register homes in the prologue (the game reads owner.hi
into ESI first and keeps shade in EDI, ours reads `one` first); the helpMode zero store (game imm, ours the shared zero
register); the Func_BD5E0 argument loads (the game loads cls after the shownIndex store, ours hoists it); FeVehicleIndexInClass(owner)
reads lo first in the game; the `mov al,1` return value (the game returns true, the header says void: not changeable from here).
Tried and dropped: top/mid index locals for the layer block (same), helpMode declared first (130). Older f8a (431): the Open block as 0x72600's lo/hi
form is also 431 and gives `lea eax,[ecx+1]; add ecx,2`; the game has `lea esi,[ecx+2]; lea eax,[ecx+1]`. The MVP draft's template is CExtrasCredits::Show 0x80BD0.
The car-show screen (g_screenMgr+0x2B8): becomes the current screen, sets up the backdrop fader, the
header, the car list (CB3CarouselComponent::Func_BD5E0) and the car stats; `owner` (a lobby car) picks the
class from the car, otherwise `shade` is the class (9 = the event's car, given by `car`).

`fader.m_fade = -1.0f;`
b3x: 0x71867 stores +0x5C (0x54FF8C) before +0x60

## 0x00071AF0 C_vt_003AC044::Slot0

FUNCTION: 0x00071af0 ?Slot0@C_vt_003AC044@@UAEXXZ (matched esc527: the pad index is an int passed as (char); the SlotCar call inside the FeVehicleIndexInClass wrapper (its `push 0` before the SlotCar call) with the real body in the harness; the A68/flag/timer/phase stores in the game's order; `count <= 0` returns; the harness lays g_feLobby at g_widgetMgr+0x61C0 as in the game)
The lobby screen's per-frame step: back leaves (remembering the page and vehicle), accept picks the
car under the cursor, the d-pad moves the cursor, steps or pages the list.

`if (s->count <= 0)`
esc527 behaviour fix: no entries = no cursor input (0x71C20 jle to the epilogue)

## 0x00071F30 FeSetScreenHeader

FUNCTION: 0x00071f30 ?FeSetScreenHeader@@YIXH_K@Z
f40b: matched by FormatOneString's parameter DECLARATION order (dst, fmt, arg). The callee's registers are the
same for every order (arg EAX, fmt ECX, dst EDX), but the caller's set-up follows the declaration order: with
(dst, arg, fmt) / (arg, dst, fmt) the fmt load took EAX and was copied to ECX after the heap store (30-36);
(fmt, dst, arg) matches too, (fmt, arg, dst) scores 6, (arg, fmt, dst) 36.
Sets the page header text (widget g_widgetMgr+0xA98, style 0xE) for the screen opened with `mode`
and `id` (Show 0x717B0 stores both): a lobby page title when an id is given, else a per-mode text.

## 0x000720B0 C_vt_003AC044::Func_720B0

FUNCTION: 0x000720b0
f42i 106 -> MATCH: the cursor entry's flag is read as `m_entriesX[m_w61C0.m_pos]` in EACH arm (the game loads
m_pos inside both arms, `mov edx,[0x556334]` twice: EntryFlag 0xBEAE0 expanded with the member as its argument),
not through a `sel` local loaded once above the test. The one hoisted load held ECX across the arms, which moved
the m_id pair to EDX:EBX and cost `flags` its register (it sat on the stack, frame 0x14 for the game's 0xc);
esc506's "flags spilled" was this. Earlier: the 0x100 bit test as `flags == 0` first, the compare `mask == next`.
Refreshes the prompt-button overlay (g_widgetMgr+0xD80) for the lobby list cursor: the arrow, page and
accept bits of its flag mask and the help text under the cursor; nothing while the lobby is busy.
