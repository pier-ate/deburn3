# Matching notes: include/fx/effectsmanager.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc42: the SFx*Car / SFx*Def / SFx*Dmg views below are SCarBody (car), SCarDefinition (car+0xCC0),
SCarPartModel (def+0x40) and SCarDamage (car+0xCC4); SFxWheelRec is SCarWheel (car+0x820).

`void HitSound(CB3EffectsManager *fx, int type);`
0x186BB0 (this=EDI, type=ESI, fx on the stack, ret 4; h2b: fx first)

`float minSpeed, maxSpeed, minRate, maxRate;`
(q18x) no constructor: only a list with named constants is filled at start-up

(q13x: the names of the three and of g_fxGlassCone decide their .bss order, docs/research/bss-order.md)

0x181900 (car=EAX, pts=EDI, fx on the stack, ret 4; CB3EffectsManager::UpdateCrashingVehicleEffectsPoints; not yet decompiled).
esc219: car before pts (both callers set up pts=EDI before car=EAX: R9 reverse declaration order).

0x00186E70 (req=ECX, fx on the stack, ret 4; h2b: the game's caller loads req, then pushes fx, so fx is the
first parameter: probably a member of the effects manager).

0x188600 (tbl=EAX, vel2=ECX, arg=ESI, five stack dwords, ret 0x14; not yet decompiled).
esc219: vel2/tbl declared after the stack params p/vel1 (esc210 rule): vel2 then takes ECX and the
stack vel1 EDX, as in the game; (arg, vel2, tbl, p, vel1, ...) gave vel2=EDX (0x188600 10 -> MATCH).

0x184AD0 (car=EAX, kind=EDI, arg/car2/pos on the stack, ret 0xC). kind declared last (esc248, from
decompdecomp): arguments are evaluated right to left, so its cue-table lookup comes before the pushes as at
the game's call site (FxHitContact 0x183CEA: car2 in EAX, kind in EDI).

0x186C20 (car=EAX, fx=EDI, caller-pop; h2b: fx declared first, the game's call loads car, then fx).

0x189D50 (this=EAX = g_fxFireSys, three stack dwords, ret 0xC; not yet decompiled): spawns one flame at pos.
(q34x) Until now without members: one byte in the link, so UpdateSparks' five sparks and the generator lay over the neighbours.

`SSparkParticle m_sparks[5];`
+0x00 the car fires' sparks (SFxFireSlot, src/world/vehiclefire.cpp). dp1: their vectors' constructors put g_fxFireSys

0x184BE0 (this=ECX, fx and the two points floats by value on the stack, ret 0xC; not yet decompiled).
0x181130 (fx, car, pts on the stack, ret 0xC; DoVehicleGlass). `car` has the type the body reads (effectsmanager.cpp): a cast copy
of the parameter in the body rotates EAX / ECX / EDX (h6b).

`float       m_0c;`
+0x0C (q16x: the values of the table are floats up to its end)

0x184590 (src=EAX, car=ECX, fx and e on the stack, ret 8; caller 0x183CC1). Declared car first (esc248,
from decompdecomp): with its one call site (no driver call), (src, car) gave src=ECX/car=EAX.

(q34x) 0x0060DF78, the base of the fire segments' times: the effects manager's own clock (EndUpdate's m_time). As a float of its
own, which it was until now, it stayed 0 and every flame was as old as the race.
