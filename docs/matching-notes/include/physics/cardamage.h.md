# Matching notes: include/physics/cardamage.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Canonical layouts of the car's physics/damage records (esc42). Every other header in physics/, vehicle/,
gamemodes/carparts.h, traffic/carview.h and the SFx* views in fx/effectsmanager.h sees parts of these same
objects through per-function "view" structs; this header lays them out once with every offset seen so far.
New code should use these; the views stay until their TUs are converted (MERGE ITEMS in
docs/research/physics-structs.md). Field names are placeholders unless a comment says otherwise.

The object graph (evidence: 0x125C37..0x125C4A pushes car+0xCC4 and car+0xCC0 and calls 0x12FEE0 with
this = damage+0x300; 0x18DDB6 does the same with damage = frame+0x90, effects = frame+0x390):

  car (SCarBody, CPlayerCar/CVehicle/CCarEntity)
    +0x0CC0 -> SCarDefinition      (matrix at +0, part model at +0x40)
                 +0x40 -> SCarPartModel (part count, part rest data, glow/steam/fire point lists)
    +0x0CC4 -> SCarDamage          (per-part pose matrices, state bytes, timers)
                 +0x300  SCarPartFx (embedded; the `this` of every physics/partdamage method:
                                     CPartFx/CPartDyn/CPartFxEnd/CPartBoxProbe/CPartProbe/CPartEffects)
                         +0x10 -> the definition, +0x14 -> the damage block itself, +0x18 -> the part model
    +0x0820  SCarWheel[4]          (0xC0 each; most loops start at +0x870 = &wheel[0].radius)

Sizes: only lower bounds are known for SCarDamage (>= 0x1034) and SCarPartModel (>= 0x16B8).
