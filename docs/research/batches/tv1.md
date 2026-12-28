# tv1: is the name true? Physics, vehicle, traffic

**Files:** all 38 `.cpp` files of `src/{physics,vehicle,traffic}` and their headers. Read against writers and readers: everything
except the headers `carphyscallees.h` (calling notes) and the 64 texts of `vehiclephysics.cpp`, which were only compared with their members.

**Claims checked:** about 1,960 (counted roughly while reading). **False:**

| comment | local, parameter | enum constant | member | function | global | constant |
|---|---|---|---|---|---|---|
| about 115 | about 160 | 3 | 46 | 22 | 17 | 67 |

The first three kinds are corrected. The other 152 are rows in `build/names2/tv1.csv` (152 rows, only sure ones; nothing renamed).
**New since `1e592264c`:** all 152 names in the csv are older. Of the 1,983 lines I changed, 53 are from after it, 12 of them comments.

**The worst:**
- `trafficvehicle.cpp`: `behind`, `right` and the two `BLINK_` sides were reversed. `m_dodgeTime` and `krDodgeTime..` are a sharpness.
- `localplayercar.cpp`: `showIcon` was the slow motion; `fwd` was the camera's left; `krMinBoostToShow`, `krLowBoost` are seconds since the crash.
- `aicarphysics.cpp`: `drifting` was "attacking". `crashprops.cpp`: `krBombTime` is how long a crash lasts; a comment promised a roll that never comes.
- `cartags.cpp`: `scale` was the tag's age in seconds; the name is above the amount, not under it.
- `partdebugdraw.cpp`: `m` was the greatest corner and `M` the smallest. `corona.cpp`: four functions named "sparks" make smoke or fire.
- `vehicledamage.cpp`: `HitAllSides` hits two points a whole car outside the car (the original's mistake, now a comment).
- `trafficwreck.cpp`: `towing` was "has no front hitch point"; the impulse of the tow link is worked out and never used.

**New enums:** `CARLIGHT_`, `DAMAGEFX_`, `CARBUTTON_`, `RAM_`, `WHEEL_WRECKED`.

**Unclear:** `krSteepSlopeY` is a slope and a drag factor; `krPartEffectTime` (`gamemode.cpp`) goes into parameters that mean nothing of the
kind; `m_collisionOff` bits, `g_timeScaleMode` 1 to 6 and the surface numbers have no enum. Three `UnplacedConstants` files still have constants
nobody reads (`krSteerLeft`, `krFrontProbe` ..): their names cannot be checked.

**For other folders:** `neartrafficdebug.cpp` says 4 m, it is 16 m; `crashmode.cpp:373`, `eliminator.cpp:186`, `roadrage.cpp:456`,
`score.cpp:1374` pass bare `RAM_` numbers; `takedownslots.cpp:163` tests `m_buttons & 0x10`; `crashtags.cpp` declares `DrawTag` with `scale`.

**Checks:** `progress.py --no-map --jobs 2`: 4254 of 4254, EA 433 of 433, no ERROR or DRIFT. No full link, no `datacheck.py`. The csv
has functions in `// FUNCTION:` symbols (said in each row) and `.bss`/`.data` globals whose order needs the final link.
