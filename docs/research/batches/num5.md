# num5: names for numbers and locals in audio, cg1, camera, render, net, core

**Counts** (`qualitymap.py --show` over src/ and include/ of these folders): bare-number lines 608 -> 108, functions with short names 93 -> 63.
**Checks:** every file that was changed matches in the harness; so do the other folders under src/ that use the changed headers. No full link was made.

**Files done**
- audio, cg1/audio: music, sound engine, banks, game audio, track audio, effects, engine, traffic, streams, filter.
- camera: all shots. net, cg1/online: session, peers, players, joining, slots, lobby, buddies, link, clock.
- render: track meshes, skids, sparks, streaks, water, views, boost bar, sky, car model, shadow, flare. cg1: movie, timer, files, save device, 2D.
- New `include/core/loadsteps.h` (LOADSTEP_). Other lists are in the header of their class. XNETLINK_CONNECTED is now XNETLINK_BUSY: 1 means still coming up.

**New locals and parameters:** about 55 functions. **Step comments:** about 25, among them UpdateGameAudio, UpdateMenuMusic, ProcessNATData, the car mount camera and the flame tongues.

**What stays, and why**
- No list, or not proven: surface kinds (vehicleaudio 1140/1146, vehiclesoundset 272, playerengine 281), award kinds 2 and 0x88, track materials 6/7/8/10, KickPlayer mode 3, m_testState 7, buddy states 0-5, online errors without a text, lobby event kinds (sessionslots 264-279).
- True numbers: axes in core/matrix.h, bytes in unicode.cpp, %1..%4 in wstring.cpp, steps of countsounds.cpp.
- For the bytes: `+ 1` in CMusicPlayer::Restart (seen: the constant loses the match), and `+ 2` in streaks.cpp left alone for the same reason.
- Short names that are maths (a, b, t, u0, v0): intersection.cpp, spline tangents, matrix functions, blur and bloom vertices.

**Not finished:** short names in DrawBoostGlow, DrawBoostBarShatter, DrawBoostFlameBody, BlurSetup, DrawPart (radialblur), FlushFlareC, DrawLightTrails, DrawGlowPool, CVehicleAudioSet::Init.

**What I would do next**
- Use the lists elsewhere: race: SHAKE_, RIGMOVE_, CHASE_, KFS_, BLENDCLOCK_, CARVIEW_; frontend: CELLSTYLE_, NATSTATE_, ONLINEERROR_, MUSICMODE_; world: MESHRANGE_, SKYPASS_ (move it to a header); profile, game, gamemodes: SAVEPOLL_; app: TIMERMODE_; HUD: AWARDKIND_.
- world/environment.cpp: the locals `pos` and `colour` at the SetupFlareA calls are crossed (`pos` is the colour). Exchange the names.
- Better names: CLobbyClient::m_error (the login step), CB3BehaviourOffset::m_slot, CVoiceNode::m_kind, "Blur" in radialblur.h, PART_GONE3 (came off, still drawn).
- Make a list of the surface kinds. Merge TRAFFIC_SOUND_ and TRAFFICTYPE_ where they say the same.
