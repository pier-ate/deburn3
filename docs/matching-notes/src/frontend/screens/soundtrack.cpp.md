# Matching notes: src/frontend/screens/soundtrack.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00083500 C_vt_003ABED4::Activate

FUNCTION: 0x00083500
(history: was NONMATCHING; dds1: m_538 branch, ActivateCaller through a volatile pointer, front-end globals in the driver escape (ddc's context); only the store order differs: the game stores g_feFade.m_screen/flag/timer/phase before this->m_9B8/m_9BC, ours hoists the m_9B8/m_9BC stores above them (7 operand, 3 moved); ResetSoundtrackFader helper (CONV_ALIGN16_OBJ) + g_musicPlayer.m_538 branch ported from ddc took 132 -> 27; tried earlier: direct call from HarnessEntry, noinline caller helper, CVec4 locals in stand-ins, SS_R7B stand-ins; best score 27)
Entering the soundtrack screen: sets up the caption, the hints and the fader, switches the music
player to mode 3 and starts the preview of the current soundtrack.

`SSongCell      cells[3][5];`
+0x878 per row group (m23w: two dimensions, 0x837F0 48 -> 0)

## 0x000837F0 C_vt_003ABED4_Layout

FUNCTION: 0x000837f0
m23w 48 -> MATCH: the cells are a two-dimensional array, cells[group][column], not cells[group * 5 + column].
Older notes: (m18w 48 unchanged, 14 builds: cell / obj / label addresses in locals 48, a slot reference 98, obj first in the cells 83-105, its store last 177, a cell pointer 419. m9w 48 unchanged, 9 forms: any volatile store or equal arms in the group loop stops its unrolling (1136). m5c 48 unchanged, 7 forms: the first cell's obj set earlier 73-103, the last cell's obj first 50. i9s 82 -> 48: table members, then its origin, then the columns in plain member order: the head
is right. Left: `lea ebx,[label 0]` + its store four rows early, 1.0f and 560.0f loaded earlier, the last icon store later. i5s 389 -> 82, frame 0x58 and 454 insns as the game: the three groups are a `for` loop that the compiler unrolls (each temporary's lifetime then spans all three copies, so the seven CVec2 keep separate slots), with every CVec2 assigned straight into its member. Left: the order of the first table / column stores, of the first group's cell stores and of a few constant loads (about 2,500 climbed store orders). Older notes on the three-call form: h14d (389 unchanged): ten forms of SongGroup's seven CVec2 (assigned from a temporary, set through a reference / pointer / by-value helper, declared together and assigned later, in a block, const references) give the same code; one inlined set-up per record 862; the groups written out 530; `CVec2 q[7]` 373 but frame 0x68; ~300 store orders and CVec4 argument forms 384 at best. h11d 515 -> 389 (behaviour fix: both bars' and the second label's scale is (0.5, 0.5), not (1, 1): XMM0 = [0x3B1684] at 0x83ABC..0x83BA2; the "tints" 0x5577E0 / 0x5577F0 are g_iconRects[19] / [20]). Left: the game keeps the group's seven CVec2 slots apart (frame 0x58); a `CVec2 q[7]` assigned per component does that (-16) and all seven as arguments give the 0x58 frame with the stores up front. Older: w61a 518 kept: the seven CVec2 temporaries as `CVec2 &` parameters of SongGroup bound to function-scope locals, assigned at use: 518, frame 0x48 (scalarised after inlining); all seven with initialisers at the top of SongGroup: frame 0x58 = game but 743 (constants stored up front, not sunk); four at the top, three at use: 588; w53a 665 -> 518: the bar tints (SSongTint now four ints) are copied dword by dword from a pointer view of the colour into `v->bar[g].tint.r..a` (the game stores each as [esi+0x4e0..]; the struct copy `tint = *(const SSongTint *)&g` made VC form `lea edi,[esi+0x4e0]` and store through it: -147 points, insns 461 -> 455 of 454). No effect (665 unchanged): the three CVec2 call arguments of Func_ECB60 as a file-local forceinline wrapper taking `const CVec2 &` (frame stays 0x48), all six declaration orders of box/corner/origin, the seven per-group CVec2 temporaries as one function-level `SSongTemps` struct passed to SongGroup (same frame 0x48: VC still shares the slots). Left: the game defers the last group's cell stores (0x8f0..0x924) between the Func_ECB60 argument builds and starts with a different order of the first stores (0x848/0x84c between 0x810 and 0x814); frame 0x48 vs 0x58. Older: w36b 880 -> 665 (insns 466 -> 461, game 454, frame 0x28 -> 0x48, game 0x58): SongGroup without reference aliases (`SSongRow &r = v->row[g]` etc. made the compiler form lea ecx,[esi+0x410] base registers: every store is now `v->row[g].field`, [esi+off] as in the game: 880 -> 671), the seven per-group CVec2 temporaries as named locals at their use (667) and one `zero` CVec4 for groups 0 and 2 (665); left: the game's table.origin / style.shadow temps share slot 0x38 while ours use 0x10.., zero at 0x40 and sel at 0x50 in the game, constant-load scheduling at the top (game loads four xmm constants first), 426 moved rows; older: functionally complete first pass (all stores, the 15 cells and the Func_ECB60 call follow the disassembly) but the build differs from the game in store order and addressing: the game addresses every field as [esi+off] (members of the screen, no derived pointers) in the order style, group 0 (label, row, bar, label2, bar2, its cells), group 1, group 2; ours keeps cols/cells/style as base registers and hoists constants; frame 0x28 vs 0x58 (the game's CVec2 temporaries stay in the frame); tried: reference views over the screen storage, a single zero CVec4 vs one per group; esc476 955 -> 880: the SSongView member view (every store [esi+off], no cols/cells base registers), the three groups as a forceinline SongGroup (the game's per-group CVec2 slots 0x8..0x3c repeat in each group), the colours passed as `CVec4(g.v)` temporaries (the game holds g_feFade.colour in XMM5 across the stores), the selected bar colour from g_feFade.m_white (0x557990, movaps), the bar tints copied as four dwords (SSongTint); with block-top named CVec2 locals the frame becomes the game's 0x58 and the count 454 = 454 but the score rises to 987 (slots constructed up front); a for loop over the groups stays a loop (1261); left: the CVec2 temp slots (ours share them, frame 0x28), the sel slot (game 0x50, ours 0x40) and the schedule)

m23w: [group][column], not [group * 5 + column]: that alone decides the order of these stores

## 0x00084260 C_vt_003ABED4::Slot0

esc600: IntToWStr written in an inline candidate. The aligned Func_84570 called it directly, which took its dst
out of EAX for the whole program (sublink string/wstring + this TU; the game keeps EAX). Same rule as worldtime's
RaceMsgDigits (esc598); harness scores unchanged.

The line break is appended with the header-inline string helpers (the game expands it at both sites).
f6c: the copy is a two-parameter inline string append with g_lineBreak passed in (the game sets the source
up before the destination copy: `mov ecx,0x3EAFE0; mov eax,edi`); a `src` local in the helper gave the
opposite order (16 -> 4).

Empties row i's three texts. matching (k3s, 4 -> 0): the helper works the addresses out again from (base, i); with the
caller's number / line1 / line2 pointers passed in it is 14, written in place 4 (row slot and line2 in ECX / EDX swapped).

## 0x00084570 __declspec

FUNCTION: 0x00084570
(esc411: AppendLineBreak copies with `*s = *src; while (*src) *++s = *++src;`; g_textBank escaped in the driver; colour.w
computed after the x / y / z stores. f6c: the line break goes through WStrCatInline(s, src).)
Refreshes the three visible rows of the soundtrack list (the selected song m_938 and its
neighbours): the row number, the "album/title/artist" lines, the second line with the song's
menu/race setting, and the row colour fading out with the distance from the selected row.

## 0x00084B10 SelectSoundtrack

FUNCTION: 0x00084b10
h2l/h4h: the dead spill of the player is the unused `this` of CMusicPlayer::LoadSoundtrack; the player is read into a
local before the call and m_9B8 is read again for the last store.
Selects soundtrack `index` (0 = the built-in one) into the screen's preset copy and starts it.

## 0x00084BA0 NextSoundtrack

FUNCTION: 0x00084ba0
esc154: the widgets stand-in file builds an instance to emit the vtable, so Release has this=ECX as in the game.
h2l/h4h: the scratch-register rotation came from CMusicPlayer::LoadSoundtrack's unused `this` (see 0x84B10).
Steps to the next soundtrack that has songs (wrapping to the built-in one), selects it, restarts
the preview and refreshes the soundtrack name in the caption widget.

## 0x00084CF0 ApplySoundtrackFlags

FUNCTION: 0x00084cf0 (i4s 8 -> MATCH: the mode is an int set in both arms of an if. History: only the tail: the game keeps the screen in ECX and builds the 1/2 mode in EAX (xor eax,eax; setne al), ours swaps ECX/EAX; tried: local player, ternary, bool local, song local first, g_options.m_3A direct, if-assigned mode (worse 19), inline set+select helper; sv81_05 also: g_options.m_3A+1, 1+x, mode local at top, unsigned mode, reused loop counter, song local, player reloaded via local, bool local (12), if-mode (9), Func_1539B0 stand-in reading m_548 (all 8 or worse); suspect: allocation order screen vs mode, maybe the Func_1539B0 stand-in shape; esc278 also: as a member C_vt_003ABED4::ApplySoundtrackFlags() (this on the stack, same ret 4 and same 8: the thiscall ECX preference does not apply), this->m_9B8/m_938 direct, a mode local, (int)(bool) + 1 (21); esc324: the driver's direct call removed (game 1 call site, ours 2) = same 8; class: regalloc tie; esc563: 500 s permuter --gen mix 8; f3c (all 8 unless noted): the flags byte and the mode in one reused unsigned/int local, an `unsigned char b` declared outside the loop as in ApplySongOptions (also reused for the option byte), i declared outside the loop, player local for the store only, static inline ShuffleMode(saved) / SetPlayMode(player, byte) / RestartIn(screen, mode), the tail as an inline member of a screen subclass (Restart(mode), Player()/Song() getters) or of a player subclass (SetMode, SetShuffle); 18: a bool helper or parameter, `1 + (x != 0)` through an enum, a `CMusicPlayerImpl **` for both reads; 34: e declared in the loop; best score 8)
Fills the song flag bytes of g_options from the chosen soundtrack (the game's table copy, or the
custom soundtrack's per-song info from the dashboard), then restarts the player in the mode the
saved option selects. Screen on the stack (ret 4).

`int mode;`
written in both arms (i4s): the sum lands in EAX, the screen in ECX

## 0x00084DD0 ApplySongOptions

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
