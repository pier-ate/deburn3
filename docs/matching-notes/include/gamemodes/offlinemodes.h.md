# Matching notes: include/gamemodes/offlinemodes.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc685 (esc568 wrapper, a plain function): for callers that hold an aligned (CVec4 / CMatrix) frame. Called from
such a body directly, the whole-program link re-homes Func_10DCA0's ESI and the EBX `this` of the function it
forwards to (CSlotCar::Func_10DD20 0x10DD20) on the stack (sublinks: surfaces, score, playercarrumble,
net/networkplayer, fx/crashcount each alone with crashprops).

esc680: the slot-pair base's own slot 23, 0x278B0 (esc56's dead base-class virtual). Both slot-23 overrides of the
family call it qualified: 0x26B90 (six vtables) is a bare `jmp 0x278B0`, 0x273F0 (three vtables) calls it first.
Its address is nowhere in the XBE (the base vtable is discarded), but being virtual it keeps thiscall (this=ECX,
a/b on the stack, ret 8), which is what lets 0x26B90 be a tail jump; as the plain member OnRaceEvent the
whole-program link gave it regs[eax ebx edi]. It owns the +0x20 slot pair it reads.
q31x: the base of all eleven offline modes (their tables have the slots 65 and 66, the online modes' do not).

slot 65 (ret 8): 0x155C0 returns true (9 modes); 0x243A0 (0x3A9B18, 0x3A9FB8) is true when neither racer has a nonzero kind.
bool: 0x243A0's `mov eax,1` / `xor eax,eax` is VC7.1's codegen for a returned `&&` expression (esc20).

esc56: 0x276C0 and 0x27700 are this base's own slot 9 / slot 2 overrides. Every concrete mode overrides
both slots again and calls these qualified (V09 0x248F0/0x271F0, V02 0x25050/0x26050/0x26D30), so the
base vtable is dead (neither address is in the XBE) but they stay virtual: thiscall (R1), this=ECX.

`virtual void V05() { m_04 = false; m_40 = 0; m_05 = false; }`
q31x: folded into V04

`virtual bool CanRestart() { return true; }`
q31x: folded into 0x29800

q31x: the slots the six modes share, except where one overrides them (they were members of single modes and stood beside the tables).

`virtual int  V12() { return 2; }`
q31x: folded into 0x271E0

`virtual int  V36() { return 4; }`
q31x: folded into 0x1F30D0

`virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);`
q31x: folded into 0x2BFE0 (CModeCRacing's)

`virtual void V19(CCarEntity *) {}`
q31x: folded into 0x249B0

`virtual void V23(CRacer *a, CRacer *b);`
q31x: folded with C_vt_003A9048's 0x26B90

`virtual bool V45() { return true; }`
q31x: folded into 0x29800

`virtual int  Slot13() { return 15; }`
q31x: folded into 0x15640, 0x29800

q31x: 0x3A9650 (g_game+0x2DBAC).

q31x: 0x3A9C40 (g_game+0x2DB54).

q31x: 0x3AA130 (g_game+0x2DC5C).

`virtual int V10() { return 1; }`
q31x: folded into 0x1E8760, 0x24B90

q31x: 0x3A9FB8 (g_game+0x2DCB4).

`virtual int  V10() { return 7; }`
q31x: folded into 0x155E0, 0x1E8760, 0x17740, 0x24B90, 0x271E0, 0x29800

`virtual bool V33(int) { return true; }`
q31x: folded into 0x2B0C0, 0x29800

`virtual int  V10() { return 6; }`
q31x: folded into 0x15600, 0x271E0, 0x1F30D0, 0x297E0, 0x1E8760
