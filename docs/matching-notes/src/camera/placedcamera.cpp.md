# Matching notes: src/camera/placedcamera.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0015DA10 C_vt_003A9384::Fill

FUNCTION: 0x0015da10
(formerly not matching: : frame 0x148, calls and case order match; game evaluates GetMatrix() before loading car->m_204 for operator* (mov eax,[esi+8]; mov edi,[edi+0x204]; push after the call), ours pushes m_204 first; kind-1 add is addps xmm0,xmm1 into the shared tail store (ours xmm1); tried: fov split into two statements (48->46), pm local copy before operator* (46->43), depth(0), raw intrinsics, prod local, kind-first (helped), +=, raw _mm_add_ps, swapped Vec4Add, kind-1 copy local t as in FillPose 0x15DB50 MATCH (kept, ->38), esc118 out->Pose().FromMatrix(m) (game keeps out+0x20 in ESI across GetQuat, ->23), GetMatrix() * *cm with cm loaded first (50); hk5_01: MulMatrix(GetMatrix(), *cm) with cm first (build fails: MulMatrix defined later), car->m_204 read before GetMatrix via pm copy (45), cm + pm copy + pm*cm (45), cm + pm then m = pm*cm (76), GetMatrix result read as x.v after call (retslot esc179 hint, no change: game's edi=m_204 load before the call is the remaining diff); best score 23)
Fills the camera output from a placement: its matrix is used as-is (mode 0), offset by the
car's position (mode 1) or composed with the car's matrix (mode 2); FOV is scaled from a byte
to 0..120 degrees.
