Batch p212_aud report

va | size | status | attempts | note
0x001516C0 | 0x22a | NONMATCHING | 4 | CTrackAudio::Func_1516C0(pos), this+pos on stack, ret 8. Calls/constants/params match. Game reloads the local-racer count after each Func_1518F0 call and reuses that ECX as the HUD-loop counter; BL cleared before loop one; CSoundParams stores before both loops. Ours caches the count (callee known pure) and orders stores differently.
0x0013F610 | 0x22b | MATCH | 4 | UpdateStreamGroupMask(CAudioGame*), __stdcall. TU 41/44 (was 40/43).
0x001432A0 | 0x23b | MATCH | 5 | CSoundCurve::EvalPitch. audio_014 now 23/39.
0x001489B0 | 0x251 | NONMATCHING | 5 | CAmbientSlot::UpdateDoppler(pitchOut, gainOut, curveGain). Body, calls, convention match in shape; schedule differs: game loads driver ptr and speed copy right after the +0xDC store, uses EBX for pos copy (3 callee-saved pushes vs 2), reloads +0xDC into XMM6 after the dot products.

Counts: matched 2 / attempted 4 / assigned 4.

New matching rules
- Uninitialised-local reads in the not-found path of a search loop (mov ecx,[esp+x]; mov eax,[esp+x]) = two locals (`int k, i;`) assigned only inside the loop's found branch; the order of the two assignments sets which register is loaded first (0x1432A0: k=j-1 then i=j).
- Expression inlined into 3 exclusive branches: write the blend in each branch with a named local `float v` inside each branch block; a single hoisted `v`, or the whole expression inline in the ClampF argument, makes VC reassociate (v*0.5)*A into (v*A)*0.5 (0x1432A0).
- A float constant the game hoists out of a loop before the loop (movss xmm0,[g] with comiss against inline-asm Abs() results): don't escape that global in the harness; escaping it re-loads it each iteration (0x13F610 g_streamNearDist at 0x3EC240).
- `near`/`far` are macros under the XDK headers: don't use them as local names.
- `this` in EDX for a CSoundCurve-like member with locals in EAX/ECX: the loop locals decide it (0x1432A0 had this=ECX until the not-found-path locals were separate).

Split corrections: none.

Merge items (headers; only additions/field splits)
- include/audio/audio014.h: CSoundCurve pad00[8] replaced by float m_00, m_04 and pad14[4] by float m_14 (size unchanged, 0x2C); CAmbientSlot::UpdateDoppler(float*,float*,float) declared.
- include/audio/trackaudio.h: CTrackAudio::Func_1516C0(const CVec4*) declared.
- include/audio/listener.h: UpdateStreamGroupMask(CAudioGame*) declared (+ forward decl struct CAudioGame).
- src/audio/C_vt_003AD188.cpp local struct CAmbientSlots got bool IsAnyAudible() (TODO(merge): fold with audio014.h's CAmbientSlots). That file now includes netsnapshot.h, eventrequest.h, feloader.h, modec.h, C_vt_003AB4E8.h.
- Unnamed tables at 0x0047A034/44/54 (float[4] each: pitch curve gains A, B and descending speed thresholds C) declared extern in src/audio/audio_014.cpp (g_pitchCurveGainA/GainB/Speed): next to g_boostInVolume (0x47A030); real owner/name unknown.
- harness: removed the old EvalPitch stand-in from harness/audio/audio_014.doppler.cpp (now the real src function); added table definitions there; audio_014.drv.cpp defines g_trafficRacerDist[6][254].
- harness/audio/C_vt_003AD188.drv.cpp defines g_session, g_tracker, g_feLoader, g_localSlotA/CountA, g_feShowCars[5], g_clockState, g_streamNearDist, g_752D30/31, g_audioVolumeA; release.cpp stand-in CAmbientSlots::IsAnyAudible added.
- harness/audio/audio_015.drv.cpp defines g_hudHidden, g_engineDuckTime.

Proposed symbols.csv rows
0x0047A034,g_pitchCurveGainA,data,,likely,p212_aud,float[4] gains (EvalPitch 0x1432A0)
0x0047A044,g_pitchCurveGainB,data,,likely,p212_aud,float[4] gains (EvalPitch 0x1432A0)
0x0047A054,g_pitchCurveSpeed,data,,likely,p212_aud,float[4] descending speed thresholds (EvalPitch 0x1432A0)
0x0013F610,UpdateStreamGroupMask,function,stdcall,likely,p212_aud,rebuilds CAudioGame mask then SelectStreamGroupLevels
0x001432A0,CSoundCurve::EvalPitch,function,thiscall,likely,p212_aud,this=EDX a=XMM0 b stack
0x001489B0,CAmbientSlot::UpdateDoppler,function,thiscall,likely,p212_aud,this=EAX three stack args ret 0xC
0x001516C0,CTrackAudio::Func_1516C0,function,thiscall,likely,p212_aud,this and pos on stack ret 8; replay count cue
0x003EC240,g_streamNearDist,data,,likely,p212_aud,.data float 10.0
0x0060EA18,g_clockState,data,,likely,p212_aud,entity manager +0x18 (1 = running)

Pack gaps
- 0x13F610: the pack's "this" is CAudioGame (stack arg is the audio object with mask at +0); pack didn't say g_session/g_tracker/g_feLoader are one pointer type compared by address.
- 0x1489B0: pack did not name the class (CAmbientSlot) nor that its 3rd stack arg is the curve m_08 value; src/car pointer layouts (CTrafficDriver +0x90/+0xA0/+0xC4/+0x177) had to be matched by hand.
- 0x1432A0: header CSoundCurve fields +0/+4/+0x14 were hidden by pads; pack listed "points/numPoints" for another struct.
