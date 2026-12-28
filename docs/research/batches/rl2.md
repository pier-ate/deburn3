# rl2: what each class is, for ai, audio, camera, cg1, core, fx, physics, race, render, rw, track, traffic, vehicle, world

Comments only. Of about 1,070 class, struct and union definitions 364 had no comment that says a role; about 240 of them have one now.
Nothing was built.

**Left without one**
- About 85 unions, unnamed structs and scraps inside a class or function, and 20 in `src/core/zerodata.cpp`, whose head explains them all.
- Nine small structs whose comment stands one or two lines above, over their neighbour or an `#if` (`SFxContactRec`, `SPackedVec2`, `CMeshSurface` ..).
- No user, so no role: `SRgba` (`src/render/trackmesh.cpp`), `CZero4` (`src/vehicle/playercarphysics.cpp`). Both could probably go.
- `src/physics/corona.cpp`: not touched, vw6 was rewriting it.
- Not known: the user of `CCamId`, `CDistanceEntry::width`, `CRelocSet::extra`. Only probable: `STrailCamHist`, the inputs of `SRwStreamInfo`.

**Wrong names (not changed)**
- `CLightRig`, `CShaderLighting`, `GetShaderLighting`, `SRigColour`, `src/cg1/movie/lightrig.cpp`: no lights. They are the six frustum
  planes of the RwCamera (+0x94, 0x14 bytes each: far, near, four sides). The note of 0x1C8F70 in `config/symbols.csv` is wrong too.
- `EnterCrash` 0x169390 and the files `crashcamerastate.*`: the rolling start of a race, no crash (`CB3PlayerCameraStateRollingStart`).
- `CRelocSet`, `CRelocGroup`, `CRelocItem`, `CRelocLeaf`: the career data, the same as `CB3ProgressionDataStruct`, `CChallengeSet`,
  `CChallengeGroup`, `CChallengeInfo`; nothing about cameras.
- `CRacerTags` is `CB3CrashScore`. `CRaceResults` holds the tags over the rivals' cars during the race, not its results.
- `CB3CameraEditor` loads camera clips. `CTrackBloom` loads the track's fixed part; `CMeshRenderer` and `CTexAnimOwner` are the same object.

**Wrong comments, corrected**
- `camera/relocdata.h` ("meaning unknown"), `race/crashcamerastate.*` ("while the car crashes and comes back"), the heads of
  `audio/engineslew.cpp`, `cg1/lightconsts.h` and `lightrig.cpp`; `track/series.h` named the wrong class as the same record.
- About 15 comments stood over the wrong neighbour (`CSoundBank`, `CRigidBodyFields`, `SCrashHit`, `SCarPayload`, `CFlowPathV` ..).

**Check**: `commentcheck.py` lists files of these folders with other code; those changes are of other agents (`CRoadTrack`, effects manager,
voice pool, `playerflow`), not of this job.
