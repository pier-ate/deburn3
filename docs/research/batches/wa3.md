# wa3 (round 9): names for the one-letter locals outside effects, physics and the camera

37 files, 52 functions. Only locals and parameters were renamed, and the comments that cite them; some short comments were added.

| Area | Functions |
|---|---|
| world | the wrong-way wall (AddWallTristrip, AddWallQuad, GatherQuad, GatherWalls), WorldStream_CullBlocks, RenderTraffic, UpdateLoad, StartDueCars, FillLink, CTrafficAxle::Probe, TmSplineBasis, StartExplosionFire, SampleLight, RenderBackdropTexture |
| vehicle, traffic | SegmentSegmentDistance, BlastObject, DoCrashBreakerBlast, SignedAngleAbout, UpdateCrashingTraffic, StartRaceCarCrashing, CCrashObj::Init, RepositionCarInLane, ContactImpulseBox, CInertiaView::Init, ResetPartRecord, UpdateHingedPart |
| ai | UpdateOutOfRange, CheckSunkBelowRoad, AIDriftCross, CalculateSteerAngle, AILaneForward, AILaneBackward, AIBehaviour_StartPass |
| the rest | DrawList (streaks), PromptDrawArriving, FlowProjectCars, UpdateCollisionOdds, LookBasis, Dot4, MaxF3, CBoxCorners::Build, CastSegmentFloatMeshNearest, TransformPoints, compareTriangles, DrawNearTrafficBounds, four colour helpers, Vec4Cross, CBoostParticleLook, CTexRect |

Proof of the names that say more than the code beside them:
- left and right of a lane link: m_a is the left point (SideFlags, OutwardLeft; `m_quad` in the axle's header: left, right of points k and k+1).
- CalculateSteerAngle: what was called `up` is the side vector (upward x heading, and upward = heading x row 0); now `sideDir`.
- `idLow`, `idHigh` in roadnode.cpp: the two halves are written at once as one 64-bit id.

## Left

- `CRoadSegView::GetFwdFrac` (ai/ailane.cpp): A to D and a to d are the letters of the equation in its comment, and a to d change their meaning with each arm.
- `IntersectSegmentTriangle` (cg1/math/intersection.cpp): Moller-Trumbore's v0, v1, v2, t, u, v.
- `CryptMd5Transform` (eaonline/cryptmd5.cpp): X and a to d are the letters of RFC 1321.

## Checks

progress.py over the whole tree: 4254 of 4254, EA 433 of 433, no ERROR, no DRIFT. rwmatch.py xbpipe.c: 4 of 4. portbuild.py: all compile. No full link was made: some comments
in these files say that names set the order on the stack, so the next link has to prove it. Blocks written with tools/pairedit.py from the list
build/coord/wa3_renames.txt (build/coord/wa3_locals.py makes them; it leaves members alone and refuses a name that the function has already).

## Possible mistakes of the original

- `RepositionCarInLane` 0x18E3E0: `Lerp(nextPlace, herePlace, sliceFrac)` puts the car at the next node when sliceFrac is 0 and at this one when it is 1;
  everywhere else (GatherWalls, aiavoidance.cpp) 0 is this node. A car put back would stand up to one node off. Not in original-bugs.md; read in the code only.
