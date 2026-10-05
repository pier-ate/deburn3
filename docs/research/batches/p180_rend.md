p180_rend report (src/render/radialblur.cpp). TU result: progress.py radialblur 11/17 (before: 9/12 incl. DrawScreenQuad; no regression).

va | size | status | attempts | note
0x0002F380 | 0xF3 | NONMATCHING | 7 | SetView: only schedule/regalloc differs (view*0xA0 address computed into ESI before the first push, raster fields loaded early, w/h/depth stores then the flag in EAX). Tried raw offsets, struct at this+0x90, struct at this, local for second raster, store-order variants.
0x000313E0 | 0x104 | NONMATCHING | 5 | BuildBlurMatrix (SH irradiance matrix, Ramamoorthi consts). Frame (and esp,-16) and rep movsd copy match using a plain float[16] struct + dead CVec4 local; only instruction schedule differs (game hoists constant/L8/L7/L3 loads, computes L7/L3/L1 products late). Permuter candidate.
0x0002EE70 | 0x11C | MATCH | 3 | CGraphicsManager::Func_2EE70: three-slot RW teardown via __forceinline FreeViewSlot (a loop over a table was not unrolled).
0x000302A0 | 0x121 | NONMATCHING | 6 | BuildDirectionMatrix(const CVec4 *n, float a, float b) returns CMatrix (3x3 rotation-like, row3 zero). Very close; only hoisted constant 1.0 load order / 1-b before negation and 1-d.y before 1-d.z differ. Permuter candidate.
0x00030150 | 0x141 | MATCH | 1 | ResetBlurSlotTable: now bool, returns true (the old driver stand-in was void); also resets the 0x45BB20.. level tables.

New rules
- A function the game copies out with rep movsd (not movaps) from an and-esp,-16 frame: use a plain `struct { float f[16]; }` local, copy with *(Struct *)out = m, plus a dead `CVec4` local to get the aligned frame (0x313E0). CMatrix::operator= gives four movaps.
- A loop over a table of offsets with calls in the body is NOT unrolled; the game's three-slot teardown (0x2EE70) is a __forceinline helper called three times.
- Driver: a CMatrix-returning call in HarnessEntry re-homes EBX params of other targets (RelocateBlurFile 0x31010 went EBX -> stack); put it in a noinline helper (R7d confirmed).
- ICF folds RW stand-ins that differ only by a sink name; give each its own sink and a different body shape (rwx.nogl.cpp).

Split corrections: none. (0x31330 TransformDirection HEADER_INLINE marker unchanged.)

Merge items (headers, additions only)
- include/rw/rwcore.h: added struct RwRect, RwRasterSubRaster (0x1DE810), RwRasterDestroy (0x1DE710), RwFrameDestroy (0x1DD3A0), RwCameraDestroy (0x1D94D0), all extern "C" cdecl, returns RwInt32 (RwRaster* for SubRaster).
- include/render/radialblur.h: added ResetBlurSlotTable (bool, 0x30150), BuildBlurMatrix (0x313E0) and BuildDirectionMatrix (0x302A0) declarations (the .cpp-local externs were removed). Harness: removed the driver stand-ins for the first two (they are real now); added harness/render/radialblur.rwx.nogl.cpp (RW stand-ins) and globals g_blurTabA/B, g_blurLevelLo/Mid/Hi, g_blurTabC/D in the driver.
- src defines nothing for the 0x45BB20.. globals; they are extern in radialblur.cpp (defined by the driver; ltcgfull needs a definition in a stand-in TU, .data zero-initialised at 0x45BB20-0x45BB8C).

Proposed symbols.csv rows
0x0002EE70,CGraphicsManager::Func_2EE70,function,thiscall-esi,medium,p180_rend,frees three view slots camera/frame/rasters
0x0002F380,CGraphicsManager::SetView,function,this-edi-ret4,medium,p180_rend,sub-rasters + view size/aspect for slot view*0xA0
0x00030150,ResetBlurSlotTable,function,eax-table,medium,p180_rend,-1 -> 0 over six ints and default level tables at 0x45BB20
0x000302A0,BuildDirectionMatrix,function,eax-result-3-stack,medium,p180_rend,3x3 matrix from CVec4 n and two floats (called by 0x303D0)
0x000313E0,BuildBlurMatrix,function,out-eax-src-ecx,medium,p180_rend,SH irradiance 4x4 matrix from nine coefficients
0x001DE810,RwRasterSubRaster,function,cdecl,high,p180_rend,RenderWare
0x001DE710,RwRasterDestroy,function,cdecl,high,p180_rend,RenderWare
0x001DD3A0,RwFrameDestroy,function,cdecl,medium,p180_rend,RenderWare (clobbers EBX/EDI per convprobe)
0x001D94D0,RwCameraDestroy,function,cdecl,high,p180_rend,RenderWare
0x0045BB20,g_blurTabA,data,int,low,p180_rend,two ints then float[8] x3 at +0x08/+0x28/+0x48 (0.1/0.35/0.7) then 0.225 and 0.925 at +0x68/+0x6C

Context pack gaps
- Pack did not warn that 0x30150/0x313E0 have driver stand-ins that must be deleted when the real functions go into src (duplicate definitions).
- RW callees 0x1DE810/0x1DE710/0x1DD3A0/0x1D94D0 had "no decl"; names recovered from bodies (RasterSubRaster, RasterDestroy).
- 0x302A0's caller 0x303D0 and its args (pointer, float, float; 0x3FB780 CVec4) were only visible via the call site.
- Note: I accidentally deleted DrawScreenQuad (0x2FFE0) from the src while editing and restored it; it still matches.
